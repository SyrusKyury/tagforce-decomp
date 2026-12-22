#!/usr/bin/env python3
"""Checks the duel engine as a whole: what the per-directory suites cannot see, then every suite.

usage: duel_check.py [--allow-no-sanitizers] [--jobs N]
  1. header names are unique and every C header of duel/ compiles in ONE translation unit (conflicting names, shared guards);
  2. no module defines its own numeric journal event code (they belong in journal/duel_event_kinds.h);
  3. every duel/**/run_tests.py passes. A suite that fell back to a build without sanitizers is a failure, because its evidence
     says less than the standard asks for (--allow-no-sanitizers accepts it and reports the count);
  4. every duel/**/test_*.py passes.
Exit 0 only when all of it holds. Needs gcc. Stdlib only.
"""
import argparse
import os
import re
import subprocess
import sys
import tempfile
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
DUEL = REPO / "duel"


def headers():
    return sorted(DUEL.rglob("*.h"))


def check_headers():
    """Return the problems found when all headers meet."""
    by_name = defaultdict(list)
    for h in headers():
        by_name[h.name].append(str(h.relative_to(REPO)))
    problems = [f"header name used twice: {', '.join(p)}" for p in by_name.values() if len(p) > 1]
    include_dirs = sorted({str(h.parent) for h in headers()})
    with tempfile.TemporaryDirectory() as tmp:
        unit = Path(tmp) / "all_headers.c"
        unit.write_text("".join(f'#include "{h}"\n' for h in headers()) + "int main(void) { return 0; }\n")
        cc = subprocess.run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-fsyntax-only", *(f"-I{d}" for d in include_dirs),
                             f"-isystem{REPO / 'third_party' / 'lua' / 'src'}", str(unit)], capture_output=True, text=True)
    if cc.returncode:
        problems.append("the duel headers do not compile together:\n" + cc.stderr)
    return problems


PRIVATE_CODE = re.compile(r"^\s*#\s*define\s+(\w*(?:_EV_|EVENT)\w*)\s+\(?(?:0[xX][0-9a-fA-F]+|\d+)[uU]?\b", re.M)


def check_event_codes():
    """Return the event codes defined as plain numbers outside the registry."""
    return [f"{p.relative_to(REPO)}: {name} is a private event code; add it to journal/duel_event_kinds.h"
            for p in sorted(DUEL.rglob("*.[ch]")) if not p.name.startswith("test_")
            for name in PRIVATE_CODE.findall(p.read_text(encoding="utf-8"))]


def run_suite(directory, command):
    done = subprocess.run([sys.executable, "-B", *command], cwd=directory, capture_output=True, text=True)
    return directory, done.returncode, done.stdout + done.stderr


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--allow-no-sanitizers", action="store_true")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 1)
    args = parser.parse_args()
    problems = check_headers() + check_event_codes()
    print(f"headers: {len(headers())} checked together")
    suites = [(p.parent, ["run_tests.py"]) for p in sorted(DUEL.rglob("run_tests.py"))]
    suites += [(d, ["-m", "unittest"]) for d in sorted({p.parent for p in DUEL.rglob("test_*.py")})]
    unsanitized = 0
    with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        for directory, code, output in pool.map(lambda s: run_suite(*s), suites):
            name = directory.relative_to(REPO)
            if code:
                problems.append(f"{name} failed:\n{output[-3000:]}")
            elif "sanitizer runtimes not available" in output:
                unsanitized += 1
                if not args.allow_no_sanitizers:
                    problems.append(f"{name}: built without sanitizers")
    print(f"suites: {len(suites)} run, {unsanitized} without sanitizers")
    for p in problems:
        print(f"PROBLEM {p}")
    print("OK" if not problems else f"{len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
