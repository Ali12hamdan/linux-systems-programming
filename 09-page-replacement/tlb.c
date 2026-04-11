#include <string.h>

#include "paging.h"

int lookup(TLB *cache, int page) {
    for (int i = 0; i < cache->count; ++i) {
        if (cache->entries[i].page == page) return cache->entries[i].frame;
    }
    return -1;
}

void remember(TLB *cache, int page, int frame, int evicted) {
    // Drop stale mappings and promote the current translation to the front.
    int kept = 0;
    for (int i = 0; i < cache->count; ++i) {
        Translation entry = cache->entries[i];
        if (entry.page != page && entry.page != evicted) cache->entries[kept++] = entry;
    }
    if (kept == cache->capacity) --kept;
    memmove(cache->entries + 1, cache->entries, kept * sizeof(Translation));
    cache->entries[0] = (Translation){page, frame};
    cache->count = kept + 1;
}
