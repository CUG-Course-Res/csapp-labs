#!/usr/bin/env python3

from __future__ import annotations

import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from elf32 import Elf32

R_386_GOT32X = 43
R_386_GOTPC = 10


def restore_pic(source: Path, destination: Path) -> None:
    data = bytearray(source.read_bytes())
    elf = Elf32(data)
    elf.restore_empty_relocations(
        ".rel.text",
        [
            (0x0C, "_GLOBAL_OFFSET_TABLE_", R_386_GOTPC),
            (0x61, "_GLOBAL_OFFSET_TABLE_", R_386_GOTPC),
            (0x92, "yAnKQn", R_386_GOT32X),
            (0xA8, "yAnKQn", R_386_GOT32X),
            (0xCF, "yAnKQn", R_386_GOT32X),
            (0x119, "_GLOBAL_OFFSET_TABLE_", R_386_GOTPC),
            (0x11F, "aQSEth", R_386_GOT32X),
            (0x133, "aQSEth", R_386_GOT32X),
        ],
    )

    for section_name, replacement in (
        (".text.__x86.get_pc_thunk.ax", b"\x8b\x04\x24\xc3"),
        (".text.__x86.get_pc_thunk.bx", b"\x8b\x1c\x24\xc3"),
    ):
        offset, size = elf.section(section_name)
        if size != len(replacement):
            raise ValueError(f"{section_name} has unexpected size")
        data[offset:offset + size] = replacement

    destination.write_bytes(data)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    restore_pic(args.source, args.destination)


if __name__ == "__main__":
    main()
