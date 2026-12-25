#!/usr/bin/env python3
"""Builds the scheduler of the port (platform/pc/kernel.c) with the pointer for this computer and reads the pad through it.

Exit code: 0 passed, 1 failed, 2 not run (no gcc, or not Linux)."""
import os
import platform
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
KERNEL = ROOT / "platform/pc/kernel.c"
MODES = {"mouse": {}, "off": {"TAGFORCE_MOUSE": "0"}, "script": {"TAGFORCE_POINTER": "2:7,8:1,3:9,9:2"}}
# wrong versions of pad_fill, which at least one mode must reject
MUTANTS = {
    "a frame in the blocking read": ("    pad_fill(pad, count, 1);", "    pad_fill(pad, count, 0);"),
    "accept and cancel swapped": ("host_pointer_begin_frame(b, region_pick_value(1), ms)", "host_pointer_begin_frame(b, region_pick_value(0), ms)"),
    "the keys do not matter": ("host_pointer_begin_frame(b, ", "host_pointer_begin_frame(0, "),
    "opposite arrows reach the game": ("one_way(host_buttons())", "host_buttons()"),
    "the first arrow stays": ("side & ~fresh)", "side & fresh)"),
    "the arrow that waits never comes back": ("            older &= ~side;", "            ;"),
    "no switch": ("        host_pointer_enable(0);\n", "        ;\n"),
}


def build(kernel, program):
    r = subprocess.run(["gcc", "-std=gnu99", "-w", "-O1", "-g", "-pthread", "-iquote", str(ROOT / "include"), "-I", str(ROOT / "platform/pc"),
                        str(kernel), str(ROOT / "platform/pc/pointer.c"), str(HERE / "kernel_test.c"), "-o", str(program)],
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"does not build:\n{r.stderr}")


def failing(program):
    """The modes that fail, with their messages."""
    base = {k: v for k, v in os.environ.items() if not k.startswith("TAGFORCE_")}
    result = {}
    for mode, extra in MODES.items():
        r = subprocess.run([str(program), mode], env={**base, **extra}, capture_output=True, text=True, timeout=30)
        if r.returncode:
            result[mode] = r.stderr or f"exit code {r.returncode}"
    return result


def main():
    if platform.system() != "Linux" or not shutil.which("gcc"):
        print("needs gcc on Linux")
        return 2
    with tempfile.TemporaryDirectory() as temporary:
        program = Path(temporary) / "kernel_test"
        build(KERNEL, program)
        failed = failing(program)
        if failed:
            print("\n".join(failed.values()))
            return 1
        source = KERNEL.read_text(encoding="utf-8")
        for name, (right, wrong) in MUTANTS.items():
            if source.count(right) != 1:
                sys.exit(f"update the wrong version {name!r}: its text is not in kernel.c once")
            # next to nothing: the relative include of kernel.c needs the same depth
            copy = Path(temporary) / "platform/pc/kernel.c"
            copy.parent.mkdir(parents=True, exist_ok=True)
            (Path(temporary) / "include").mkdir(exist_ok=True)
            shutil.copy(ROOT / "include/host_pointer.h", Path(temporary) / "include")
            copy.write_text(source.replace(right, wrong), encoding="utf-8")
            build(copy, program)
            if not failing(program):
                print(f"the test accepts a wrong version: {name}")
                return 1
    print(f"{len(MODES)} modes, {len(MUTANTS)} wrong versions rejected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
