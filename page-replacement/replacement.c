#include <stdlib.h>

#include "paging.h"

int choose_victim(const PageTable *table, enum Policy policy) {
    int victim = -1;
    int frame = policy == RANDOM ? rand() % table->frames : -1;
    for (int i = 0; i < table->pages; ++i) {
        const PTE *entry = &table->entries[i];
        if (entry->frame < 0) continue;
        if (entry->frame == frame) return i;
        if (victim < 0 ||
            (policy == NFU && entry->frequency < table->entries[victim].frequency) ||
            (policy == AGING && entry->age < table->entries[victim].age)) {
            victim = i;
        }
    }
    return victim;
}

void record_access(PageTable *table, int page) {
    ++table->entries[page].frequency;
    for (int i = 0; i < table->pages; ++i) {
        PTE *entry = &table->entries[i];
        if (entry->frame >= 0) {
            entry->age = (entry->age >> 1) | ((i == page) << 7);
        }
    }
}
