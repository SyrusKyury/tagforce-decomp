#!/usr/bin/env python3
"""Builds this directory's C17 sources with strict diagnostics and sanitizers, runs the tests and reconciles the
function inventory with the executed assertions (docs/duel-engine/quality/check_mapping.py). Stdlib only.

usage: run_tests.py            exit 0 only when every test passed and every function is mapped to a passing test
Test names are the lines "PASS <name>" printed by the test program; any other output line is shown as is.
"""
import csv
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent

CHECK = next(p for p in HERE.parents if (p / "docs" / "duel-engine" / "quality" / "check_mapping.py").exists()) \
    / "docs" / "duel-engine" / "quality" / "check_mapping.py"
FLAGS = ["-std=c17", "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wshadow", "-Werror", "-O1", "-g"]
SANITIZE = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"]


def main():
    sources = sorted(str(p) for p in HERE.glob("*.c"))
    lua_src = HERE.parents[2] / "third_party" / "lua" / "src"
    includes = [f"-I{HERE}", f"-isystem{lua_src}"]
    deps = HERE / "deps.txt"        # one relative directory per line: its headers and non-test sources are built in
    for rel in (deps.read_text().split() if deps.exists() else []):
        d = (HERE / rel).resolve()
        includes.append(f"-I{d}")
        sources += sorted(str(p) for p in d.glob("*.c") if not p.name.startswith("test_"))
    revision = subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=HERE, capture_output=True, text=True).stdout.strip() or "unknown"
    with tempfile.TemporaryDirectory() as tmp:
        exe = str(Path(tmp) / "tests")
        # The vendored Lua is compiled once, with its own flags (never our strict set), and linked in.
        lua_objs = []
        for src in sorted(lua_src.glob("*.c")):
            obj = str(Path(tmp) / (src.stem + ".o"))
            cc0 = subprocess.run(["gcc", "-std=c99", "-O1", "-c", str(src), f"-I{lua_src}", "-o", obj], capture_output=True, text=True)
            if cc0.returncode:
                print(cc0.stderr)
                return 1
            lua_objs.append(obj)
        evidence = "gcc strict + asan + ubsan"
        cc = subprocess.run(["gcc", *FLAGS, *SANITIZE, *includes, *sources, *lua_objs, "-o", exe, "-lm"], capture_output=True, text=True)
        if cc.returncode:
            # A host without the sanitizer runtimes still gets the strict build; the evidence says so.
            cc = subprocess.run(["gcc", *FLAGS, *includes, *sources, *lua_objs, "-o", exe, "-lm"], capture_output=True, text=True)
            evidence = "gcc strict only (sanitizer runtimes not available on this host)"
            if cc.returncode:
                print(cc.stderr)
                return 1
        print(f"build: {evidence}")
        cards = str(Path(tmp) / "lab.tfcards")      # the example cards, compiled the way an author does it
        made = subprocess.run([sys.executable, str(HERE.parents[1] / "content" / "compile" / "compile_catalog.py"),
                               str(HERE.parents[1] / "catalog" / "fixtures" / "cards"), cards], capture_output=True, text=True)
        if made.returncode:
            print(made.stdout + made.stderr)
            return 1
        run = subprocess.run([exe, cards], capture_output=True, text=True)
        print(run.stdout, end="")
        if run.returncode:
            print(run.stderr)
            print(f"tests exited with {run.returncode}")
            return 1
        passed = [ln[5:] for ln in run.stdout.splitlines() if ln.startswith("PASS ")]
        results = Path(tmp) / "results.csv"
        with results.open("w", newline="") as fh:
            w = csv.writer(fh)
            w.writerow(["configuration", "test", "revision", "status", "evidence"])
            for name in passed:
                w.writerow(["c17", name, revision, "PASS", evidence])
        chk = subprocess.run([sys.executable, str(CHECK), str(HERE / "inventory.csv"), str(HERE / "function-tests.csv"),
                              str(results), revision], capture_output=True, text=True)
        print(chk.stdout.strip() or chk.stderr.strip())
        return chk.returncode


if __name__ == "__main__":
    sys.exit(main())
