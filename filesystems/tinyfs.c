#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

enum { BLOCKS = 128, BLOCK_BYTES = 1024, FILES = 16, DIRECT = 8, NAME_BYTES = 16 };

typedef struct {
    char name[NAME_BYTES];
    uint32_t size;
    uint32_t blocks[DIRECT];
    uint32_t used;
} Inode;

typedef union {
    struct {
        unsigned char allocated[BLOCKS];
        Inode inodes[FILES];
    } super;
    char data[BLOCK_BYTES];
} Block;

_Static_assert(sizeof(Inode) == 56, "Unexpected inode layout");
_Static_assert(sizeof(Block) == BLOCK_BYTES, "Superblock must fit in block zero");
static Block disk[BLOCKS];

static Inode *lookup(const char *name) {
    for (int i = 0; i < FILES; ++i) {
        Inode *node = &disk[0].super.inodes[i];
        if (node->used && !strncmp(node->name, name, NAME_BYTES)) return node;
    }
    return NULL;
}

// Reconstruct the allocation map before trusting pointers in an existing image.
static int valid_image(void) {
    unsigned char seen[BLOCKS] = {1};
    for (int i = 0; i < FILES; ++i) {
        Inode *node = &disk[0].super.inodes[i];
        if (!node->used) continue;
        if (node->used != 1 || !node->name[0] || node->size > DIRECT ||
            lookup(node->name) != node) return 0;
        for (uint32_t j = 0; j < node->size; ++j) {
            uint32_t block = node->blocks[j];
            if (block >= BLOCKS || seen[block]) return 0;
            seen[block] = 1;
        }
    }
    return !memcmp(seen, disk[0].super.allocated, sizeof(seen));
}

static const char *create(const char *name, unsigned size) {
    if (lookup(name)) return "name already exists";
    Inode node = {.used = 1};
    memcpy(node.name, name, strlen(name));
    for (int b = 1; b < BLOCKS && node.size < size; ++b) {
        if (!disk[0].super.allocated[b]) node.blocks[node.size++] = b;
    }
    if (node.size != size) return "insufficient data blocks";
    for (int i = 0; i < FILES; ++i) {
        if (disk[0].super.inodes[i].used) continue;
        disk[0].super.inodes[i] = node;
        for (unsigned j = 0; j < size; ++j) {
            unsigned b = node.blocks[j];
            disk[0].super.allocated[b] = 1;
            memset(disk[b].data, 0, BLOCK_BYTES);
        }
        printf("Created %s (%u %s)\n", name, size, size == 1 ? "block" : "blocks");
        return NULL;
    }
    return "no free inode";
}

static void delete_file(Inode *node) {
    for (unsigned j = 0; j < node->size; ++j) {
        disk[0].super.allocated[node->blocks[j]] = 0;
    }
    printf("Deleted %.*s\n", NAME_BYTES, node->name);
    *node = (Inode){0};
}

static void list(void) {
    for (int i = 0; i < FILES; ++i) {
        const Inode *node = &disk[0].super.inodes[i];
        if (node->used) {
            printf("%.*s %u %s\n", NAME_BYTES, node->name, node->size,
                   node->size == 1 ? "block" : "blocks");
        }
    }
}

static const char *command(char *line) {
    const char *space = " \t\r\n";
    char *rest;
    char *op = strtok_r(line, space, &rest);
    if (!op || *op == '#') return NULL;
    if (strlen(op) != 1 || !strchr("CLDRW", *op)) return "unknown command";
    char *name = strtok_r(NULL, space, &rest);
    if (*op == 'L') {
        if (name) return "usage: L";
        list();
        return NULL;
    }
    if (!name || strlen(name) > NAME_BYTES || strchr(name, '/')) return "invalid filename";

    char *arg = strtok_r(NULL, space, &rest);
    if (*op == 'D') {
        if (arg) return "usage: D NAME";
        Inode *node = lookup(name);
        if (!node) return "file not found";
        delete_file(node);
        return NULL;
    }
    if (!arg) return "missing size or index";
    char *end;
    errno = 0;
    long n = strtol(arg, &end, 10);
    if (errno || *end || n < 0 || n > DIRECT) return "invalid size or index";
    rest += strspn(rest, space);
    rest[strcspn(rest, "\r\n")] = '\0';
    if (*op != 'W' && *rest) return "unexpected argument";
    if (*op == 'C') return create(name, n);

    Inode *node = lookup(name);
    if (!node) return "file not found";
    if ((unsigned)n >= node->size) return "block index outside file";
    char *data = disk[node->blocks[n]].data;
    if (*op == 'W') {
        if (!*rest) rest = "sample data";
        if (strlen(rest) >= BLOCK_BYTES) return "data exceeds 1023 bytes";
        memset(data, 0, BLOCK_BYTES);
        memcpy(data, rest, strlen(rest));
        printf("Wrote %s[%ld]\n", name, n);
    } else {
        printf("%s[%ld] = %.*s\n", name, n, BLOCK_BYTES, data);
    }
    return NULL;
}

int main(int argc, char **argv) {
    char path[4096];
    if (argc == 1 && fgets(path, sizeof(path), stdin)) {
        path[strcspn(path, "\r\n")] = '\0';
    } else if (argc == 2 && strlen(argv[1]) < sizeof(path)) {
        strcpy(path, argv[1]);
    } else {
        fputs("Usage: tinyfs [IMAGE] < commands.txt\n", stderr);
        return 1;
    }
    FILE *image = fopen(path, "r+b");
    if (image) {
        struct stat st;
        if (fstat(fileno(image), &st) || !S_ISREG(st.st_mode) ||
            st.st_size != sizeof(disk) || fread(disk, sizeof(disk), 1, image) != 1 ||
            !valid_image()) {
            fputs("Invalid filesystem image\n", stderr);
            fclose(image);
            return 1;
        }
    } else if (errno == ENOENT) {
        disk[0].super.allocated[0] = 1;
    } else {
        perror(path);
        return 1;
    }

    char *line = NULL;
    size_t capacity = 0;
    int failed = 0;
    unsigned line_no = 0;
    while (getline(&line, &capacity, stdin) >= 0) {
        ++line_no;
        const char *error = command(line);
        if (error) {
            fprintf(stderr, "Command %u: %s\n", line_no, error);
            failed = 1;
            break;
        }
    }
    free(line);
    if (failed || ferror(stdin)) {
        if (image) fclose(image);
        return 1;
    }

    // Only save a complete command batch. Never truncate an unrelated file.
    if (!image) image = fopen(path, "w+bx");
    if (!image || fseek(image, 0, SEEK_SET) || fwrite(disk, sizeof(disk), 1, image) != 1) {
        perror(path);
        if (image) fclose(image);
        return 1;
    }
    if (fclose(image)) {
        perror(path);
        return 1;
    }
    return 0;
}
