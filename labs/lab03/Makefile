CC ?= cc
CFLAGS ?= -O0 -g -std=c11 -Wall -Wextra -Wpedantic

.PHONY: all clean

all: build/calls build/bug build/hack

build:
	mkdir -p $@

build/calls: src/calls.c | build
	$(CC) $(CFLAGS) -fno-omit-frame-pointer -o $@ $<

build/bug: src/bug.c | build
	$(CC) $(CFLAGS) -fno-stack-protector -no-pie -Wno-deprecated-declarations -o $@ $<

build/hack: src/hack.c | build
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -rf build
