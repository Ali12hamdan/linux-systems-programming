#include <stdio.h>

int main(void) {
    char text[256];
    size_t len = 0;
    int ch;
    while ((ch = getchar()) != EOF && ch != '.' && ch != '\n') {
        if (len == sizeof(text)) {
            fputs("Input exceeds 256 bytes\n", stderr);
            return 1;
        }
        text[len++] = (char)ch;
    }
    putchar('"');
    while (len > 0) {
        putchar(text[--len]);
    }
    puts("\"");
    return 0;
}
