CC ?= cc
CFLAGS ?= -O2 -g
CPPFLAGS += -Iinclude -D_GNU_SOURCE
WARNINGS = -std=c17 -Wall -Wextra -Wpedantic
PROGRAMS = hello limits reverse convert frequency tribonacci cells triangle directory aggregate
PROGRAMS += siblings dot_product fork_tree shell
PROGRAMS += channel publisher subscriber greetings primes_static primes_mutex
PROGRAMS += scheduler worker agent controller
PROGRAMS += allocator mmap_text
PROGRAMS += mapping rss pager
PROGRAMS += monitor links
PROGRAMS += list_root tinyfs
VPATH = $(wildcard [0-9][0-9]-*)
BINS = $(addprefix build/,$(PROGRAMS))

.PHONY: all clean test $(PROGRAMS)
all: $(BINS)

$(PROGRAMS): %: build/%

PAGING = build/pager.o build/mmu.o build/replacement.o build/tlb.o
build/pager: $(PAGING) | build
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS) $(LDLIBS)

build/%.o: %.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -MMD -MP -c $< -o $@

build/scheduler: | build/worker
build/triangle: LDLIBS += -lm
build/greetings build/primes_static build/primes_mutex: LDLIBS += -pthread

build/%: %.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -MMD -MP $< -o $@ $(LDFLAGS) $(LDLIBS)

build:
	mkdir -p $@

test: all
	python3 -m unittest discover -s tests -v

clean:
	rm -rf build

-include $(BINS:=.d) $(PAGING:.o=.d)
