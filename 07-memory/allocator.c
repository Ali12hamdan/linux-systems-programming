#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "number.h"

enum { MAX_CELLS = 10000000 };
enum Policy { FIRST, BEST, WORST };

typedef struct {
    unsigned id;
    int size; // Zero denotes a clear request.
} Query;

static int allocate(unsigned *memory, int cells, Query q, enum Policy policy) {
    int selected = -1, selected_size = 0;
    for (int i = 0; i < cells;) {
        if (memory[i]) {
            ++i;
            continue;
        }
        int start = i;
        while (i < cells && !memory[i]) {
            ++i;
            if (policy == FIRST && i - start == q.size) break;
        }
        int length = i - start;
        if (length < q.size) continue;
        // Best and worst fit must compare complete holes, including the tail.
        if (selected < 0 || (policy == BEST && length < selected_size) ||
            (policy == WORST && length > selected_size)) {
            selected = start;
            selected_size = length;
        }
        if (policy == FIRST) break;
    }
    if (selected >= 0) {
        for (int i = 0; i < q.size; ++i) memory[selected + i] = q.id;
    }
    return selected;
}

static void clear(unsigned *memory, int cells, unsigned id) {
    for (int i = 0; i < cells; ++i) {
        if (memory[i] == id) memory[i] = 0;
    }
}

static int load(FILE *file, Query **queries) {
    char line[256], action[32], id[32], size[32], extra;
    int count = 0, capacity = 0;
    while (fgets(line, sizeof(line), file)) {
        int n = sscanf(line, "%31s %31s %31s %c", action, id, size, &extra);
        if (n == EOF) continue;
        if (n == 1 && !strcmp(action, "end")) return count;
        if (!((n == 2 && !strcmp(action, "clear")) ||
              (n == 3 && !strcmp(action, "allocate")))) return -1;

        char *end;
        errno = 0;
        unsigned long value = strtoul(id, &end, 10);
        if (errno || *end || *id == '-' || !value || value > UINT_MAX) return -1;
        if (count == capacity) {
            if (capacity >= 1000000) return -1;
            capacity = capacity ? 2 * capacity : 64;
            Query *more = realloc(*queries, capacity * sizeof(Query));
            if (!more) return -1;
            *queries = more;
        }
        (*queries)[count++] = (Query){value, n == 3 ? number(size, 1, MAX_CELLS) : 0};
    }
    return -1;
}

int main(int argc, char **argv) {
    if (argc < 2 || argc > 3) {
        fputs("Usage: allocator QUERIES [CELLS]\n", stderr);
        return 1;
    }
    int cells = argc == 3 ? number(argv[2], 1, MAX_CELLS) : MAX_CELLS;
    FILE *file = fopen(argv[1], "r");
    if (!file) {
        perror(argv[1]);
        return 1;
    }
    Query *queries = NULL;
    int count = load(file, &queries);
    fclose(file);
    if (count <= 0) {
        fputs("Expected allocation queries followed by end\n", stderr);
        free(queries);
        return 1;
    }

    unsigned *memory = malloc(cells * sizeof(*memory));
    int *offsets = malloc(count * sizeof(*offsets));
    if (!memory || !offsets) {
        perror("malloc");
        free(memory);
        free(offsets);
        free(queries);
        return 1;
    }
    const char *names[] = {"first", "best", "worst"};
    for (enum Policy policy = FIRST; policy <= WORST; ++policy) {
        memset(memory, 0, cells * sizeof(*memory));
        int failures = 0;
        clock_t start = clock();
        for (int i = 0; i < count; ++i) {
            if (queries[i].size) {
                offsets[i] = allocate(memory, cells, queries[i], policy);
                failures += offsets[i] < 0;
            } else {
                clear(memory, cells, queries[i].id);
            }
        }
        clock_t ticks = clock() - start;
        printf("%s: %d queries, %d failed", names[policy], count, failures);
        if (ticks > 0) printf(", %.2f queries/s", (double)count * CLOCKS_PER_SEC / ticks);
        putchar('\n');
        if (count <= 32) {
            for (int i = 0; i < count; ++i) {
                if (queries[i].size) printf("  id=%u offset=%d\n", queries[i].id, offsets[i]);
            }
        }
    }
    free(offsets);
    free(memory);
    free(queries);
    return 0;
}
