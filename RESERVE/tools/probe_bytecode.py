#!/usr/bin/env python3
"""Read-only probe for the extracted poker_pc.pyc file.

This script does not modify the input. It reports its byte prefix, hashes,
and whether the local interpreter's marshal reader accepts the object.
"""
from pathlib import Path
import hashlib
import marshal
import sys

path = Path(__file__).resolve().parents[1] / "reference" / "analysis" / "poker_pc.pyc"
data = path.read_bytes()
print("path:", path)
print("size:", len(data))
print("sha256:", hashlib.sha256(data).hexdigest())
print("prefix:", data[:32].hex(" "))
print("python:", sys.version)
for offset in (0, 4, 8, 12, 16, 20):
    try:
        obj = marshal.loads(data[offset:])
    except Exception as exc:
        print(f"marshal offset {offset}: {type(exc).__name__}: {exc}")
    else:
        print(f"marshal offset {offset}: OK ({type(obj).__name__})")
try:
    obj = marshal.loads(bytes([data[0] & 0x7f]) + data[1:])
except Exception as exc:
    print("first-byte flag probe:", type(exc).__name__ + ":", exc)
else:
    print("first-byte flag probe: OK", type(obj).__name__)
