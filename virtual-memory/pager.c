#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include "number.h"
#include "paging.h"

typedef struct {
    char data[PAGE_BYTES + 1];
} Page;

static int serve(PageTable *table, pid_t child, enum Policy policy, const sigset_t *events) {
    Page disk[MAX_PAGES], ram[MAX_PAGES] = {0};
    for (int i = 0; i < table->pages; ++i) {
        snprintf(disk[i].data, sizeof(disk[i].data), "page%04u", (unsigned)i % MAX_PAGES);
    }
    int used = 0, reads = 0, writes = 0;
    for (;;) {
        siginfo_t info;
        int event = sigwaitinfo(events, &info);
        if (event < 0) {
            if (errno == EINTR) continue;
            perror("sigwaitinfo");
            kill(child, SIGTERM);
            break;
        }
        if (info.si_pid != child) continue;
        if (event == SIGCHLD) {
            if (info.si_code == CLD_STOPPED || info.si_code == CLD_CONTINUED) continue;
            break;
        }
        int page = table->requested;
        int frame;
        table->evicted = -1;
        if (used < table->frames) {
            frame = used++;
        } else {
            int victim = choose_victim(table, policy);
            PTE *old = &table->entries[victim];
            frame = old->frame;
            table->evicted = victim;
            if (old->dirty) {
                disk[victim] = ram[frame];
                ++writes;
            }
            printf("  evict page %d%s\n", victim, old->dirty ? " (write back)" : "");
            *old = (PTE){.frame = -1};
        }
        ram[frame] = disk[page];
        ++reads;
        table->entries[page] = (PTE){.frame = frame};
        printf("  load %s into frame %d\n", ram[frame].data, frame);
        if (kill(child, SIGUSR2) < 0) break;
    }
    int status;
    if (waitpid(child, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) return 1;
    printf("Disk reads=%d writebacks=%d accesses=%d\n", reads, writes, reads + writes);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 5) {
        fputs("Usage: pager PAGES FRAMES {random|nfu|aging} [--tlb] R0 W1 ...\n", stderr);
        return 1;
    }
    int pages = number(argv[1], 1, MAX_PAGES);
    int frames = number(argv[2], 1, pages);
    enum Policy policy;
    if (!strcmp(argv[3], "random")) policy = RANDOM;
    else if (!strcmp(argv[3], "nfu")) policy = NFU;
    else if (!strcmp(argv[3], "aging")) policy = AGING;
    else {
        fputs("Expected random, nfu or aging\n", stderr);
        return 1;
    }
    bool tlb = !strcmp(argv[4], "--tlb");
    int first = tlb ? 5 : 4;
    if (argc == first) {
        fputs("Missing requests\n", stderr);
        return 1;
    }
    for (int i = first; i < argc; ++i) {
        if (argv[i][0] != 'R' && argv[i][0] != 'W') {
            fprintf(stderr, "Invalid access: %s\n", argv[i]);
            return 1;
        }
        number(argv[i] + 1, 0, pages - 1);
    }

    FILE *file = tmpfile();
    if (!file || ftruncate(fileno(file), sizeof(PageTable))) {
        perror("page table file");
        return 1;
    }
    PageTable *table = mmap(NULL, sizeof(*table), PROT_READ | PROT_WRITE,
                            MAP_SHARED, fileno(file), 0);
    fclose(file);
    if (table == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    table->pages = pages;
    table->frames = frames;
    for (int i = 0; i < pages; ++i) table->entries[i].frame = -1;

    // Block both directions before fork so even an immediate reply stays pending.
    sigset_t events;
    sigemptyset(&events);
    sigaddset(&events, SIGUSR1);
    sigaddset(&events, SIGUSR2);
    sigaddset(&events, SIGCHLD);
    if (sigprocmask(SIG_BLOCK, &events, NULL)) {
        perror("sigprocmask");
        return 1;
    }
    sigdelset(&events, SIGUSR2);
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("Policy=%s pages=%d frames=%d\n", argv[3], pages, frames);
    srand(1);
    pid_t parent = getpid();
    pid_t child = fork();
    if (child < 0) {
        perror("fork");
        return 1;
    }
    int failed = child == 0 ? run_mmu(table, parent, argc - first, argv + first, tlb)
                            : serve(table, child, policy, &events);
    munmap(table, sizeof(*table));
    return failed;
}
