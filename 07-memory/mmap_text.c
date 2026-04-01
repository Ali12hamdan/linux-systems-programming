#include <ctype.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

#include "number.h"

static int generate(FILE *text, size_t size) {
    FILE *random = fopen("/dev/urandom", "rb");
    if (!random) return -1;
    unsigned char bytes[65536];
    size_t written = 0;
    while (written < size) {
        size_t n = fread(bytes, 1, sizeof(bytes), random);
        if (n == 0) break;
        for (size_t i = 0; i < n && written < size; ++i) {
            if (!isprint(bytes[i])) continue;
            int ch = written % 1025 == 1024 ? '\n' : bytes[i];
            if (fputc(ch, text) == EOF) {
                fclose(random);
                return -1;
            }
            ++written;
        }
    }
    fclose(random);
    return written == size ? fflush(text) : -1;
}

static int lowercase(int fd, size_t size) {
    long page = sysconf(_SC_PAGESIZE);
    if (page < 1) return -1;
    size_t chunk = 1024 * (size_t)page;
    size_t capitals = 0;
    for (size_t offset = 0; offset < size; offset += chunk) {
        size_t length = size - offset < chunk ? size - offset : chunk;
        unsigned char *data = mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, offset);
        if (data == MAP_FAILED) return -1;
        for (size_t i = 0; i < length; ++i) {
            if (isupper(data[i])) {
                ++capitals;
                data[i] = tolower(data[i]);
            }
        }
        if (munmap(data, length) < 0) return -1;
    }
    printf("Lowercased %zu capital letters in %zu bytes\n", capitals, size);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2 || argc > 3) {
        fputs("Usage: mmap_text NEW_FILE [MiB]\n", stderr);
        return 1;
    }
    size_t size = (argc == 3 ? number(argv[2], 1, 500) : 1) * 1024UL * 1024;
    FILE *text = fopen(argv[1], "w+bx");
    if (!text) {
        perror(argv[1]);
        return 1;
    }
    if (generate(text, size) < 0 || lowercase(fileno(text), size) < 0) {
        perror("mmap_text");
        fclose(text);
        return 1;
    }
    return fclose(text) != 0;
}
