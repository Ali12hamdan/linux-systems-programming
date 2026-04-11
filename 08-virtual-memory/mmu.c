#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include "paging.h"

static int request_load(PageTable *table, int page, pid_t pager) {
    sigset_t replies;
    sigemptyset(&replies);
    sigaddset(&replies, SIGUSR2);
    table->requested = page;
    if (kill(pager, SIGUSR1)) return -1;
    siginfo_t info;
    do {
        struct timespec timeout = {.tv_sec = 5};
        if (sigtimedwait(&replies, &info, &timeout) < 0) return -1;
    } while (info.si_pid != pager);
    return table->entries[page].frame;
}

int run_mmu(PageTable *table, pid_t pager, int count, char **requests, bool use_tlb) {
    TLB cache = {.capacity = table->pages / 5};
    if (!cache.capacity) cache.capacity = 1;
    int hits = 0, tlb_misses = 0;
    for (int i = 0; i < count; ++i) {
        int page = atoi(requests[i] + 1); // Validated before fork.
        PTE *entry = &table->entries[page];
        int frame = use_tlb ? lookup(&cache, page) : -1;
        bool cached = frame >= 0;
        if (!cached) {
            ++tlb_misses;
            frame = entry->frame;
        }
        bool fault = frame < 0;
        if (fault) {
            frame = request_load(table, page, pager);
            if (frame < 0) {
                fputs("Page load failed\n", stderr);
                return 1;
            }
        } else {
            ++hits;
        }
        if (use_tlb) remember(&cache, page, frame, fault ? table->evicted : -1);
        if (requests[i][0] == 'W') entry->dirty = true;
        record_access(table, page);
        printf("%s %s frame=%d dirty=%d", requests[i], fault ? "fault" : "hit", frame, entry->dirty);
        if (use_tlb) printf(" TLB=%s", cached ? "hit" : "miss");
        putchar('\n');
    }
    printf("Hits=%d faults=%d hit ratio=%.3f\n", hits, count - hits, (double)hits / count);
    if (use_tlb) {
        printf("TLB entries=%d misses=%d miss ratio=%.3f\n",
               cache.capacity, tlb_misses, (double)tlb_misses / count);
    }
    return 0;
}
