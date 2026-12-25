.DEFAULT_GOAL := all

CC = gcc
CFLAGS ?= -m32 -O0 -g -std=c11 -Wall -Wextra -Wpedantic

PROGRAMS := \
	build/t01-calls \
	build/t02-stack-and-control-flow/bug \
	build/t02-stack-and-control-flow/hack

.PHONY: all check clean

build:
	mkdir -p $@

all: $(PROGRAMS)

build/t01-calls: t01-calls/main.c | build
	$(CC) $(CFLAGS) -fno-omit-frame-pointer -o $@ $<

build/t02-stack-and-control-flow: | build
	mkdir -p $@

build/t02-stack-and-control-flow/bug: t02-stack-and-control-flow/bug.c | build/t02-stack-and-control-flow
	$(CC) $(CFLAGS) -fno-stack-protector -no-pie -Wno-deprecated-declarations -o $@ $<

build/t02-stack-and-control-flow/hack: t02-stack-and-control-flow/hack.c | build/t02-stack-and-control-flow
	$(CC) $(CFLAGS) -o $@ $<

check: all
	./build/t01-calls
	./build/t02-stack-and-control-flow/bug hello
	hacker=$$(nm -n build/t02-stack-and-control-flow/bug | awk '$$3 == "hacker" {print "0x" $$1; exit}'); \
		./build/t02-stack-and-control-flow/hack "$$hacker"

clean:
	rm -rf build
