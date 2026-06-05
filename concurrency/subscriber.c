#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s ID FIFO\n", argv[0]);
        return 1;
    }
    FILE *pipe = fopen(argv[2], "r");
    if (!pipe) {
        perror(argv[2]);
        return 1;
    }
    char message[1026];
    while (fgets(message, sizeof(message), pipe)) {
        message[strcspn(message, "\n")] = '\0';
        printf("[%s] %s\n", argv[1], message);
        fflush(stdout);
    }
    int failed = ferror(pipe);
    fclose(pipe);
    return failed != 0;
}
