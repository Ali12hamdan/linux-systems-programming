#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "number.h"

int main(int argc, char **argv) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s DEPTH [PAUSE_SECONDS]\n", argv[0]);
        return 1;
    }
    int depth = number(argv[1], 0, 5);
    int delay = argc == 3 ? number(argv[2], 0, 60) : 5;
    int children = 0, failed = 0;
    for (int i = 0; i < depth; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            failed = 1;
            break;
        }
        // A new child inherits the counter, but none of its parent's children.
        children = pid == 0 ? 0 : children + 1;
        sleep(delay);
    }
    printf("PID=%ld PPID=%ld\n", (long)getpid(), (long)getppid());
    while (children-- > 0) {
        int status;
        if (wait(&status) < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) failed = 1;
    }
    return failed;
}
