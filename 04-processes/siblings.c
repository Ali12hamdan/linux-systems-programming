#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void report(const char *role, struct timespec start) {
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &end);
    double ms = 1000.0 * (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e6;
    printf("%s PID=%ld PPID=%ld elapsed=%.2f ms\n", role, (long)getpid(), (long)getppid(), ms);
}

int main(void) {
    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);
    int created = 0;
    for (; created < 2; ++created) {
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            break;
        }
        if (pid == 0) {
            clock_gettime(CLOCK_MONOTONIC, &start);
            usleep((created + 1) * 50000);
            report("Child", start);
            return 0;
        }
    }
    int failed = created != 2;
    for (int i = 0; i < created; ++i) {
        int status;
        if (wait(&status) < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) failed = 1;
    }
    report("Parent", start);
    return failed;
}
