#!/usr/bin/env python3
"""Build the return-address payload for the smoke level."""

from __future__ import annotations

import argparse
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))

from payload_common import OFFSET_TO_RETURN, SMOKE, little_endian, write_hex


parser = argparse.ArgumentParser()
parser.add_argument("--output", type=pathlib.Path, default=pathlib.Path("build/t01-smoke.hex"))
args = parser.parse_args()

payload = b"A" * OFFSET_TO_RETURN + little_endian(SMOKE)
write_hex(args.output, payload)
