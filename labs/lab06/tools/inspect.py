#!/usr/bin/env python3

from __future__ import annotations

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from elf32 import Elf32


def inspect(path: Path) -> None:
    elf = Elf32(bytearray(path.read_bytes()))
    print(path)
    for index, name in enumerate(elf.names):
        header = elf.sections[index]
        print(
            f"  {index:2d} {name:32s} "
            f"offset=0x{header[4]:x} size=0x{header[5]:x}"
        )


for argument in sys.argv[1:]:
    inspect(Path(argument))
