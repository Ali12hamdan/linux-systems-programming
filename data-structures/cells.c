#include <stdio.h>
#include <stdlib.h>

// p holds T(1), T(2), T(3) on entry. Reuse those cells for later terms.
static int const_tri(int *const p, int n) {
    if (n == 0) return 0;
    if (n <= 3) return p[n - 1];
    while (n-- > 3) {
        int temp = p[0] + p[1] + p[2];
        p[0] = p[1];
        p[1] = p[2];
        p[2] = temp;
    }
    return p[2];
}

int main(void) {
    const int x = 1;
    const int *q = &x;
    int *const p = malloc(3 * sizeof(*p));
    if (!p) {
        perror("malloc");
        return 1;
    }
    p[0] = *q;
    p[1] = *q;
    p[2] = 2 * *q;
    for (int i = 0; i < 3; ++i) {
        printf("Cell %d at %p = %d\n", i, (void *)&p[i], p[i]);
    }
    printf("Stride: %zu bytes\n", sizeof(*p));
    printf("Tribonacci(4) = %d\n", const_tri(p, 4));
    free(p);
    return 0;
}
