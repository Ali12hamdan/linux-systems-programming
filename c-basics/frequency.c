#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int count(const char *text, int ch) {
    int total = 0;
    for (; *text; ++text) {
        total += tolower((unsigned char)*text) == ch;
    }
    return total;
}

static void count_all(const char *text) {
    for (size_t i = 0; text[i]; ++i) {
        int ch = tolower((unsigned char)text[i]);
        printf("%s%c:%d", i ? ", " : "", ch, count(text, ch));
    }
    putchar('\n');
}

int main(int argc, char **argv) {
    char line[258];
    const char *text;
    if (argc == 2) {
        text = argv[1];
    } else if (argc == 1 && fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\n")] = '\0';
        text = line;
    } else {
        fputs("Usage: frequency STRING\n", stderr);
        return 1;
    }
    if (strlen(text) > 256) {
        fputs("Input exceeds 256 bytes\n", stderr);
        return 1;
    }
    count_all(text);
    return 0;
}
