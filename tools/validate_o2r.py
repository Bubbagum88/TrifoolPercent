#!/usr/bin/env python3
"""Validate a TrifoolPercent.o2r archive. Fails loud on drift.

Checks every resource entry in the zip for shapes that caused past crashes:

- No empty entries. An empty resource whose name SoH tries to load crashes the
  renderer (seen on Nov 1 for chest/light Skel limb-list entries).
- Binary resources carry the 16-byte LUS common header (zero endian marker,
  4-byte type code at offset 4, resource-id placeholder 0xDEADBEEFDEADBEEF at
  offset 12).
- XML resources start with '<' at offset 0 — Fast64's SoH-XML export shape.
- Every entry is one or the other; anything else is unknown and logged.

Usage: validate_o2r.py <archive.o2r>

Exit 0 on clean, non-zero with a listing of offending entries on drift.

Note: this does not yet cross-check G_VTX_OTR_HASH operands against CRC64 of
registered zip-entry paths; that needs Shipwright's LUS binary-resource layout
populated. Added in a follow-up once that read is done.
"""

import sys
import zipfile
from pathlib import Path

LUS_HEADER_PREFIX = b"\x00\x00\x00\x00"
RESOURCE_ID_PLACEHOLDER = b"\xef\xbe\xad\xde\xef\xbe\xad\xde"
HEADER_SIZE = 0x48


def check_entry(name: str, data: bytes) -> list[str]:
    problems: list[str] = []
    if not data:
        return ["empty"]
    if data[:1] == b"<":
        return []
    if data[:4] != LUS_HEADER_PREFIX:
        problems.append(f"unknown header: starts with {data[:16].hex()}")
        return problems
    if len(data) < HEADER_SIZE:
        problems.append(f"shorter than LUS header: {len(data)} bytes")
        return problems
    if data[12:20] != RESOURCE_ID_PLACEHOLDER:
        problems.append(
            f"missing resource-id placeholder at 0x0C: found {data[12:20].hex()}"
        )
    return problems


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    archive = Path(sys.argv[1])
    bad: list[tuple[str, list[str]]] = []
    with zipfile.ZipFile(archive) as zf:
        entries = [n for n in zf.namelist() if not n.endswith("/")]
        for name in entries:
            if name == "manifest.json":
                continue
            problems = check_entry(name, zf.read(name))
            if problems:
                bad.append((name, problems))
    checked = len(entries) - 1
    if bad:
        print(f"{archive}: {len(bad)} of {checked} entries failed validation")
        for name, problems in bad:
            print(f"  {name}")
            for p in problems:
                print(f"    - {p}")
        return 1
    print(f"{archive}: {checked} entries OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
