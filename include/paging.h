#ifndef PAGING_H
#define PAGING_H

#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>

enum { MAX_PAGES = 256, PAGE_BYTES = 8 };
enum Policy { RANDOM, NFU, AGING };

typedef struct {
    int frame; // -1 when absent
    bool dirty;
    unsigned frequency;
    uint8_t age;
} PTE;

typedef struct {
    int pages, frames;
    int requested, evicted;
    PTE entries[MAX_PAGES];
} PageTable;

typedef struct {
    int page, frame;
} Translation;

typedef struct {
    int capacity, count;
    Translation entries[MAX_PAGES / 5];
} TLB;

int choose_victim(const PageTable *table, enum Policy policy);
void record_access(PageTable *table, int page);
int lookup(TLB *cache, int page);
void remember(TLB *cache, int page, int frame, int evicted);
int run_mmu(PageTable *table, pid_t pager, int count, char **requests, bool use_tlb);
#endif
