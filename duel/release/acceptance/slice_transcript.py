#!/usr/bin/env python3
"""Builds the card-engine slice (duel/release/browser) natively and writes its transcript for one seed (W14-H).

usage: slice_transcript.py OUT.txt [SEED]       the compiler is $CC or gcc; the C library of the host is the only platform input.
The sources are the browser slice, its deps.txt directories and the vendored Lua, as in the browser suite. Stdlib only.
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = next(p for p in Path(__file__).resolve().parents if (p / "docs" / "duel-engine").is_dir())
BROWSER = REPO / "duel" / "release" / "browser"
LUA = REPO / "third_party" / "lua" / "src"


def build_and_run(seed=20260101):
    cc = os.environ.get("CC", "gcc")
    srcs = [BROWSER / "slice.c", BROWSER / "wasm" / "slice_main.c"]
    incs = [f"-I{BROWSER}", f"-isystem{LUA}"]
    for rel in (BROWSER / "deps.txt").read_text().split():
        d = (BROWSER / rel).resolve()
        incs.append(f"-I{d}")
        srcs += sorted(p for p in d.glob("*.c") if not p.name.startswith("test_"))
    with tempfile.TemporaryDirectory() as tmp:
        objs = []
        for src in sorted(LUA.glob("*.c")):
            obj = str(Path(tmp) / (src.stem + ".o"))
            r = subprocess.run([cc, "-std=c99", "-O1", "-c", str(src), f"-I{LUA}", "-o", obj], capture_output=True, text=True)
            if r.returncode:
                raise RuntimeError(r.stderr[-400:])
            objs.append(obj)
        exe = str(Path(tmp) / ("slice.exe" if os.name == "nt" else "slice"))
        r = subprocess.run([cc, "-std=c17", "-O1", *incs, *map(str, srcs), *objs, "-lm", "-o", exe], capture_output=True, text=True)
        if r.returncode:
            raise RuntimeError(r.stderr[-400:])
        run = subprocess.run([exe, str(seed)], capture_output=True, timeout=120)
        if run.returncode:
            raise RuntimeError(f"the slice exited with {run.returncode}")
        return run.stdout.replace(b"\r\n", b"\n").decode("utf-8")      # a Windows C runtime writes CRLF in text mode


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    text = build_and_run(int(argv[2]) if len(argv) > 2 else 20260101)
    Path(argv[1]).write_bytes(text.replace("\r\n", "\n").encode("utf-8"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
