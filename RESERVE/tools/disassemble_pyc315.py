#!/usr/bin/env python3
"""Read-only CPython 3.15 marshal decoder/disassembler for the original module."""
from pathlib import Path
import io
import json
from importlib.metadata import version as package_version
import sys

from xdis.disasm import disco, get_opcode
from xdis.magics import magic_int2tuple
from xdis.unmarshal import load_code
from xdis.version_info import PythonImplementation

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "reference" / "analysis" / "poker_pc.pyc"
OUT = ROOT / "analysis-output"
OUT.mkdir(exist_ok=True)

# The EXE bundles python315.dll. xdis 6.3.1 maps final CPython 3.15 to magic 3666.
MAGIC = 3666
raw = SOURCE.read_bytes()
if not raw or raw[0] != 0xE3:
    raise SystemExit(f"Unexpected marshal root tag: {raw[:8].hex()}")

objects = {}
code = load_code(raw, MAGIC, code_objects=objects)
if not hasattr(code, "co_code"):
    raise SystemExit(f"Root object is not a code object: {type(code)!r}")

version = magic_int2tuple(MAGIC)
opc = get_opcode(version, PythonImplementation.CPython, magic_int=MAGIC)
stream = io.StringIO()
disco(
    version_tuple=version,
    co=code,
    timestamp=None,
    out=stream,
    magic_int=MAGIC,
    python_implementation=PythonImplementation.CPython,
    asm_format="extended",
)
text = stream.getvalue()
if len(text) < 1000 or "PokerPCApp" not in text:
    raise SystemExit("Disassembly output failed sanity checks; refusing to publish it.")

(OUT / "poker_pc.dis.txt").write_text(text, encoding="utf-8")
summary = {
    "source": str(SOURCE.relative_to(ROOT)),
    "source_bytes": len(raw),
    "magic_int": MAGIC,
    "python_version": ".".join(map(str, version)),
    "code_objects": len(objects),
    "root_name": code.co_name,
    "root_filename": code.co_filename,
    "disassembly_bytes": len(text.encode("utf-8")),
    "xdis_version": package_version("xdis"),
}
(OUT / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
print(json.dumps(summary, indent=2))
