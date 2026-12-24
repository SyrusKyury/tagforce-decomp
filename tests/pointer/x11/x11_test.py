#!/usr/bin/env python3
"""Builds the X11 window of the port (platform/pc/window.c) with a made-up X server, for this computer.

usage: x11_test.py [--system-headers]    with the X11 headers of the system instead of shim/X11, which must be the same (compiles only)
Exit code: 0 passed, 1 failed, 2 not run (no gcc)."""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SOURCE = ROOT / "platform/pc/window.c"
MUTANTS = {
    "the mouse is not asked for": ("PointerMotionMask | ", ""),
    "left and right swapped": ("case Button1: host_pointer_post_button(HOST_POINTER_LEFT", "case Button1: host_pointer_post_button(HOST_POINTER_RIGHT"),
    "the wheel counts twice": ("            if (down)\n                host_pointer_post_wheel", "            host_pointer_post_wheel"),
    "a grab is a leave": ("if (ev->xcrossing.mode == NotifyNormal) {", "if (1) {"),
    "a button stays down without the focus": ("buttons = 0, host_pointer_post_leave();", "buttons = 0;"),
    "a click where the mouse was before": ("        pointer_at(ev->xbutton.x, ev->xbutton.y);\n", ""),
    "the image is upside down": ("(y1 - 1 - y - top) * size", "(y + y0 - top) * size"),
    "the image is not mixed": ("(from[k] * from[3] + to[k] * (255 - from[3]) + 127) / 255", "from[k]"),
    "the image starts at the point": ("left = pointer_x - pointer_image.hot_x", "left = pointer_x"),
    "the image leaves the window": ("x0 = left > 0 ? left : 0", "x0 = left"),
    "one image for every state": ("hint < HOST_CURSOR_STATES ? hint : 0", "0"),
    "the pointer stays with the pad": ("!pointer_in || hint < 0 ||", "!pointer_in ||"),
    "the pointer stays outside of the window": ("            pointer_in = 0;\n", ""),
    "two pointers": ("(pointer_image.size || host_pointer_shown() < 0)", "(host_pointer_shown() < 0)"),
    "no pointer without an image": ("(pointer_image.size || host_pointer_shown() < 0)", "1"),
    "no arrow without the mouse": ("            tried = -1;                /*", "            ;                /*"),
}


def build(folder, out):
    """Compiles window_test.c next to a copy of window.c. Returns the error text."""
    r = subprocess.run(["gcc", "-std=gnu99", "-w", "-O1", "-g", "-pthread", "-I", str(HERE / "shim"),
                        str(folder / "tests/pointer/x11/window_test.c"), "-o", str(out)], capture_output=True, text=True)
    return r.stderr if r.returncode else ""


def lay_out(folder, source):
    for name in ("platform/pc", "tests/pointer/x11", "include"):
        (folder / name).mkdir(parents=True, exist_ok=True)
    (folder / "platform/pc/window.c").write_text(source, encoding="utf-8")
    shutil.copy(HERE / "window_test.c", folder / "tests/pointer/x11")
    shutil.copy(ROOT / "platform/pc/cursor.h", folder / "platform/pc")
    shutil.copy(ROOT / "include/host_pointer.h", folder / "include")


def play(program):
    """The events, then the pointer image in each situation. The first failure, or the last success."""
    for mode in ([], ["image"], ["arrow"], ["off"]):
        r = subprocess.run([str(program), *mode], capture_output=True, text=True, timeout=30)
        if r.returncode:
            break
    return r


def main():
    if not shutil.which("gcc"):
        print("needs gcc")
        return 2
    if "--system-headers" in sys.argv:
        with tempfile.TemporaryDirectory() as temporary:
            shutil.copytree(HERE / "shim/GL", Path(temporary) / "GL")
            r = subprocess.run(["gcc", "-std=gnu99", "-w", "-fsyntax-only", "-I", temporary, str(SOURCE)], capture_output=True, text=True)
        print(r.stderr or "window.c compiles with the system's X11 headers")
        return r.returncode
    source = SOURCE.read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory() as temporary:
        folder, program = Path(temporary), Path(temporary) / "window_test"
        lay_out(folder, source)
        error = build(folder, program)
        r = None if error else play(program)
        if error or r.returncode:
            print(error or r.stderr)
            return 1
        for name, (right, wrong) in MUTANTS.items():
            if source.count(right) != 1:
                sys.exit(f"update the wrong version {name!r}: its text is not in window.c once")
            lay_out(folder, source.replace(right, wrong))
            error = build(folder, program)
            if error:
                sys.exit(f"the wrong version {name!r} does not compile:\n{error}")
            if play(program).returncode == 0:
                print(f"the test accepts a wrong version: {name}")
                return 1
    print(f"passed, {len(MUTANTS)} wrong versions rejected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
