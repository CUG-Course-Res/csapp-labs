.DEFAULT_GOAL := all

CC = gcc
CFLAGS ?= -m32 -O2 -std=c11 -Wall -Wextra -Wpedantic
LDLIBS ?= -lm

PROGRAMS := \
	build/t01-xor-swap \
	build/t02-float-error \
	build/t03-matrix-cache

.PHONY: all check clean

all: $(PROGRAMS)

build:
	mkdir -p $@

build/t01-xor-swap: t01-xor-swap/main.c | build
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

build/t02-float-error: t02-float-error/main.c | build
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

build/t03-matrix-cache: t03-matrix-cache/main.c | build
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

check: all
	./build/t01-xor-swap
	./build/t02-float-error
	./build/t03-matrix-cache 16

clean:
	rm -rf build
