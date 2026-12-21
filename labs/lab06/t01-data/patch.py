#!/usr/bin/env python3

from __future__ import annotations

import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from elf32 import Elf32


def patch_student_id(source: Path, destination: Path, student_id: str) -> None:
    data = bytearray(source.read_bytes())
    elf = Elf32(data)
    offset, size = elf.section(".data")
    section = bytearray(data[offset:offset + size])

    start = 0x9A
    encoded = student_id.encode("ascii")
    if len(encoded) > 99:
        raise ValueError("student id is too long for phase1")

    section[start:start + 100] = encoded.ljust(100, b"\0")
    data[offset:offset + size] = section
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
