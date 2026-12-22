#!/usr/bin/env python3
"""Cross-platform comparison of acceptance runs (W14-H). Stdlib only, Python 3.11+.

usage: compare.py DIR [DIR ...]      each DIR holds matrix.json (duel/release/linux/matrix.py --json) and slice.txt
                                     (slice_transcript.py); the directory name is the platform label.
Checks, in this order, and stops listing at the first difference of each kind:
  REVISION   every platform ran the same git revision
  FAILED     no platform has a failing suite
  SUITES     every platform ran the same set of suites with the same number of tests
  SLICE      the slice transcripts are byte-identical (line endings normalized) and carry a state hash
Output is a table plus one line per divergence; exit 0 only with no divergence. A platform that is missing is a divergence too: the
comparison needs at least two. The text has no timestamp and no host path.
"""
import json
import sys
from pathlib import Path


def load(directory):
    d = Path(directory)
    matrix = json.loads((d / "matrix.json").read_text(encoding="utf-8"))
    transcript = (d / "slice.txt").read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
    return d.name, matrix, transcript


def first_line_difference(a, b):
    la, lb = a.split("\n"), b.split("\n")
    for i in range(max(len(la), len(lb))):
        x = la[i] if i < len(la) else "<end>"
        y = lb[i] if i < len(lb) else "<end>"
        if x != y:
            return i + 1, x[:80], y[:80]
    return None


def compare(runs):
    """runs: list of (label, matrix, transcript). Returns (table lines, divergences)."""
    bad = []
    if len(runs) < 2:
        bad.append("COUNT: the comparison needs at least two platforms")
    rows = ["| Platform | Revision | Suites | Tests | Failed | Slice hash |", "|---|---|---|---|---|---|"]
    for label, m, t in runs:
        h = next((ln.split()[1] for ln in t.split("\n") if ln.startswith("state_hash ")), None)
        s = m["summary"]
        rows.append(f"| {label} | {m['toolchain']['git']} | {s['suites']} | {s['tests']} | {s['failed']} | `{(h or 'none')[:16]}` |")
        if h is None:
            bad.append(f"SLICE: {label} transcript has no state hash")
    base = runs[0] if runs else None
    for label, m, t in runs[1:]:
        if m["toolchain"]["git"] != base[1]["toolchain"]["git"]:
            bad.append(f"REVISION: {label} ran {m['toolchain']['git']}, {base[0]} ran {base[1]['toolchain']['git']}")
    for label, m, _t in runs:
        failed = [s["suite"] for s in m["suites"] if s["status"] != "PASS"]
        if failed:
            bad.append(f"FAILED: {label}: {', '.join(failed[:5])}")
    if base:
        want = {s["suite"]: s.get("tests") for s in base[1]["suites"]}
        for label, m, _t in runs[1:]:
            got = {s["suite"]: s.get("tests") for s in m["suites"]}
            for name in sorted(set(want) | set(got)):
                if want.get(name, "missing") != got.get(name, "missing"):
                    bad.append(f"SUITES: {name}: {base[0]} {want.get(name, 'missing')} tests, {label} {got.get(name, 'missing')}")
                    break
        for label, _m, t in runs[1:]:
            diff = first_line_difference(base[2], t)
            if diff:
                bad.append(f"SLICE: line {diff[0]} differs: {base[0]} {diff[1]!r} / {label} {diff[2]!r}")
    return rows, bad


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    try:
        runs = [load(d) for d in argv[1:]]
    except (OSError, ValueError, KeyError) as error:
        print(f"MISSING: {type(error).__name__}: {Path(getattr(error, 'filename', None) or 'input').parent.name}/{Path(getattr(error, 'filename', None) or 'input').name}")
        return 1
    rows, bad = compare(runs)
    print("\n".join(rows))
    print()
    print("\n".join(bad) if bad else "No divergence between platforms.")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
