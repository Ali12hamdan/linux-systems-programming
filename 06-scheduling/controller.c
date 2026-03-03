#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t interrupted;

static void stop(int sig) {
    interrupted = sig;
}

// Reject stale PID files. Only signal the process holding the agent's lock.
static pid_t agent_pid(const char *path) {
    FILE *file = fopen(path, "r");
    if (!file) return -1;
    long pid;
    struct flock lock = {.l_type = F_RDLCK, .l_whence = SEEK_SET};
    int valid = fscanf(file, "%ld", &pid) == 1 && pid > 1 &&
                fcntl(fileno(file), F_GETLK, &lock) == 0 &&
                lock.l_type == F_WRLCK && lock.l_pid == pid;
    fclose(file);
    return valid ? (pid_t)pid : -1;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fputs("Usage: controller PID_FILE\n", stderr);
        return 1;
    }
    pid_t pid = agent_pid(argv[1]);
    if (pid < 0) {
        fputs("No active agent\n", stderr);
        return 1;
    }
    struct sigaction action = {.sa_handler = stop};
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, NULL);
    puts("Agent found. Commands: read, stop, continue, exit");
    char command[64];
    while (!interrupted && fgets(command, sizeof(command), stdin)) {
        command[strcspn(command, "\n")] = '\0';
        int sig;
        if (!strcmp(command, "read")) sig = SIGUSR1;
        else if (!strcmp(command, "stop")) sig = SIGSTOP;
        else if (!strcmp(command, "continue")) sig = SIGCONT;
        else if (!strcmp(command, "exit")) sig = SIGUSR2;
        else {
            fputs("Unknown command\n", stderr);
            continue;
        }
        if (agent_pid(argv[1]) != pid) return 1;
        if (sig == SIGUSR2) kill(pid, SIGCONT);
        if (kill(pid, sig) < 0) {
            perror("kill");
            return 1;
        }
        if (sig == SIGUSR2) return 0;
    }
    if (interrupted && agent_pid(argv[1]) == pid) {
        kill(pid, SIGCONT);
        kill(pid, SIGTERM);
    }
    return 0;
}
