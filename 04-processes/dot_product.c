#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "number.h"

enum { LENGTH = 120 };
static int u[LENGTH], v[LENGTH];

static int dot(int left, int right) {
    int result = 0;
    for (int i = left; i < right; ++i) {
        result += u[i] * v[i];
    }
    return result;
}

int main(int argc, char **argv) {
    char input[32];
    int n;
    if (argc == 2) {
        n = number(argv[1], 1, LENGTH);
    } else if (argc == 1 && scanf("%31s", input) == 1) {
        n = number(input, 1, LENGTH);
    } else {
        fputs("Usage: dot_product WORKERS\n", stderr);
        return 1;
    }

    srand(1);
    for (int i = 0; i < LENGTH; ++i) {
        u[i] = rand() % 100;
        v[i] = rand() % 100;
    }
    FILE *results = tmpfile();
    if (!results) {
        perror("tmpfile");
        return 1;
    }

    int started = 0;
    for (int i = 0; i < n; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            break;
        }
        if (pid == 0) {
            // Adjacent boundaries match even when n does not divide LENGTH.
            int part = dot(i * LENGTH / n, (i + 1) * LENGTH / n);
            ssize_t bytes = pwrite(fileno(results), &part, sizeof(part), i * sizeof(part));
            _exit(bytes == sizeof(part) ? 0 : 1);
        }
        ++started;
    }

    int failed = started != n;
    for (int i = 0; i < started; ++i) {
        int status;
        if (wait(&status) < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) failed = 1;
    }
    int parts[LENGTH];
    if (failed || fread(parts, sizeof(int), n, results) != (size_t)n) {
        fputs("Incomplete worker results\n", stderr);
        fclose(results);
        return 1;
    }
    fclose(results);
    int total = 0;
    for (int i = 0; i < n; ++i) total += parts[i];
    printf("Dot product: %d\n", total);
    return 0;
}
