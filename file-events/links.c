#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static void fail(const char *action) {
    perror(action);
    exit(EXIT_FAILURE);
}

static void write_text(const char *name, const char *text, const char *mode) {
    FILE *file = fopen(name, mode);
    if (!file || fputs(text, file) == EOF || fclose(file)) fail(name);
}

static void find_all_hlinks(const char *source) {
    struct stat original;
    if (lstat(source, &original) < 0) fail(source);
    DIR *dir = opendir(".");
    if (!dir) fail("opendir");
    struct dirent *entry;
    while ((entry = readdir(dir))) {
        struct stat st;
        if (lstat(entry->d_name, &st) < 0) fail(entry->d_name);
        if (!S_ISREG(st.st_mode) || st.st_dev != original.st_dev || st.st_ino != original.st_ino) {
            continue;
        }
        char *path = realpath(entry->d_name, NULL);
        if (!path) fail("realpath");
        FILE *file = fopen(path, "r");
        char contents[128];
        if (!file || !fgets(contents, sizeof(contents), file)) fail(path);
        printf("Hard link: %s inode=%lu contents=%s\n", path, (unsigned long)st.st_ino, contents);
        fclose(file);
        free(path);
    }
    closedir(dir);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fputs("Usage: links WATCHED_DIRECTORY\n", stderr);
        return 1;
    }
    if (chdir(argv[1]) < 0) fail(argv[1]);
    const char *first = "myfile1.txt", *kept = "myfile11.txt", *duplicate = "myfile12.txt";
    const char *moved = "../moved.txt";
    write_text(first, "Hello world.", "wx");
    if (link(first, kept) || link(first, duplicate)) fail("link");
    find_all_hlinks(first);

    if (renameat2(AT_FDCWD, first, AT_FDCWD, moved, RENAME_NOREPLACE)) fail("rename");
    write_text(kept, "Modified through a hard link.", "w");
    if (symlink(moved, "myfile13.txt")) fail("symlink");
    write_text(moved, "Modified outside the watch.", "w");

    // Remove only the duplicate created above. The moved name still exists.
    if (unlink(duplicate)) fail("unlink");
    struct stat st;
    if (lstat(kept, &st)) fail(kept);
    printf("Kept %s inode=%lu links=%lu\n", kept, (unsigned long)st.st_ino,
           (unsigned long)st.st_nlink);
    return 0;
}
