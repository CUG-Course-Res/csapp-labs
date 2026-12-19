.PHONY: all clean check check-bomb

all: build/phase0-6.txt

build:
	mkdir -p $@

build/phase0-6.txt: tools/solve_phases.py | build
	python3 tools/solve_phases.py > $@

check: build/phase0-6.txt
	test "$$(sed -n '1p' build/phase0-6.txt)" = "A text line is a sequence of ASCII characters."
	test "$$(sed -n '2p' build/phase0-6.txt)" = "1107296256 1101196553"
	test "$$(sed -n '3p' build/phase0-6.txt)" = "134 133 130 125 118 109 98 85 70"
	test "$$(sed -n '4p' build/phase0-6.txt)" = "254 189"
	test "$$(sed -n '5p' build/phase0-6.txt)" = "1 13"
	test "$$(sed -n '6p' build/phase0-6.txt)" = "0 48"
	test "$$(sed -n '7p' build/phase0-6.txt)" = "5 6 2 7 3 4 1"

check-bomb: all
	materials/bomb < build/phase0-6.txt | grep -q "Congratulations! You've defused the bomb!"

clean:
	rm -rf build
