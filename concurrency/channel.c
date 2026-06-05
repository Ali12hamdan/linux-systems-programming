#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int pipefd[2];
    if (pipe(pipefd) < 0) {
        perror("pipe");
        return 1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }
    char message[1024];
    if (pid == 0) {
        close(pipefd[1]);
        ssize_t n;
        while ((n = read(pipefd[0], message, sizeof(message))) > 0) {
            if (write(STDOUT_FILENO, message, n) != n) return 1;
        }
        close(pipefd[0]);
        return n < 0;
    }
    close(pipefd[0]);
    ssize_t n = read(STDIN_FILENO, message, sizeof(message));
    int failed = n < 0 || write(pipefd[1], message, n) != n;
    close(pipefd[1]);
    int status;
    return waitpid(pid, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status) || failed;
}
