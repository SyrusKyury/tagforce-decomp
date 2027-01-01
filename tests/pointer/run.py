#!/usr/bin/env python3
"""Runs the tests of the mouse (docs/features/F335/FEATURE.md, section 8).

usage: run.py [--all | SUITE ...] [--require]

A suite is a folder here with a suite.json:
  sources    C files of the repository under test
  tests      C files of the folder: void suite(void), with the checks of shim/check.h
  flags      extra compiler flags (optional)
  game       true when the sources are the game's: they are built as the port builds them, without warnings, and every game function
             that is called but not written by the test stops the test with its name. Variables that nobody defines are zero
  quiet      names or patterns (dl_*) of game functions that may be called and only return their first argument, as drawing does (optional)
  threads    C files with their own main(), built for this computer with threads and the sanitizers (optional)
  mutants    wrong versions of the code that the tests must reject: {"name", "file", "replace", "with"}. The file is one of the sources,
             or a header of include/ with code in it
  commands   other commands, run from the repository root (optional); exit code 2 means not run

The tests are 32-bit x86 programs, the reference target of the port, compiled as GNU89 and as GNU99, without a C library.
A function that neither the sources nor the tests define does not link, or stops the test when it is called ("game"): the test says which
game functions it expects.

Exit code: 0 passed, 1 failed, 2 something could not run here (1 with --require). Not run is never reported as passed."""
import argparse
import fnmatch
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SHIM = HERE / "shim"
STANDARDS = ("gnu89", "gnu99")
FLAGS = ["-m32", "-march=i686", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-ffreestanding", "-fno-builtin", "-fno-pie",
         "-fno-stack-protector", "-fno-asynchronous-unwind-tables"]
GAME = ["-std=gnu89", "-DNON_MATCHING", "-w"]
VARIABLE = 0x10000   # bytes for a variable of the game that nobody defines
TIMEOUT = 60
COMMAND_TIMEOUT = 900   # a browser can take minutes to start on a busy runner
PASSED, FAILED, NOT_RUN = 0, 1, 2


def run(*args, timeout=TIMEOUT, **options):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=timeout, cwd=ROOT, **options)


def missing_tools():
    """Why the 32-bit tests cannot run on this computer, or None."""
    if platform.system() != "Linux" or platform.machine() not in ("x86_64", "i686", "i386"):
        return "needs Linux on x86"
    if not shutil.which("gcc") or not shutil.which("ld"):
        return "needs gcc and ld"
    if "elf_i386" not in run("ld", "-V").stdout:
        return "ld has no i386 support"
    return None


NO_CARDS = {"host_cards_end": 6958, "host_cards_rows": 2600, "host_banlist_count": 0, "host_banlist_name": 0}      # include/host_cards.h and host_banlists.h without a card or a list of the player


def stand_ins(objects, out, quiet):
    """An object with what the game's sources need and nobody defines: functions that stop the test, and variables that are zero."""
    defined, missing = set(), set()
    for line in run("nm", *objects).stdout.splitlines():
        found = re.match(r"(?:[0-9a-f]+)?\s+([A-Za-z]) (\S+)$", line)
        if found:
            (missing if found[1] == "U" else defined).add(found[2])
    functions = set()
    for path in (ROOT / "symbols").glob("*.txt"):
        functions.update(re.findall(r"^(\w+) = 0x\w+;.*type:func", path.read_text(encoding="utf-8", errors="replace"), re.M))
    text = []
    for name in sorted(missing - defined - {"start"}):
        if name in NO_CARDS:
            text.append(f".text\n.globl {name}\n{name}: mov ${NO_CARDS[name]}, %eax\nret")
            continue
        if name in functions or name.startswith(("func_", "sce")):
            if any(fnmatch.fnmatchcase(name, pattern) for pattern in quiet):
                text.append(f".text\n.globl {name}\n{name}: mov 4(%esp), %eax\nret")
                continue
            text.append(f'.text\n.globl {name}\n{name}: push $1f\ncall shim_unexpected\n.data\n1: .asciz "{name}"')
        else:
            text.append(f".comm {name}, {VARIABLE}, 16")
    (out / "stand_ins.s").write_text("\n".join(text) + '\n.section .note.GNU-stack,"",@progbits\n', encoding="utf-8")
    r = run("gcc", "-m32", "-c", out / "stand_ins.s", "-o", out / "stand_ins.o")
    if r.returncode:
        raise SystemExit(r.stderr)
    return out / "stand_ins.o"


def build(suite, folder, out, standard, sources, built=None):
    """Compiles and links one 32-bit test program. Returns the error text, empty when it was built. `built`: a folder with the objects of
    the same program, taken for the files that did not change. A header in `out` comes before the one of include/."""
    objects = []
    files = [*sources, *(folder / name for name in suite["tests"]), SHIM / "shim.c"]
    for i, source in enumerate(files):
        obj = out / f"{i}.o"
        if built and source.parent != out:
            objects.append(built / f"{i}.o")
            continue
        flags = GAME if suite.get("game") and source in sources else [f"-std={standard}"]
        r = run("gcc", *FLAGS, *flags, *suite.get("flags", []), f"-I{SHIM}", "-iquote", out, "-iquote",
                ROOT / "include", "-c", source, "-o", obj)
        if r.returncode:
            return r.stderr
        objects.append(obj)
    if suite.get("game"):
        objects.append(stand_ins(objects, out, suite.get("quiet", [])))
    # the inline functions of the game's headers are in every object, as in the build of the port
    r = run("ld", "-m", "elf_i386", *(["-z", "muldefs"] if suite.get("game") else []), *objects, "-o", out / "test")
    return r.stderr if r.returncode else ""


