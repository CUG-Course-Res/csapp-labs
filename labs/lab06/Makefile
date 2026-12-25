.DEFAULT_GOAL := all

.PHONY: all inspect check clean FORCE

# STUDENT_ID is not a file dependency; regenerate both ID-dependent objects.
FORCE:

CC = gcc
CFLAGS ?= -m32 -O2 -std=c11 -Wall -Wextra -Wpedantic
STUDENT_ID ?= 20241003223
PHASE5_OUTPUT := UuUHH[[!?
PHASE6_OUTPUT := a*aTTgg-K

PATCHES := \
	build/t01-data.o \
	build/t02-text.o \
	build/t03-symbol.o \
	build/t04-switch.o \
	build/t05-relocation.o \
	build/t06-pic.o

PROGRAMS := \
	build/t01-data \
	build/t02-text \
	build/t03-symbol \
	build/t04-switch \
	build/t05-relocation \
	build/t06-pic

all: $(PATCHES) $(PROGRAMS)

build:
	mkdir -p $@

build/t01-data.o: materials/phase1.o t01-data/patch.py tools/elf32.py FORCE | build
	python3 t01-data/patch.py materials/phase1.o $@ --student-id "$(STUDENT_ID)"

build/t02-text.o: materials/phase2.o t02-text/patch.py tools/elf32.py FORCE | build
	python3 t02-text/patch.py materials/phase2.o $@ --student-id "$(STUDENT_ID)"

build/t03-symbol.o: materials/phase3.o t03-symbol/main.c | build
	$(CC) $(CFLAGS) -fno-pic -c t03-symbol/main.c -o $@

build/t04-switch.o: materials/phase4.o t04-switch/patch.py tools/elf32.py | build
	python3 t04-switch/patch.py materials/phase4.o $@

build/t05-relocation.o: materials/phase5.o t05-relocation/patch.py tools/elf32.py | build
	python3 t05-relocation/patch.py materials/phase5.o $@

build/t06-pic.o: materials/phase6.o t06-pic/patch.py tools/elf32.py | build
	python3 t06-pic/patch.py materials/phase6.o $@

build/t01-data: materials/main.o build/t01-data.o | build
	$(CC) $(CFLAGS) -no-pie materials/main.o build/t01-data.o -o $@

build/t02-text: materials/main.o build/t02-text.o | build
	$(CC) $(CFLAGS) -no-pie materials/main.o build/t02-text.o -o $@

build/t03-symbol: materials/main.o materials/phase3.o build/t03-symbol.o | build
	$(CC) $(CFLAGS) -no-pie materials/main.o materials/phase3.o build/t03-symbol.o -o $@

build/t04-switch: materials/main.o build/t04-switch.o | build
	$(CC) $(CFLAGS) -no-pie materials/main.o build/t04-switch.o -o $@

build/t05-relocation: materials/main.o build/t05-relocation.o | build
	$(CC) $(CFLAGS) -no-pie materials/main.o build/t05-relocation.o -o $@

build/t06-pic: materials/main.o build/t06-pic.o | build
	$(CC) $(CFLAGS) -no-pie materials/main.o build/t06-pic.o -o $@

inspect:
	python3 tools/inspect.py materials/main.o materials/phase1.o \
		materials/phase2.o materials/phase3.o materials/phase4.o \
		materials/phase5.o materials/phase6.o

check: all
	test "$$(build/t01-data)" = "$(STUDENT_ID)"
	test "$$(build/t02-text)" = "$(STUDENT_ID)"
	test "$$(build/t03-symbol)" = "191220086"
	test "$$(build/t04-switch)" = "191220086"
	test "$$(build/t05-relocation)" = "$(PHASE5_OUTPUT)"
	test "$$(build/t06-pic)" = "$(PHASE6_OUTPUT)"

clean:
	rm -rf build
