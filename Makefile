CC ?= cc
CFLAGS ?= -O2 -g
CPPFLAGS += -Iinclude -D_GNU_SOURCE
WARNINGS = -std=c17 -Wall -Wextra -Wpedantic
PROGRAMS = hello limits reverse convert frequency tribonacci cells triangle directory aggregate
PROGRAMS += siblings dot_product fork_tree shell
VPATH = $(wildcard [0-9][0-9]-*)
BINS = $(addprefix build/,$(PROGRAMS))

.PHONY: all clean test $(PROGRAMS)
all: $(BINS)

$(PROGRAMS): %: build/%

build/triangle: LDLIBS += -lm

build/%: %.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -MMD -MP $< -o $@ $(LDFLAGS) $(LDLIBS)

build:
	mkdir -p $@

test: all
	python3 -m unittest discover -s tests -v

clean:
	rm -rf build

-include $(BINS:=.d)
