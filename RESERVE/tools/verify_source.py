from pathlib import Path
import hashlib
import sys

ROOT = Path(__file__).resolve().parents[1]
FILES = {
    "original EXE": ROOT / "reference" / "Покер Офлайн-original.exe",
    "working EXE copy": ROOT / "Покер Офлайн.exe",
    "main module": ROOT / "reference" / "analysis" / "poker_pc.pyc",
}
EXPECTED_EXE_SHA256 = "5382e1776a10a91f973bd21b990ad997aab9fde125da658f8a39834e8bc1dbdb"

def sha256(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

failed = False
for label, path in FILES.items():
    if not path.is_file():
        print(f"MISSING: {label}: {path}")
        failed = True
        continue
    digest = sha256(path)
    print(f"{label}: {path.stat().st_size} bytes SHA256={digest}")
    if label != "main module" and digest != EXPECTED_EXE_SHA256:
        print("  ERROR: EXE hash differs from recorded original")
        failed = True

pyc = FILES["main module"]
if pyc.is_file():
    head = pyc.read_bytes()[:8]
    print("main module first 8 bytes:", head.hex(" "))
    if head[:1] == b"\xe3":
        print("format hint: marshal TYPE_CODE ('c') with FLAG_REF (0x80); not a .pyc magic number")
    else:
        print("format hint: unexpected root marker; inspect before parsing")

if failed:
    sys.exit(1)
print("Source integrity check: OK")
