#include "primes.h"

typedef struct prime_request {
    int a, b;
    int count;
} prime_request;

static void *prime_counter(void *arg) {
    prime_request *req = arg;
    req->count = 0;

    for (int i = req->a; i < req->b; i++) {
        if (is_prime(i)) {
            req->count++;
        }
    }

    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s LIMIT THREADS\n", argv[0]);
        return 1;
    }

    int limit = number(argv[1], 0, INT_MAX);
    int workers = number(argv[2], 1, MAX_THREADS);
    pthread_t threads[MAX_THREADS];
    prime_request requests[MAX_THREADS];

    for (int i = 0; i < workers; ++i) {
        requests[i].a = (long long)i * limit / workers;
        requests[i].b = (long long)(i + 1) * limit / workers;
        check_thread(pthread_create(&threads[i], NULL, prime_counter, &requests[i]));
    }

    int total_primes = 0;
    for (int i = 0; i < workers; ++i) {
        check_thread(pthread_join(threads[i], NULL));
        total_primes += requests[i].count;
    }
    printf("Total primes in [0, %d) = %d\n", limit, total_primes);
    return 0;
}
