#include <float.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

typedef void *(*operation)(const void *, const void *);

// The seed belongs to the caller. Each operation returns a new owned value.
static void *aggregate(void *base, size_t size, int n, void *initial_value, operation op) {
    void *result = initial_value;
    for (int i = 0; i < n; ++i) {
        void *next = op(result, (const char *)base + i * size);
        if (result != initial_value) free(result);
        result = next;
    }
    return result;
}

static void *allocate(size_t size) {
    void *p = malloc(size);
    if (!p) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    return p;
}

static void *add_int(const void *left, const void *right) {
    int a = *(const int *)left, b = *(const int *)right;
    int *result = allocate(sizeof(*result));
    *result = a + b;
    return result;
}

static void *multiply_int(const void *left, const void *right) {
    int a = *(const int *)left, b = *(const int *)right;
    int *result = allocate(sizeof(*result));
    *result = a * b;
    return result;
}

static void *max_int(const void *left, const void *right) {
    int a = *(const int *)left, b = *(const int *)right;
    int *result = allocate(sizeof(*result));
    *result = a > b ? a : b;
    return result;
}

static void *add_double(const void *left, const void *right) {
    double a = *(const double *)left, b = *(const double *)right;
    double *result = allocate(sizeof(*result));
    *result = a + b;
    return result;
}

static void *multiply_double(const void *left, const void *right) {
    double a = *(const double *)left, b = *(const double *)right;
    double *result = allocate(sizeof(*result));
    *result = a * b;
    return result;
}

static void *max_double(const void *left, const void *right) {
    double a = *(const double *)left, b = *(const double *)right;
    double *result = allocate(sizeof(*result));
    *result = a > b ? a : b;
    return result;
}

int main(void) {
    double doubles[] = {1.5, 2.5, 3.5, 4.5, 5.5};
    int integers[] = {1, 2, 3, 4, 5};
    int seeds[] = {0, 1, INT_MIN};
    double real_seeds[] = {0.0, 1.0, -DBL_MAX};
    operation int_ops[] = {add_int, multiply_int, max_int};
    operation double_ops[] = {add_double, multiply_double, max_double};
    const char *names[] = {"Sum", "Product", "Maximum"};

    for (int i = 0; i < 3; ++i) {
        int *a = aggregate(integers, sizeof(int), 5, &seeds[i], int_ops[i]);
        double *b = aggregate(doubles, sizeof(double), 5, &real_seeds[i], double_ops[i]);
        printf("%s: int=%d double=%.2f\n", names[i], *a, *b);
        free(a);
        free(b);
    }
    return 0;
}
