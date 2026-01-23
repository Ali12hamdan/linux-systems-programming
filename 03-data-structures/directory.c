#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct File {
    unsigned id;
    char name[64];
    size_t size;
    char data[1024];
    struct Directory *directory;
} File;

typedef struct Directory {
    char name[64];
    File *files[255];
    struct Directory *directories[255];
    unsigned char nf, nd;
    char path[2048];
} Directory;

static void append_to_file(File *file, const char *str) {
    size_t length = strlen(str);
    if (length >= sizeof(file->data) - file->size) {
        fputs("File too large\n", stderr);
        exit(EXIT_FAILURE);
    }
    memcpy(file->data + file->size, str, length + 1);
    file->size += length;
}

static void overwrite_to_file(File *file, const char *str) {
    file->size = 0;
    append_to_file(file, str);
}

static void add_file(File *file, Directory *dir) {
    if (dir->nf == 255) {
        fputs("Too many files\n", stderr);
        exit(EXIT_FAILURE);
    }
    dir->files[dir->nf++] = file;
    file->directory = dir;
}

static const char *separator(const Directory *dir) {
    return strcmp(dir->path, "/") == 0 ? "" : "/";
}

static void add_dir(Directory *child, Directory *parent) {
    int length = snprintf(child->path, sizeof(child->path), "%s%s%s",
                          parent->path, separator(parent), child->name);
    if (parent->nd == 255 || length < 0 || (size_t)length >= sizeof(child->path)) {
        fputs("Directory limit exceeded\n", stderr);
        exit(EXIT_FAILURE);
    }
    parent->directories[parent->nd++] = child;
}

static void list(const Directory *dir) {
    for (int i = 0; i < dir->nf; ++i) {
        const File *file = dir->files[i];
        printf("%s%s%s (%zu bytes)\n", file->directory->path, separator(dir),
               file->name, file->size);
    }
    for (int i = 0; i < dir->nd; ++i) {
        list(dir->directories[i]);
    }
}

int main(void) {
    Directory root = {.name = "/", .path = "/"}, home = {.name = "home"}, bin = {.name = "bin"};
    add_dir(&home, &root);
    add_dir(&bin, &root);

    File bash = {.id = 1, .name = "bash"};
    File first = {.id = 2, .name = "ex3_1.c"};
    File second = {.id = 3, .name = "ex3_2.c"};
    overwrite_to_file(&first, "int printf(const char *format, ...);\n");
    overwrite_to_file(&second, "// This is a comment in C");
    overwrite_to_file(&bash, "Bourne Again Shell!!");
    add_file(&first, &home);
    add_file(&second, &home);
    add_file(&bash, &bin);
    append_to_file(&first, "int main(void) { printf(\"Hello World!\"); }");
    list(&root);
    return 0;
}
