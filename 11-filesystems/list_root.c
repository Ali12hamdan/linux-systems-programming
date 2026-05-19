#include <dirent.h>
#include <errno.h>
#include <stdio.h>

int main(void) {
    DIR *root = opendir("/");
    if (!root) {
        perror("opendir");
        return 1;
    }
    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(root);
        if (!entry) break;
        puts(entry->d_name);
    }
    int failed = errno != 0;
    if (failed) perror("readdir");
    closedir(root);
    return failed;
}
