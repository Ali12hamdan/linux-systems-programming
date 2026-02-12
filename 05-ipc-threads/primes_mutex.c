#include "primes.h"

static pthread_mutex_t global_lock = PTHREAD_MUTEX_INITIALIZER;
static int k = 0;
static int c = 0;
static int n = 0;

static int get_number_to_check(void) {
    int ret;
    pthread_mutex_lock(&global_lock);
    if (k != n) {
        ret = k;
        k++;
    } else {
        ret = -1;
    }
    pthread_mutex_unlock(&global_lock);
    return ret;
}

static void increment_primes(void) {
    pthread_mutex_lock(&global_lock);
    c++;
    pthread_mutex_unlock(&global_lock);
}

static void *check_primes(void *arg) {
    (void)arg;
    while (1) {
        int number = get_number_to_check();
        if (number == -1) {
            break;
        }

        if (is_prime(number)) {
            increment_primes();
        }
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s n m\n", argv[0]);
        return 1;
    }

    n = number(argv[1], 0, INT_MAX);
    int m = number(argv[2], 1, MAX_THREADS);
    pthread_t threads[MAX_THREADS];

    for (int i = 0; i < m; ++i) {
        check_thread(pthread_create(&threads[i], NULL, check_primes, NULL));
    }
    for (int i = 0; i < m; ++i) {
        check_thread(pthread_join(threads[i], NULL));
    }
    printf("Total primes in [0, %d) = %d\n", n, c);
    return 0;
}
