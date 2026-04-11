#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <unistd.h>

#include "number.h"

int main(int argc, char **argv) {
    if (argc > 3) {
        fputs("Usage: rss [STEPS [DELAY_SECONDS]]\n", stderr);
        return 1;
    }
    int steps = argc >= 2 ? number(argv[1], 1, 10) : 10;
    int delay = argc == 3 ? number(argv[2], 0, 60) : 1;
    const size_t size = 10 * 1024 * 1024;
    char *blocks[10] = {0};
    int failed = 0;
    for (int i = 0; i < steps; ++i) {
        blocks[i] = malloc(size);
        if (!blocks[i]) {
            perror("malloc");
            failed = 1;
            break;
        }
        // Force actual writes even when the compiler sees no subsequent reads.
        explicit_bzero(blocks[i], size);
        struct rusage usage;
        if (getrusage(RUSAGE_SELF, &usage)) {
            perror("getrusage");
            failed = 1;
            break;
        }
        printf("Allocated %d MiB, peak RSS %ld KiB\n", (i + 1) * 10, usage.ru_maxrss);
        fflush(stdout);
        sleep(delay);
    }
    for (int i = 0; i < steps; ++i) free(blocks[i]);
    return failed;
}
