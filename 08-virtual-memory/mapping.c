#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    char *message = mmap(NULL, 64, PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (message == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    snprintf(message, 64, "written by parent %ld", (long)getpid());
    printf("Before fork: %p %s\n", (void *)message, message);
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        snprintf(message, 64, "updated by child %ld", (long)getpid());
        _exit(0);
    }
    int status;
    if (waitpid(pid, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) return 1;
    printf("After wait:  %p %s\n", (void *)message, message);
    return munmap(message, 64) != 0;
}
