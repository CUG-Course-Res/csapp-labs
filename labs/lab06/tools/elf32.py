#!/usr/bin/env python3
"""The small part of ELF32 needed by the six link exercises."""

from __future__ import annotations

import struct

ELF_HEADER = struct.Struct("<16sHHIIIIIHHHHHH")
SECTION_HEADER = struct.Struct("<IIIIIIIIII")
SYMBOL = struct.Struct("<IIIBBH")
REL_ENTRY = struct.Struct("<II")


class Elf32:
    def __init__(self, data: bytearray):
        self.data = data
        header = ELF_HEADER.unpack_from(data)
        if header[0][:4] != b"\x7fELF" or header[0][4:6] != b"\x01\x01":
            raise ValueError("expected a little-endian ELF32 object")

        self.section_offset = header[6]
        self.section_size = header[11]
        self.section_count = header[12]
        self.string_index = header[13]
        self.sections = [
            SECTION_HEADER.unpack_from(
                data, self.section_offset + index * self.section_size
            )
            for index in range(self.section_count)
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

    def section_index(self, name: str) -> int:
        try:
            return self.names.index(name)
        except ValueError as error:
            raise ValueError(f"section {name!r} not found") from error

    def section(self, name: str) -> tuple[int, int]:
        header = self.sections[self.section_index(name)]
        return header[4], header[5]

    def symbols(self) -> dict[str, int]:
        index = self.section_index(".symtab")
        string_index = self.sections[index][6]
        strings = self.section_data(string_index)
        offset, size = self.sections[index][4], self.sections[index][5]

        result: dict[str, int] = {}
        for symbol_index in range(size // SYMBOL.size):
            values = SYMBOL.unpack_from(
                self.data, offset + symbol_index * SYMBOL.size
            )
            name_offset = values[0]
            if name_offset:
                name = self.c_string(strings, name_offset)
                result.setdefault(name, symbol_index)
        return result

    def restore_empty_relocations(
        self,
        section_name: str,
        replacements: list[tuple[int, str, int]],
    ) -> None:
        index = self.section_index(section_name)
        header = self.sections[index]
        offset, size, entry_size = header[4], header[5], header[9]
        if entry_size != REL_ENTRY.size or size % entry_size:
            raise ValueError(f"{section_name} does not contain ELF32 REL records")

        records = [
            REL_ENTRY.unpack_from(self.data, offset + record * entry_size)
            for record in range(size // entry_size)
        ]
        empty = [
            record for record, (_, info) in enumerate(records) if info == 0
        ]
        if len(empty) != len(replacements):
            raise ValueError(
                f"{section_name} has {len(empty)} empty relocations, "
                f"expected {len(replacements)}"
            )

        symbols = self.symbols()
        for record_index, (relocation, symbol_name, relocation_type) in zip(
            empty, replacements
        ):
            if symbol_name not in symbols:
                raise ValueError(f"symbol {symbol_name!r} not found")
            symbol_index = symbols[symbol_name]
            info = (symbol_index << 8) | relocation_type
            REL_ENTRY.pack_into(
                self.data,
                offset + record_index * entry_size,
                relocation,
                info,
            )
