#!/usr/bin/env python3
"""The renderer of the port with a graphics card that only writes down what it is told: see test_frames.c. Then wrong versions of ge.c, which must fail.
Exit code 2: not run, gcc for 64-bit Linux is missing."""
import platform
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
GE = ROOT / "platform/pc/ge.c"
RUNS = [["speed"], ["speed", "1"], ["picture"], ["all"], ["refuse", "4", "2"], ["refuse", "4", "1"], ["refuse", "3", "2"], ["largest"], ["sharp"]]
WRONG = [
    ("frames are left out at normal speed", "return speed > 1 && frame_time", "return frame_time"),
    ("every frame is drawn", "unseen = !draw_all && left_out < 16 &&", "unseen = 0 &&"),
    ("one frame of two is left out, whatever the time", "now + frame_time - last_shown < SHOW_EVERY", "now % 2"),
    ("the picture that comes too late counts as not due", "now + frame_time - last_shown < SHOW_EVERY", "now - last_shown < SHOW_EVERY"),
    ("a drawn frame counts for the time of the others", "if (unseen || took < quick)", "if (1)"),
    ("one slow frame ends it for good", "quick = quick * 7 / 8;", ";"),
    ("a frame that was not drawn is shown", "if (!f->old && (sp <= 1", "if ((sp <= 1"),
    ("pictures for later are left out", "if (unseen && fb->screen) {", "if (unseen) {"),
    ("the switch for comparing does nothing", 'draw_all = getenv("TAGFORCE_DRAW_ALL") != 0;', ""),
    ("the addresses stay behind", "        fb->old = 1;\n        goto advance;", "        fb->old = 1;\n        return;"),
    ("only one step down", "if (!scale_down()) {", "if (ge_rs < 4 || !scale_down()) {"),
    ("the pictures are lost", "f->w * ge_rs, f->h * ge_rs, GL_COLOR_BUFFER_BIT, GL_LINEAR);\n            glDelete", "0, 0, 0, GL_LINEAR);\n            glDelete"),
    ("the old buffers stay", "            glDeleteTextures(1, &big.tex);\n", ""),
    ("a refusal is not seen", "ok = glGetError() == GL_NO_ERROR &&", "ok ="),
    ("the large picture of the author is not taken", "        return (GLuint)i;\n    if (fmt > 10)", "        ;\n    if (fmt > 10)"),
    ("only a part of the large picture is made", "dots, int line, int w, int h, int all_w, int all_h)\n{\n    GLuint t = id;", "dots, int line, int w, int h, int all_w, int all_h)\n{\n    GLuint t = id; all_w = w; all_h = h;"),
    ("larger than the card can", "while (ge_rs > 1 && most > 0 && 512 * ge_rs > most)", "while (0)"),
]


def check(source, out):
    """The problems of this version of ge.c, or the compiler's text."""
    done = subprocess.run(["gcc", "-std=gnu11", "-O1", "-w", "-no-pie", "-fno-pie", f"-I{HERE}", "-iquote", str(ROOT / "include"), f"-I{ROOT / 'platform/pc'}", str(source), str(HERE / "test_frames.c"), "-lm", "-o", str(out)], capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(done.stderr[-3000:])
    text, bad = "", False
    for args in RUNS:
        try:
            done = subprocess.run([str(out), *args], capture_output=True, text=True, timeout=60)
        except subprocess.TimeoutExpired:
            return True, text + "no end\n"
        text += done.stdout + (f"{args}: exit {done.returncode}\n" if done.returncode else "")
        bad |= done.returncode != 0
    return bad, text


def main():
    if platform.system() != "Linux" or platform.machine() != "x86_64" or not shutil.which("gcc"):
        print("NOT RUN: needs gcc on 64-bit Linux")
        return 2
    with tempfile.TemporaryDirectory() as tmp:
        bad, text = check(GE, Path(tmp) / "test")
        print(text[:4000], end="")
        source = GE.read_text(encoding="utf-8")
        for name, old, new in WRONG:
            if source.count(old) != 1:
                raise SystemExit(f"{name}: not once in ge.c: {old!r}")
            (Path(tmp) / "ge.c").write_text(source.replace(old, new), encoding="utf-8")
            if not check(Path(tmp) / "ge.c", Path(tmp) / "wrong")[0]:
                print(f"FAIL the tests accept a wrong version: {name}")
                bad = True
    print("failed" if bad else f"passed, {len(WRONG)} wrong versions rejected")
    return int(bad)


if __name__ == "__main__":
    sys.exit(main())
