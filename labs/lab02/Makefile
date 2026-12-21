.DEFAULT_GOAL := all

CC ?= gcc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic

PROGRAMS := \
	build/t01-integer-output \
	build/t02-float-conversion \
	build/t03-mov-lea \
	build/t04-bit-and \
	build/t05-less-or-equal

.PHONY: all check clean

all: $(PROGRAMS)

build:
	mkdir -p $@

build/t01-integer-output: t01-integer-output/main.c | build
	$(CC) $(CFLAGS) $< -o $@

build/t02-float-conversion: t02-float-conversion/main.c | build
	$(CC) $(CFLAGS) $< -o $@

build/t03-mov-lea: t03-mov-lea/main.c | build
	$(CC) $(CFLAGS) -m32 -fno-pie -no-pie $< -o $@

build/t04-bit-and: t04-bit-and/main.c | build
	$(CC) $(CFLAGS) $< -o $@

build/t05-less-or-equal: t05-less-or-equal/main.c | build
	$(CC) $(CFLAGS) $< -o $@

check: all
	./build/t01-integer-output
	./build/t02-float-conversion
	./build/t03-mov-lea
	./build/t04-bit-and
	./build/t05-less-or-equal

clean:
	rm -rf build
