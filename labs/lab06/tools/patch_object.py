#!/usr/bin/env python3
"""Small ELF32 relocatable-object helper for the link/ELF exercise.

The script never edits the supplied material in place.  It writes a copy under
build/ and only changes the section bytes required by the selected phase.
"""

from __future__ import annotations

import argparse
import pathlib
import struct
import sys

ELF_HEADER = struct.Struct("<16sHHIIIIIHHHHHH")
SECTION_HEADER = struct.Struct("<IIIIIIIIII")


class Elf32:
    def __init__(self, data: bytearray) -> None:
        self.data = data
        header = ELF_HEADER.unpack_from(data)
        if header[0][:4] != b"\x7fELF" or header[0][4] != 1 or header[0][5] != 1:
            raise ValueError("expected a little-endian ELF32 object")
        self.section_offset = header[6]
        self.section_count = header[12]
        self.section_size = header[11]
        self.string_index = header[13]
        self.sections = [
            SECTION_HEADER.unpack_from(data, self.section_offset + i * self.section_size)
            for i in range(self.section_count)
        ]
        names = self.section_data(self.string_index)
        self.names = [self.c_string(names, section[0]) for section in self.sections]

    def section_data(self, index: int) -> bytes:
        offset, size = self.sections[index][4], self.sections[index][5]
        return bytes(self.data[offset:offset + size])

    @staticmethod
    def c_string(data: bytes, offset: int) -> str:
        end = data.find(b"\0", offset)
        return data[offset:end].decode("ascii")

    def section(self, name: str) -> tuple[int, int]:
        try:
            index = self.names.index(name)
        except ValueError as error:
            raise ValueError(f"section {name!r} not found") from error
        header = self.sections[index]
        return header[4], header[5]

    def write_section(self, name: str, replacement: bytes) -> None:
        offset, size = self.section(name)
        if len(replacement) != size:
            raise ValueError(f"{name} requires {size} bytes, got {len(replacement)}")
        self.data[offset:offset + size] = replacement


def patch_phase1(source: pathlib.Path, destination: pathlib.Path, student_id: str) -> None:
    data = bytearray(source.read_bytes())
    elf = Elf32(data)
    offset, size = elf.section(".data")
    section = bytearray(data[offset:offset + size])
    # The relocation addend in phase1's do_phase points at .data+0x9a.
    # Keep the rest of the data section byte-for-byte unchanged.
    string_offset = 0x9A
    encoded = section[string_offset:string_offset + 100]
    if len(student_id.encode("ascii")) > 99:
        raise ValueError("student id must fit in the phase1 data buffer")
    # Keep the original bytes as a stable analysis artifact and place the
    # requested output at the call-site string location.
    section[string_offset:string_offset + 100] = student_id.encode("ascii").ljust(
        100, b"\0"
    )
    data[offset:offset + size] = section
    destination.write_bytes(data)
    print(f"phase1: replaced {len(encoded)} data bytes at .data+0x{string_offset:x}")


def patch_phase2(
    source: pathlib.Path, destination: pathlib.Path, student_id: str
) -> None:
    data = bytearray(source.read_bytes())
    elf = Elf32(data)
    offset, size = elf.section(".text")
    text = bytearray(data[offset:offset + size])
    start = 0x91
    student_bytes = student_id.encode("ascii") + b"\0"
    # Reuse the existing puts sequence at .text+0x7e.  Store the embedded
    # string address in the caller-argument slot expected by that sequence,
    # then jump into it.  Its existing epilogue restores this frame and
    # returns normally, without requiring a new relocation entry.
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
    code += student_bytes
    struct.pack_into("<i", code, 10, string_offset - (start + 8))
    body = bytes(code)
    if start + len(body) > size:
        raise ValueError("phase2 text section is shorter than expected")
    text[start:start + len(body)] = body
    text[start + len(body):0xD5] = b"\x90" * (0xD5 - start - len(body))
    data[offset:offset + size] = text
    destination.write_bytes(data)
    print(f"phase2: embedded {student_id!r} in .text+0x{string_offset:x}")


def inspect(paths: list[pathlib.Path]) -> None:
    for path in paths:
        elf = Elf32(bytearray(path.read_bytes()))
        print(path)
        for index, name in enumerate(elf.names):
            header = elf.sections[index]
            print(f"  {index:2d} {name:24s} offset=0x{header[4]:x} size=0x{header[5]:x}")


def main() -> None:
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="command", required=True)
    p1 = sub.add_parser("phase1")
    p1.add_argument("source", type=pathlib.Path)
    p1.add_argument("destination", type=pathlib.Path)
    p1.add_argument("--student-id", default="STUDENT_ID")
    p2 = sub.add_parser("phase2")
    p2.add_argument("source", type=pathlib.Path)
    p2.add_argument("destination", type=pathlib.Path)
    p2.add_argument("--student-id", default="STUDENT_ID")
    pi = sub.add_parser("inspect")
    pi.add_argument("paths", type=pathlib.Path, nargs="+")
    args = parser.parse_args()
    if args.command == "phase1":
        patch_phase1(args.source, args.destination, args.student_id)
    elif args.command == "phase2":
        patch_phase2(args.source, args.destination, args.student_id)
    else:
        inspect(args.paths)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
