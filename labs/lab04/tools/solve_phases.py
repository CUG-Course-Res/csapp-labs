#!/usr/bin/env python3
"""Derive the required inputs for all phases in the supplied bomb."""

from __future__ import annotations

import struct


def phase0() -> str:
    return "A text line is a sequence of ASCII characters."


def phase1() -> str:
    # phase_1 converts the immediate integer to a double with fild and
    # compares the two 32-bit words of that double with two decimal inputs.
    integer = 0x097684A1
    value = float(integer)
    low, high = struct.unpack("<II", struct.pack("<d", value))
    return f"{low} {high}"


def phase2() -> str:
    values = [0x86]
    for index in range(1, 9):
        values.append(values[-1] - 2 * index + 1)
    return " ".join(str(value) for value in values)


def phase3() -> str:
    # The jump table accepts 0xfe through 0x107.  The first entry already
    # maps to 0xbd, so it is the shortest canonical decimal answer.
    return "254 189"


def phase4() -> str:
    return "1 13"


def phase5() -> str:
    return "0 48"


def phase6() -> str:
    return "5 6 2 7 3 4 1"


def all_phases() -> list[str]:
    return [phase0(), phase1(), phase2(), phase3(), phase4(), phase5(), phase6()]


if __name__ == "__main__":
    print("\n".join(all_phases()))
