.PHONY: all check clean

all: build/smoke.hex build/fizz.hex

build:
	mkdir -p $@

build/smoke.hex build/fizz.hex: tools/make_exploits.py | build
	python3 tools/make_exploits.py --output-dir build

check: all
	grep -q "d5 93 04 08" build/smoke.hex
	grep -q "02 94 04 08" build/fizz.hex

clean:
	rm -rf build
