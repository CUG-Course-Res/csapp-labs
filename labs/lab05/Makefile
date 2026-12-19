.PHONY: all check check-bufbomb clean

USER_ID ?= 20241003223

all: build/smoke.hex build/fizz.hex build/bang.hex build/rumble.hex build/boom.hex build/kaboom.hex

build:
	mkdir -p $@

build/smoke.hex build/fizz.hex build/bang.hex build/rumble.hex build/boom.hex build/kaboom.hex: tools/make_exploits.py | build
	python3 tools/make_exploits.py --output-dir build

check: all
	test "$$(wc -c < build/smoke.hex)" -gt 0
	test "$$(wc -c < build/fizz.hex)" -gt 0
	test "$$(wc -c < build/bang.hex)" -gt 0
	test "$$(wc -c < build/rumble.hex)" -gt 0
	test "$$(wc -c < build/boom.hex)" -gt 0
	test "$$(wc -c < build/kaboom.hex)" -gt 0
	grep -q "d5 93 04 08" build/smoke.hex
	grep -q "02 94 04 08" build/fizz.hex
	grep -q "53 94 04 08" build/bang.hex
	grep -q "14 95 04 08" build/rumble.hex
	grep -q "84 95 04 08" build/boom.hex
	grep -q "40 31 68 55" build/kaboom.hex

check-bufbomb: all
	for level in smoke fizz bang rumble boom; do \
		materials/hex2raw < build/$$level.hex | materials/bufbomb -u "$(USER_ID)" | \
			grep -q "VALID"; \
	done
	for run in 1 2 3 4 5; do \
		for payload in 1 2 3 4 5; do \
			materials/hex2raw < build/kaboom.hex; \
		done | materials/bufbomb -u "$(USER_ID)" -n | \
			grep -q "VALID"; \
	done

clean:
	rm -rf build
