#!/usr/bin/env python3

from __future__ import annotations

import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from elf32 import Elf32

R_386_32 = 1
R_386_PC32 = 2


def restore_relocations(source: Path, destination: Path) -> None:
    data = bytearray(source.read_bytes())
    elf = Elf32(data)
    elf.restore_empty_relocations(
        ".rel.text",
        [
            (0x9A, "yAnKQn", R_386_32),
            (0xAB, "yAnKQn", R_386_32),
            (0xDD, "yAnKQn", R_386_32),
            (0x110, "transform_code", R_386_PC32),
            (0x15C, "AycPNh", R_386_32),
            (0x24E, "encoder", R_386_32),
            (0x263, "tqdzfNje", R_386_32),
        ],
    )
    destination.write_bytes(data)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    restore_relocations(args.source, args.destination)


if __name__ == "__main__":
    main()
