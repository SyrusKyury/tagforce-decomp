#!/usr/bin/env python3
"""Checks a folder of cards the way the game will use it, and plays random duels with them.

usage: check_cards.py CARDS_ROOT [--duels N] [--output FILE.tfcards]

  1. compiles the folder (duel/content/compile): shape of card.toml, file names, duplicate ids;
  2. loads the catalog in the engine: every script runs once, its parts must fit together;
  3. plays N random duels (default 20) and reports effects that failed.
Exit status 0 only when there was nothing to report. Needs gcc or clang (CC chooses another compiler).
"""
import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
CATALOG = HERE.parent
sys.path.insert(0, str(CATALOG.parent / "content" / "compile"))
import compile_catalog  # noqa: E402


def build(folder):
    """Compiles the checker with the engine into `folder` and returns the program."""
    lua = CATALOG.parents[1] / "third_party" / "lua" / "src"
    dirs = [CATALOG] + [(CATALOG / rel).resolve() for rel in (CATALOG / "deps.txt").read_text().split()]
    sources = [str(HERE / "check_main.c")] + [str(p) for d in dirs for p in sorted(d.glob("*.c")) if not p.name.startswith("test_")]
    sources += [str(p) for p in sorted(lua.glob("*.c"))]
    exe = Path(folder) / "check"
    cmd = [os.environ.get("CC", "gcc"), "-std=c17", "-O2", "-w", *[f"-I{d}" for d in dirs], f"-I{lua}", *sources, "-o", str(exe), "-lm"]
    done = subprocess.run(cmd, capture_output=True, text=True)
    if done.returncode:
        raise RuntimeError(done.stderr)
    return exe


def check(root, duels, output=None):
    """Returns (exit status, text)."""
    try:
        data, count, refused = compile_catalog.compile_folder(root)
    except ValueError as e:
        return 1, f"error: {e}\n"
    lines = "".join(f"{folder}: {why}\n" for folder, why in refused)
    if data is None:
        return 1, lines + "no valid card\n"
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(output) if output else Path(tmp) / "cards.tfcards"
        path.write_bytes(data)
        run = subprocess.run([str(build(tmp)), str(path), str(duels)], capture_output=True, text=True, errors="replace")
    return (1 if refused or run.returncode else 0), lines + run.stdout + run.stderr


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("root")
    ap.add_argument("--duels", type=int, default=20)
    ap.add_argument("--output")
    a = ap.parse_args()
    status, text = check(a.root, max(a.duels, 0), a.output)
    print(text, end="")
    return status


if __name__ == "__main__":
    sys.exit(main())
