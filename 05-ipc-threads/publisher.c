#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv) {
    if (argc < 2 || argc > 4) {
        fprintf(stderr, "Usage: %s FIFO [FIFO ...]\n", argv[0]);
        return 1;
    }
    int out[3];
    for (int i = 0; i < argc - 1; ++i) {
        struct stat st;
        out[i] = open(argv[i + 1], O_WRONLY);
        if (out[i] < 0 || fstat(out[i], &st) < 0 || !S_ISFIFO(st.st_mode)) {
            fprintf(stderr, "Cannot open FIFO %s\n", argv[i + 1]);
            return 1;
        }
    }

    char line[1026];
    while (fgets(line, sizeof(line), stdin)) {
        size_t len = strlen(line);
        if (len > 1024 && line[len - 1] != '\n') {
            fputs("Message exceeds 1024 bytes\n", stderr);
            return 1;
        }
        for (int i = 0; i < argc - 1; ++i) {
            if (write(out[i], line, len) != (ssize_t)len) {
                perror("publish");
                return 1;
            }
        }
    }
    for (int i = 0; i < argc - 1; ++i) close(out[i]);
    return ferror(stdin) != 0;
}
