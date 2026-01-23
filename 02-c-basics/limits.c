#include <float.h>
#include <limits.h>
#include <stdio.h>

int main(void) {
    printf("%-16s %5s  %s\n", "Type", "Bytes", "Maximum");
    printf("%-16s %5zu  %d\n", "int", sizeof(int), INT_MAX);
    printf("%-16s %5zu  %u\n", "unsigned short", sizeof(unsigned short), (unsigned)USHRT_MAX);
    printf("%-16s %5zu  %ld\n", "long", sizeof(long), LONG_MAX);
    printf("%-16s %5zu  %.*g\n", "float", sizeof(float), FLT_DECIMAL_DIG, FLT_MAX);
    printf("%-16s %5zu  %.*g\n", "double", sizeof(double), DBL_DECIMAL_DIG, DBL_MAX);
    return 0;
}
