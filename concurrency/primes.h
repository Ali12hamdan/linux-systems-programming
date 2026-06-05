#ifndef PRIMES_H
#define PRIMES_H

#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <string.h>

#include "number.h"

enum { MAX_THREADS = 256 };

static inline bool is_prime(int n) {
    if (n <= 1) return false;
    for (int i = 2; (long long)i * i <= n; ++i) {
        if (n % i == 0) return false;
    }
    return true;
}

static inline void check_thread(int error) {
    if (error) {
        fprintf(stderr, "pthread: %s\n", strerror(error));
        exit(EXIT_FAILURE);
    }
}
#endif
