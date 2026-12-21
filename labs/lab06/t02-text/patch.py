#!/usr/bin/env python3

from __future__ import annotations

import argparse
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from elf32 import Elf32


def patch_student_id(source: Path, destination: Path, student_id: str) -> None:
    data = bytearray(source.read_bytes())
    elf = Elf32(data)
    offset, size = elf.section(".text")
    text = bytearray(data[offset:offset + size])

    start = 0x91
    code = bytearray(b"\x55\x89\xe5")
    code += b"\xe8\x00\x00\x00\x00\x58"
    code += b"\x05\x00\x00\x00\x00"
    code += b"\x8b\x55\x00"
    code += b"\x8b\x4d\x04"
    code += b"\x83\xec\x10"
    code += b"\x89\x14\x24"
    code += b"\x89\x4c\x24\x04"
    code += b"\x89\xe5"
    code += b"\x89\x45\x0c"

    jump_offset = start + len(code)
    code += b"\xe9" + struct.pack("<i", 0x7E - (jump_offset + 5))
    string_offset = start + len(code)
    code += student_id.encode("ascii") + b"\0"

    struct.pack_into("<i", code, 10, string_offset - (start + 8))
    if start + len(code) > size:
        raise ValueError("phase2 .text section is too short")

    text[start:start + len(code)] = code
    text[start + len(code):0xD5] = b"\x90" * (0xD5 - start - len(code))
    data[offset:offset + size] = text
    destination.write_bytes(data)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--student-id", default="STUDENT_ID")
    args = parser.parse_args()
    patch_student_id(args.source, args.destination, args.student_id)


if __name__ == "__main__":
    main()
