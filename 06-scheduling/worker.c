#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "number.h"

static volatile sig_atomic_t done;

static void terminate(int sig) {
    done = sig;
}

static bool is_triangular(unsigned long long n) {
    for (unsigned long long i = 1; i * (i + 1) <= 2 * n; ++i) {
        if (i * (i + 1) == 2 * n) return true;
    }
    return false;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fputs("This worker is started by scheduler.\n", stderr);
        return 1;
    }
    int id = number(argv[1], 0, INT_MAX);
    signal(SIGTERM, terminate);
    srand((unsigned)getpid());
    unsigned long long candidate = rand() % 1000000 + 1;
    unsigned long count = 0;
    raise(SIGSTOP);
    while (!done) {
        if (is_triangular(candidate++)) ++count;
    }
    printf("Worker P%d found %lu triangular numbers\n", id, count);
    return 0;
}
