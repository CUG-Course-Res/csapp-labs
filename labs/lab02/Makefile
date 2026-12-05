CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic

.PHONY: all clean

all: build/data_repr build/bit_ops

build:
	mkdir -p $@

build/data_repr: src/data_repr.c | build
	$(CC) $(CFLAGS) -o $@ $<

build/bit_ops: src/bit_ops.c | build
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -rf build
