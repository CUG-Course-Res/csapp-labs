#!/usr/bin/env python3
"""Derive the required inputs for the supplied bomb's phases 0 through 2."""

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


if __name__ == "__main__":
    print(phase0())
    print(phase1())
    print(phase2())
    print(phase3())
