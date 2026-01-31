#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_ARGS 64

int main(void) {
    char *line = NULL;
    size_t capacity = 0;
    for (;;) {
        while (waitpid(-1, NULL, WNOHANG) > 0) {}
        if (isatty(STDIN_FILENO)) {
            fputs("mini> ", stdout);
            fflush(stdout);
        }
        if (getline(&line, &capacity, stdin) < 0) break;

        char *args[MAX_ARGS + 1];
        size_t count = 0;
        char *word = strtok(line, " \t\n");
        while (word && count < MAX_ARGS) {
            args[count++] = word;
            word = strtok(NULL, " \t\n");
        }
        if (word) {
            fputs("Too many arguments\n", stderr);
            continue;
        }
        if (!count) continue;
        if (!strcmp(args[0], "exit")) break;
        args[count] = NULL;
        bool background = !strcmp(args[0], "bg");
        if (background && count == 1) {
            fputs("Usage: bg COMMAND [ARG ...]\n", stderr);
            continue;
        }
        char **command = args + background;
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
        } else if (pid == 0) {
            if (background && !freopen("/dev/null", "r", stdin)) _exit(1);
            execvp(command[0], command);
            perror(command[0]);
            _exit(127);
        } else if (!background) {
            while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {}
        }
    }
    free(line);
    while (wait(NULL) > 0 || errno == EINTR) {}
    return 0;
}
