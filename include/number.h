#ifndef NUMBER_H
#define NUMBER_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

// Parse an entire decimal argument. Never use a partial or out-of-range value.
static inline int number(const char *text, int min, int max) {
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno || text == end || *end || value < min || value > max) {
        fprintf(stderr, "Expected an integer in [%d, %d], got '%s'\n", min, max, text);
        exit(EXIT_FAILURE);
    }
    return (int)value;
}

#endif
