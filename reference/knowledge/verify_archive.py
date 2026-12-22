#!/usr/bin/env python3
"""Verify delivered paths and SHA-256 using Python's standard library."""
from hashlib import sha256
from pathlib import Path
import sys

root = Path(__file__).resolve().parent
failures = []
count = 0
for row in (root / "SHA256SUMS").read_text(encoding="utf-8").splitlines():
    expected, name = row.split("  ", 1)
    target = root / name
    if not target.resolve().is_relative_to(root) or not target.is_file():
        failures.append(name)
        continue
    with target.open("rb") as stream:
        actual = sha256(stream.read()).hexdigest()
    if actual != expected:
        failures.append(name)
    count += 1
if failures:
    print("FAILED:", *failures, sep="\n", file=sys.stderr)
    sys.exit(1)
print(f"Verified {count} files against SHA256SUMS")
