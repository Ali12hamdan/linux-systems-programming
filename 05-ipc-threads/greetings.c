#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "number.h"

struct Thread {
    pthread_t id;
    int i;
    char message[256];
};

static void *greet(void *arg) {
    struct Thread *thread = arg;
    snprintf(thread->message, sizeof(thread->message), "Hello from thread %d", thread->i);
    printf("%s (ID %lu)\n", thread->message, (unsigned long)pthread_self());
    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s THREADS\n", argv[0]);
        return 1;
    }
    int n = number(argv[1], 1, 256);
    for (int i = 0; i < n; ++i) {
        struct Thread thread = {.i = i};
        printf("Creating thread %d\n", i);
        int error = pthread_create(&thread.id, NULL, greet, &thread);
        if (!error) error = pthread_join(thread.id, NULL);
        if (error) {
            fprintf(stderr, "pthread: %s\n", strerror(error));
            return 1;
        }
    }
    return 0;
}
