.PHONY: all inspect clean

STUDENT_ID ?= STUDENT_ID

all: build/phase1.patch.o build/phase2.patch.o

build:
	mkdir -p $@

build/phase1.patch.o: materials/phase1.o tools/patch_object.py | build
	python3 tools/patch_object.py phase1 materials/phase1.o $@ --student-id "$(STUDENT_ID)"

build/phase2.patch.o: materials/phase2.o tools/patch_object.py | build
	python3 tools/patch_object.py phase2 materials/phase2.o $@ --student-id "$(STUDENT_ID)"

inspect:
	python3 tools/patch_object.py inspect materials/main.o materials/phase1.o materials/phase2.o

clean:
	rm -rf build
