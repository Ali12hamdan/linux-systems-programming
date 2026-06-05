#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/signalfd.h>
#include <sys/stat.h>
#include <unistd.h>

static void print_stat(int dir, const char *name) {
    struct stat st;
    if (fstatat(dir, name, &st, AT_SYMLINK_NOFOLLOW) == 0) {
        printf("%s inode=%lu links=%lu size=%ld mode=%04o\n", name,
               (unsigned long)st.st_ino, (unsigned long)st.st_nlink,
               (long)st.st_size, st.st_mode & 07777);
    } else {
        printf("%s (%s)\n", name, strerror(errno));
    }
}

static void snapshot(DIR *dir) {
    rewinddir(dir);
    struct dirent *entry;
    while ((entry = readdir(dir))) {
        if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..")) {
            print_stat(dirfd(dir), entry->d_name);
        }
    }
}

static const char *event_name(unsigned mask) {
    if (mask & IN_CREATE) return "create";
    if (mask & IN_DELETE) return "delete";
    if (mask & IN_MODIFY) return "modify";
    if (mask & IN_OPEN) return "open";
    if (mask & IN_ACCESS) return "access";
    if (mask & IN_ATTRIB) return "attributes";
    if (mask & IN_MOVED_FROM) return "moved from";
    if (mask & IN_MOVED_TO) return "moved to";
    if (mask & IN_MOVE_SELF) return "directory moved";
    return "watch ended";
}

static int drain(int fd, int dir) {
    _Alignas(struct inotify_event) char buffer[16384];
    for (;;) {
        ssize_t length = read(fd, buffer, sizeof(buffer));
        if (length < 0 && errno == EAGAIN) return 0;
        if (length <= 0) {
            perror("inotify read");
            return -1;
        }
        for (ssize_t i = 0; i < length;) {
            const struct inotify_event *event = (const struct inotify_event *)(buffer + i);
            i += sizeof(*event) + event->len;
            if (event->mask & IN_Q_OVERFLOW) {
                fputs("Event queue overflow\n", stderr);
                return -1;
            }
            printf("%s ", event_name(event->mask));
            print_stat(dir, event->len ? event->name : ".");
            if (event->mask & (IN_IGNORED | IN_DELETE_SELF)) return 1;
        }
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fputs("Usage: monitor DIRECTORY\n", stderr);
        return 1;
    }
    DIR *dir = opendir(argv[1]);
    if (!dir) {
        perror(argv[1]);
        return 1;
    }
    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    if (sigprocmask(SIG_BLOCK, &signals, NULL)) {
        perror("sigprocmask");
        return 1;
    }
    int stop = signalfd(-1, &signals, SFD_CLOEXEC);
    int fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    unsigned mask = IN_CREATE | IN_DELETE | IN_ACCESS | IN_MODIFY | IN_OPEN |
                    IN_ATTRIB | IN_MOVE | IN_DELETE_SELF | IN_MOVE_SELF | IN_ONLYDIR;
    if (stop < 0 || fd < 0 || inotify_add_watch(fd, argv[1], mask) < 0) {
        perror("monitor");
        return 1;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    puts("Initial directory contents");
    snapshot(dir);
    printf("Watching %s\n", argv[1]);
    struct pollfd watches[] = {{.fd = fd, .events = POLLIN}, {.fd = stop, .events = POLLIN}};
    int status = 0;
    while (!status) {
        if (poll(watches, 2, -1) < 0) {
            if (errno == EINTR) continue;
            perror("poll");
            status = -1;
            break;
        }
        status = drain(fd, dirfd(dir));
        if (watches[1].revents) break;
    }
    close(stop);
    close(fd);
    puts("Final directory contents");
    snapshot(dir);
    closedir(dir);
    return status < 0;
}
