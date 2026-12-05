.PHONY: all clean check

all: build/phase0-3.txt

build:
	mkdir -p $@

build/phase0-3.txt: tools/solve_phases.py | build
	python3 tools/solve_phases.py > $@

check: build/phase0-3.txt
	test "$$(sed -n '1p' build/phase0-3.txt)" = "A text line is a sequence of ASCII characters."
	test "$$(sed -n '2p' build/phase0-3.txt)" = "1107296256 1101196553"
	test "$$(sed -n '3p' build/phase0-3.txt)" = "134 133 130 125 118 109 98 85 70"
	test "$$(sed -n '4p' build/phase0-3.txt)" = "254 189"

clean:
	rm -rf build
