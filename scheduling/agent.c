#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static int show_file(const char *path) {
    FILE *text = fopen(path, "r");
    if (!text) {
        perror(path);
        return 1;
    }
    char line[256];
    while (fgets(line, sizeof(line), text)) fputs(line, stdout);
    int failed = ferror(text);
    fclose(text);
    fflush(stdout);
    return failed;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fputs("Usage: agent PID_FILE TEXT_FILE\n", stderr);
        return 1;
    }
    sigset_t events;
    sigemptyset(&events);
    sigaddset(&events, SIGUSR1);
    sigaddset(&events, SIGUSR2);
    sigaddset(&events, SIGTERM);
    sigaddset(&events, SIGINT);
    if (sigprocmask(SIG_BLOCK, &events, NULL) < 0) {
        perror("sigprocmask");
        return 1;
    }
    int fd = open(argv[1], O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
        perror(argv[1]);
        return 1;
    }
    struct flock lock = {.l_type = F_WRLCK, .l_whence = SEEK_SET};
    int failed = fcntl(fd, F_SETLK, &lock) < 0 || dprintf(fd, "%ld\n", (long)getpid()) < 0;
    if (failed) perror(argv[1]);
    while (!failed) {
        failed = show_file(argv[2]);
        if (failed) break;
        int sig;
        failed = sigwait(&events, &sig);
        if (failed || sig != SIGUSR1) break;
    }
    puts("Agent terminating");
    unlink(argv[1]);
    close(fd);
    return failed != 0;
}
