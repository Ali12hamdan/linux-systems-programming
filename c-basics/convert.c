#include <limits.h>
#include <stdio.h>

#include "number.h"

static int convert(const char *digits, int source, int target) {
    long long value = 0;
    if (!*digits) {
        return 1;
    }
    for (; *digits; ++digits) {
        int digit = *digits - '0';
        if (digit < 0 || digit >= source || value > (LLONG_MAX - digit) / source) {
            return 1;
        }
        value = value * source + digit;
    }

    // The target representation can be much longer than a decimal long long.
    char result[sizeof(value) * CHAR_BIT + 1];
    size_t pos = sizeof(result) - 1;
    result[pos] = '\0';
    do {
        result[--pos] = '0' + value % target;
        value /= target;
    } while (value);
    puts(result + pos);
    return 0;
}

int main(int argc, char **argv) {
    char digits[128], source[32], target[32];
    const char *input, *from, *to;
    if (argc == 4) {
        input = argv[1];
        from = argv[2];
        to = argv[3];
    } else if (argc == 1 && scanf("%127s %31s %31s", digits, source, target) == 3) {
        input = digits;
        from = source;
        to = target;
    } else {
        fputs("Usage: convert NUMBER FROM_BASE TO_BASE\n", stderr);
        return 1;
    }
    if (convert(input, number(from, 2, 10), number(to, 2, 10))) {
        fputs("Cannot convert!\n", stderr);
        return 1;
    }
    return 0;
}
