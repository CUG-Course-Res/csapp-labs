.PHONY: all inspect check clean

CC ?= gcc
STUDENT_ID ?= 20241003223
# These are the outputs produced by the supplied phase5.o and phase6.o files.
PHASE5_OUTPUT := UuUHH[[!?
PHASE6_OUTPUT := a*aTTgg-K

all: build/phase1.patch.o build/phase2.patch.o build/phase3_patch.o \
	build/phase4.patch.o build/phase5.patch.o build/phase6.patch.o \
	build/link-phase1 build/link-phase2 build/link-phase3 \
	build/link-phase4 build/link-phase5 build/link-phase6

build:
	mkdir -p $@

build/phase1.patch.o: materials/phase1.o tools/patch_object.py | build
	python3 tools/patch_object.py phase1 materials/phase1.o $@ --student-id "$(STUDENT_ID)"

build/phase2.patch.o: materials/phase2.o tools/patch_object.py | build
	python3 tools/patch_object.py phase2 materials/phase2.o $@ --student-id "$(STUDENT_ID)"

build/phase3_patch.o: materials/phase3.o tools/phase3_patch.c | build
	$(CC) -m32 -fno-pic -c tools/phase3_patch.c -o $@

build/phase4.patch.o: materials/phase4.o tools/patch_object.py | build
	python3 tools/patch_object.py phase4 materials/phase4.o $@

build/phase5.patch.o: materials/phase5.o tools/patch_object.py | build
	python3 tools/patch_object.py phase5 materials/phase5.o $@

build/phase6.patch.o: materials/phase6.o tools/patch_object.py | build
	python3 tools/patch_object.py phase6 materials/phase6.o $@

build/link-phase1: materials/main.o build/phase1.patch.o | build
	$(CC) -m32 -no-pie materials/main.o build/phase1.patch.o -o $@

build/link-phase2: materials/main.o build/phase2.patch.o | build
	$(CC) -m32 -no-pie materials/main.o build/phase2.patch.o -o $@

build/link-phase3: materials/main.o materials/phase3.o build/phase3_patch.o | build
	$(CC) -m32 -no-pie materials/main.o materials/phase3.o build/phase3_patch.o -o $@

build/link-phase4: materials/main.o build/phase4.patch.o | build
	$(CC) -m32 -no-pie materials/main.o build/phase4.patch.o -o $@

build/link-phase5: materials/main.o build/phase5.patch.o | build
	$(CC) -m32 -no-pie materials/main.o build/phase5.patch.o -o $@

build/link-phase6: materials/main.o build/phase6.patch.o | build
	$(CC) -m32 -no-pie materials/main.o build/phase6.patch.o -o $@

inspect:
	python3 tools/patch_object.py inspect materials/main.o materials/phase1.o \
		materials/phase2.o materials/phase3.o materials/phase4.o \
		materials/phase5.o materials/phase6.o

check: all
	test "$$(build/link-phase1)" = "$(STUDENT_ID)"
	test "$$(build/link-phase2)" = "$(STUDENT_ID)"
	test "$$(build/link-phase3)" = "191220086"
	test "$$(build/link-phase4)" = "191220086"
	test "$$(build/link-phase5)" = "$(PHASE5_OUTPUT)"
	test "$$(build/link-phase6)" = "$(PHASE6_OUTPUT)"

clean:
	rm -rf build
