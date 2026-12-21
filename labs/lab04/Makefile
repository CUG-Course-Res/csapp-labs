.DEFAULT_GOAL := all

PHASE_OUTPUTS := \
	build/t01-phase0.txt \
	build/t02-phase1.txt \
	build/t03-phase2.txt \
	build/t04-phase3.txt \
	build/t05-phase4.txt \
	build/t06-phase5.txt \
	build/t07-phase6.txt

.PHONY: all clean check check-bomb \
	check-t01 check-t02 check-t03 check-t04 check-t05 check-t06 check-t07

all: build/phase0-6.txt

build:
	mkdir -p $@

build/t01-phase0.txt: t01-phase0-string/solve.py | build
	python3 $< > $@

build/t02-phase1.txt: t02-phase1-float/solve.py | build
	python3 $< > $@

build/t03-phase2.txt: t03-phase2-loop/solve.py | build
	python3 $< > $@

build/t04-phase3.txt: t04-phase3-switch/solve.py | build
	python3 $< > $@

build/t05-phase4.txt: t05-phase4-arithmetic/solve.py | build
	python3 $< > $@

build/t06-phase5.txt: t06-phase5-chain/solve.py | build
	python3 $< > $@

build/t07-phase6.txt: t07-phase6-arguments/solve.py | build
	python3 $< > $@

build/phase0-6.txt: $(PHASE_OUTPUTS) | build
	cat $(PHASE_OUTPUTS) > $@

check-t01: build/t01-phase0.txt
	test "$$(cat $<)" = "A text line is a sequence of ASCII characters."

check-t02: build/t02-phase1.txt
	test "$$(cat $<)" = "1107296256 1101196553"

check-t03: build/t03-phase2.txt
	test "$$(cat $<)" = "134 133 130 125 118 109 98 85 70"

check-t04: build/t04-phase3.txt
	test "$$(cat $<)" = "254 189"

check-t05: build/t05-phase4.txt
	test "$$(cat $<)" = "1 13"

check-t06: build/t06-phase5.txt
	test "$$(cat $<)" = "0 48"

check-t07: build/t07-phase6.txt
	test "$$(cat $<)" = "5 6 2 7 3 4 1"

check: all check-t01 check-t02 check-t03 check-t04 check-t05 check-t06 check-t07

check-bomb: all
	materials/bomb < build/phase0-6.txt | grep -q "Congratulations! You've defused the bomb!"

clean:
	rm -rf build
