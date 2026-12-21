#!/usr/bin/env python3
"""Return the two words of the double checked by phase1."""

import struct


def phase1_input() -> str:
    integer = 0x097684A1
    value = float(integer)
    low, high = struct.unpack("<II", struct.pack("<d", value))
    return f"{low} {high}"


print(phase1_input())
