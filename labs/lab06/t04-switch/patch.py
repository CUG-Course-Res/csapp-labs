#!/usr/bin/env python3

from __future__ import annotations

import argparse
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from elf32 import Elf32


def patch_switch_table(source: Path, destination: Path) -> None:
    data = bytearray(source.read_bytes())
    elf = Elf32(data)
    cookie = b"SNXGJTCFP"
    output = b"191220086"
    targets = {
        ord("0"): 0x106,
        ord("1"): 0x10C,
        ord("2"): 0xFA,
        ord("6"): 0xCA,
        ord("8"): 0x76,
        ord("9"): 0x91,
    }

    if len(cookie) != len(output):
        raise ValueError("cookie and output must have the same length")

    offset, size = elf.section(".rodata")
    table = bytearray(data[offset:offset + size])
    for character, expected in zip(cookie, output):
        table_offset = 4 + (character - ord("A")) * 4
        struct.pack_into("<I", table, table_offset, targets[expected])
    data[offset:offset + size] = table
    destination.write_bytes(data)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    patch_switch_table(args.source, args.destination)


if __name__ == "__main__":
    main()
