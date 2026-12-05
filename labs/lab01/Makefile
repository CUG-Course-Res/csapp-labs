CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
LDFLAGS ?=

BIN := build/swap build/float_error build/matrix

.PHONY: all clean

all: $(BIN)

build:
	mkdir -p $@

build/swap: src/swap.c | build
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

build/float_error: src/float_error.c | build
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

build/matrix: src/matrix.c | build
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -rf build