def execute(program):
    """(exit code, output); a crash or an endless loop is a failure with a reason."""
    try:
        r = run(program)
    except subprocess.TimeoutExpired:
        return 1, f"no end after {TIMEOUT} s\n"
    if r.returncode < 0:
        return 1, r.stdout + f"stopped by signal {-r.returncode}\n"
    return r.returncode, r.stdout + r.stderr


def mutate(mutant, sources, out):
    """The sources with one of them changed. The text to replace must be there exactly once."""
    changed = ROOT / mutant["file"]
    text = changed.read_text(encoding="utf-8")
    if (changed not in sources and changed.parent != ROOT / "include") or text.count(mutant["replace"]) != 1:
        raise SystemExit(f"mutant {mutant['name']!r} does not match {mutant['file']}: update suite.json")
    copy = out / changed.name
    copy.write_text(text.replace(mutant["replace"], mutant["with"]), encoding="utf-8")
    return [copy if s == changed else s for s in sources]


def check_mutant(suite, folder, sources, built, mutant):
    """Why the tests do not reject this wrong version, or None."""
    with tempfile.TemporaryDirectory() as temporary:
        out = Path(temporary)
        changed = mutate(mutant, sources, out)
        error = build(suite, folder, out, "gnu99", changed, None if changed == sources else built)
        if error:
            return f"  the mutant does not compile: {mutant['name']}\n{error}"
        if execute(out / "test")[0] == 0:
            return f"  the tests accept a wrong version: {mutant['name']}"
    return None


def run_native(suite, folder, sources, out):
    """The thread tests, with each sanitizer. Returns the state."""
    if not shutil.which("gcc"):
        print("  NOT RUN thread tests: needs gcc")
        return NOT_RUN
    state = PASSED
    for name in suite.get("threads", []):
        for sanitizer in ("thread", "address,undefined"):
            program = out / "threads"
            r = run("gcc", "-std=gnu99", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-pthread", f"-fsanitize={sanitizer}",
                    "-iquote", ROOT / "include", *sources, folder / name, "-o", program)
            if r.returncode and "cannot find" in r.stderr:
                print(f"  NOT RUN {name} ({sanitizer}): the sanitizer is not installed")
                state = max(state, NOT_RUN)
                continue
            code, output = (1, r.stderr) if r.returncode else execute(program)
            print(f"  {'failed' if code else 'passed'} {name} ({sanitizer})")
            if code:
                print(output)
                return FAILED
    return state


def run_suite(name):
    folder = HERE / name
    suite = json.loads((folder / "suite.json").read_text(encoding="utf-8"))
    sources = [ROOT / s for s in suite.get("sources", [])]
    state = PASSED
    print(name)
    with tempfile.TemporaryDirectory() as temporary:
        out = Path(temporary)
        if suite.get("tests"):
            reason = missing_tools()
            if reason:
                print(f"  NOT RUN: {reason}")
                state = NOT_RUN
            else:
                for standard in STANDARDS:
                    error = build(suite, folder, out, standard, sources)
                    code, output = (1, error) if error else execute(out / "test")
                    print(f"  {standard}: {output.strip()}")
                    if code:
                        return FAILED
                mutants = suite.get("mutants", [])
                with ThreadPoolExecutor(os.cpu_count()) as pool:     # the last standard built is gnu99, whose objects are still there
                    accepted = [e for e in pool.map(lambda m: check_mutant(suite, folder, sources, out, m), mutants) if e]
                if accepted:
                    print("\n".join(accepted))
                    return FAILED
                print(f"  {len(mutants)} wrong versions rejected")
        if suite.get("threads"):
            native = run_native(suite, folder, sources, out)
            if native == FAILED:
                return FAILED
            state = max(state, native)
    for command in suite.get("commands", []):
        try:
            r = run(*command, timeout=COMMAND_TIMEOUT)
        except subprocess.TimeoutExpired:
            print(f"  failed: {' '.join(command)}: no end after {COMMAND_TIMEOUT} s")
            return FAILED
        label = {0: "passed", 2: "NOT RUN"}.get(r.returncode, "failed")
        print(f"  {label}: {' '.join(command)}\n{r.stdout}{r.stderr}".rstrip())
        if r.returncode not in (0, 2):
            return FAILED
        if r.returncode == 2:
            state = NOT_RUN
    return state


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("suites", nargs="*", metavar="SUITE")
    parser.add_argument("--all", action="store_true", help="every suite")
    parser.add_argument("--require", action="store_true", help="a test that cannot run counts as failed (CI)")
    a = parser.parse_args()
    known = sorted(p.parent.name for p in HERE.glob("*/suite.json"))
    if a.all == bool(a.suites):
        parser.error("name the suites or use --all; there are: " + ", ".join(known))
    unknown = [s for s in a.suites if s not in known]
    if unknown:
        parser.error(f"unknown suite {', '.join(unknown)}; there are: {', '.join(known)}")
    states = {name: run_suite(name) for name in (known if a.all else a.suites)}
    count = {s: sum(v == s for v in states.values()) for s in (PASSED, FAILED, NOT_RUN)}
    print(f"suites: {count[PASSED]} passed, {count[FAILED]} failed, {count[NOT_RUN]} not run in full")
    if count[FAILED] or (a.require and count[NOT_RUN]):
        return 1
    return 2 if count[NOT_RUN] else 0


if __name__ == "__main__":
    sys.exit(main())
