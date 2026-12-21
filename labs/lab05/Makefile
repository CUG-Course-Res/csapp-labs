.DEFAULT_GOAL := all

USER_ID ?= 20241003223
COOKIE ?= $(shell ./materials/makecookie "$(USER_ID)" 2>/dev/null)
COOKIE_OPTION = $(if $(strip $(COOKIE)),--cookie "$(COOKIE)",)
PYTHON ?= python3

PAYLOADS := \
	build/t01-smoke.hex \
	build/t02-fizz.hex \
	build/t03-bang.hex \
	build/t04-rumble.hex \
	build/t05-boom.hex \
	build/t06-kaboom.hex

.PHONY: all check check-bufbomb clean \
	check-t01 check-t02 check-t03 check-t04 check-t05 check-t06 FORCE

all: $(PAYLOADS)

build:
	mkdir -p $@

build/t01-smoke.hex: t01-smoke/make_payload.py FORCE | build
	$(PYTHON) $< --output $@

build/t02-fizz.hex: t02-fizz/make_payload.py FORCE | build
	$(PYTHON) $< $(COOKIE_OPTION) --output $@

build/t03-bang.hex: t03-bang/make_payload.py FORCE | build
	$(PYTHON) $< $(COOKIE_OPTION) --output $@

build/t04-rumble.hex: t04-rumble/make_payload.py FORCE | build
	$(PYTHON) $< $(COOKIE_OPTION) --output $@

build/t05-boom.hex: t05-boom/make_payload.py FORCE | build
	$(PYTHON) $< $(COOKIE_OPTION) --output $@

build/t06-kaboom.hex: t06-kaboom/make_payload.py FORCE | build
	$(PYTHON) $< $(COOKIE_OPTION) --output $@

check-t01: build/t01-smoke.hex
	test "$$(wc -c < $<)" -gt 0
	grep -q "d5 93 04 08" $<

check-t02: build/t02-fizz.hex
	test "$$(wc -c < $<)" -gt 0
	grep -q "02 94 04 08" $<

check-t03: build/t03-bang.hex
	test "$$(wc -c < $<)" -gt 0
	grep -q "53 94 04 08" $<

check-t04: build/t04-rumble.hex
	test "$$(wc -c < $<)" -gt 0
	grep -q "14 95 04 08" $<

check-t05: build/t05-boom.hex
	test "$$(wc -c < $<)" -gt 0
	grep -q "84 95 04 08" $<

check-t06: build/t06-kaboom.hex
	test "$$(wc -c < $<)" -gt 0
	grep -q "40 31 68 55" $<

check: check-t01 check-t02 check-t03 check-t04 check-t05 check-t06

check-bufbomb: check
	for level in t01-smoke t02-fizz t03-bang t04-rumble t05-boom; do \
		materials/hex2raw < build/$$level.hex | materials/bufbomb -u "$(USER_ID)" | \
			grep -q "VALID"; \
	done
	for run in 1 2 3 4 5; do \
		for payload in 1 2 3 4 5; do \
			materials/hex2raw < build/t06-kaboom.hex; \
		done | materials/bufbomb -u "$(USER_ID)" -n | \
			grep -q "VALID"; \
	done

FORCE:

clean:
	rm -rf build
