CC ?= cc
CFLAGS ?= -O2 -g
CPPFLAGS += -Iinclude -D_GNU_SOURCE
WARNINGS = -std=c17 -Wall -Wextra -Wpedantic

PROGRAMS = hello limits reverse convert frequency tribonacci cells triangle directory aggregate
PROGRAMS += siblings dot_product fork_tree shell
PROGRAMS += channel publisher subscriber greetings primes_static primes_mutex
PROGRAMS += scheduler worker agent controller
PROGRAMS += allocator mmap_text mapping rss pager
PROGRAMS += monitor links list_root tinyfs

VPATH := $(sort $(dir $(wildcard */*.c)))
BINS = $(addprefix build/,$(PROGRAMS))
PAGING = build/pager.o build/mmu.o build/replacement.o build/tlb.o

.PHONY: all clean demo demo-gif test benchmark timeline paging-chart $(PROGRAMS)
all: $(BINS)

$(PROGRAMS): %: build/%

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

demo: all
	@./scripts/demo.sh

demo-gif: all
	python3 scripts/record_demo.py
	agg --theme github-dark --font-family "DejaVu Sans Mono" --font-size 22 --line-height 1.3 --last-frame-duration 3.4 build/demo.cast build/demo.gif

paging-chart: build/pager
	python3 page-replacement/chart.py

timeline: build/scheduler
	python3 scheduling/export.py build

LIMIT ?= 10000000
RUNS ?= 5
benchmark: build/primes_static build/primes_mutex
	@./concurrency/benchmark.sh $(LIMIT) $(RUNS)

test: all
	@for script in */*.sh; do bash -n "$$script" || exit 1; done
	python3 -m unittest discover -s tests -v

clean:
	rm -rf build

-include $(wildcard build/*.d)
