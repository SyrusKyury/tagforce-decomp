#!/usr/bin/env python3
"""The pointer images of the native hosts (platform/pc/cursor.c, test C06): the bundled sets, a PNG of the player, and bad files.

usage: native_test.py
Exit code: 0 passed, 1 failed, 2 not run (no gcc or no libpng)."""
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SOURCE = ROOT / "platform/pc/cursor.c"
SETS = ROOT / "platform/web/ui/cursors"
MUTANTS = {
    "the point does not scale": ("return p < 0 ? 0 :", "p = at;\n    return p < 0 ? 0 :"),
    "the point ignores the square": ("side - p.h, size);", "0, size);"),
    "the picture fills the square": ("top = (float)(p->h - side) / 2.0f", "top = 0.0f"),
    "one sample for a pixel": ("enum { N = 8 };", "enum { N = 1 };"),
    "dark edges": ("to[i] = sum[3] > 0.0f ? (unsigned char)(sum[i] / sum[3] + 0.5f) : 0;", "to[i] = (unsigned char)(sum[i] / (N * N * 255.0f));"),
    "no mark for the states": ("mark(out->image[i], size, i);", ";"),
    "a mark for the normal state": ("    if (state == 0)\n        return;\n", ""),
    "any size of the file": ("if (st.st_size > MAX_BYTES)", "if (0)"),
    "any size of the picture": ("big_endian(bytes + 16) - 1 >= MAX_SIDE || big_endian(bytes + 20) - 1 >= MAX_SIDE", "0"),
    "damaged pictures": ("png_image_finish_read(&image, 0, out->pixels, 0, 0) && !(image.warning_or_error & PNG_IMAGE_ERROR)", "(png_image_finish_read(&image, 0, out->pixels, 0, 0), 1)"),
    "a broken point is taken": ("if (*hot || x < 0 || y < 0) {", "if (0) {"),
    "only from the folder of the project": ("    while (n > 0) {\n        while", "    while (0) {\n        while"),
}


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def png(width, height, pixel):
    """A PNG with the colors of pixel(x, y) = (r, g, b, a)."""
    rows = b"".join(b"\0" + b"".join(bytes(pixel(x, y)) for x in range(width)) for y in range(height))
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")


class Failed(Exception):
    pass


def check(ok, what):
    if not ok:
        raise Failed(what)


def compile_into(folder, source):
    (folder / "platform/pc").mkdir(parents=True, exist_ok=True)
    (folder / "tests/pointer/cursor-native").mkdir(parents=True, exist_ok=True)
    (folder / "platform/pc/cursor.c").write_text(source, encoding="utf-8")
    shutil.copy(ROOT / "platform/pc/cursor.h", folder / "platform/pc")
    shutil.copy(HERE / "cursor_test.c", folder / "tests/pointer/cursor-native")
    program = folder / "build/host/cursor_test"
    program.parent.mkdir(parents=True, exist_ok=True)
    r = subprocess.run(["gcc", "-std=gnu99", "-Wall", "-Wextra", "-O1", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                        str(folder / "tests/pointer/cursor-native/cursor_test.c"), str(folder / "platform/pc/cursor.c"), "-lpng", "-o", str(program)],
                       capture_output=True, text=True)
    return program, r.stderr if r.returncode else ""


def look(program, *arguments, cwd=ROOT, **environment):
    """(loaded, size, (hot x, hot y), images as lists of rows of (r, g, b, a), the text on stderr)"""
    clean = {k: v for k, v in os.environ.items() if not k.startswith("TAGFORCE_")}
    r = subprocess.run([str(program), *map(str, arguments)], capture_output=True, text=True, timeout=60, cwd=cwd, env={**clean, **environment})
    check(r.returncode == 0, f"{arguments} {environment}: exit {r.returncode}\n{r.stderr}")
    lines = r.stdout.splitlines()
    ok, size, x, y = map(int, lines[0].split())
    images = []
    for line in lines[1:] if ok else []:
        data = bytes.fromhex(line)
        images.append([[tuple(data[4 * (i + k * size):4 * (i + k * size) + 4]) for i in range(size)] for k in range(size)])
    check(ok or (size, len(lines)) == (0, 1), f"{arguments}: not empty after a refusal")
    return ok, size, (x, y), images, r.stderr


def refused(program, reason, *arguments, **environment):
    ok, _, _, _, text = look(program, *arguments, **environment)
    check(not ok and text.count("POINTER_IMAGE") == 1 and reason in text, f"{arguments} {environment}: want a refusal with {reason!r}, got {text!r}")


def everything(program, folder):
    # the bundled sets are those of the page
    for one in json.loads((SETS / "sets.json").read_text(encoding="utf-8")):
        for size in (24, 32, 48, 64):
            ok, got, hot, images, text = look(program, one["id"], size)
            check(ok and got == size and not text, f"{one['id']} at {size}: {text}")
            check(hot == tuple(v * size // 64 for v in one["hot"]), f"{one['id']} at {size}: points at {hot}")
            check(len({str(i) for i in images}) == 5, f"{one['id']}: two states look the same")
            check(any(p[3] == 255 for row in images[0] for p in row) and images[0][size - 1][0][3] < 255, f"{one['id']}: empty or a full square")
    ok, size, hot, first, _ = look(program)
    check(ok and size == 32 and hot == (2, 2) and first == look(program, "classic", 32)[3], "the default is the classic set at 32")
    check(look(program, TAGFORCE_CURSOR="night", TAGFORCE_CURSOR_SIZE="48")[1:4] == look(program, "night", 48)[1:4], "chosen by the environment")
    # found from the folder of the program too: build/host/ is two below the project
    os.symlink(ROOT / "platform/web", folder / "platform/web")
    check(look(program, "glove", 32, cwd=folder / "tests")[0], "found above the program")
    (folder / "platform/web").unlink()
    refused(program, "cannot be read", "glove", 32, cwd=folder / "tests")

    # a picture of the player: 40 x 20, the left half red, the right half blue, transparent below
    own = folder / "own.png"
    own.write_bytes(png(40, 20, lambda x, y: (255, 0, 0, 255) if x < 20 else (0, 0, 255, 255)))
    ok, size, hot, images, text = look(program, own, 40)
    check(ok and size == 40 and not text and hot == (0, 10), f"own picture: {text} {hot}")
    normal = images[0]
    check(normal[9][5][3] == 0 and normal[30][5][3] == 0 and normal[20][5] == (255, 0, 0, 255) and normal[20][30] == (0, 0, 255, 255), "in the middle of the square")
    check(images[2][34][31] == (0x16, 0xA3, 0x4A, 255) and images[3][34][31] == (0xD6, 0x30, 0x31, 255) and normal[34][31][3] == 0, "the marks of the states")
    check(len({str(i) for i in images}) == 5, "own picture: two states look the same")
    ok, size, hot, images, _ = look(program, TAGFORCE_CURSOR=str(own), TAGFORCE_CURSOR_SIZE="20", TAGFORCE_CURSOR_HOT="39,19")
    check(ok and size == 20 and hot == (19, 14), f"the point moves with the picture: {hot}")
    check(look(program, TAGFORCE_CURSOR=str(own), TAGFORCE_CURSOR_HOT="900,900")[2] == (31, 23), "a point outside is the nearest pixel")
    # half a pixel of white beside nothing stays white
    own.write_bytes(png(64, 64, lambda x, y: (255, 255, 255, 255) if x < 33 else (0, 0, 0, 0)))
    edge = look(program, own, 32)[3][0][10][16]
    check(edge[:3] == (255, 255, 255) and 100 < edge[3] < 156, f"the edge is {edge}")

    # bad files
    good = png(8, 8, lambda x, y: (1, 2, 3, 255))
    for name, data, reason in (
        ("missing.png", None, "cannot be read"),
        ("empty.png", b"", "cannot be read"),
        ("text.png", b"<svg xmlns='http://www.w3.org/2000/svg' width='8' height='8'></svg>", "is not a PNG"),
        ("short.png", good[:20], "is not a PNG"),
        ("cut.png", png(64, 64, lambda x, y: (x * 7 % 256, y * 13 % 256, x * y % 256, 255))[:-300], "is damaged"),
        ("damaged.png", good[:45] + bytes(b ^ 0x55 for b in good[45:-12]) + good[-12:], "is damaged"),
        ("wide.png", png(513, 4, lambda x, y: (1, 2, 3, 255)), "512 x 512"),
        ("huge.png", b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 60000, 60000, 8, 6, 0, 0, 0)) + chunk(b"IEND", b""), "512 x 512"),
        ("none.png", b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 0, 8, 8, 6, 0, 0, 0)) + chunk(b"IEND", b""), "512 x 512"),
        ("heavy.png", good + bytes(1 << 20), "larger than 1 MB"),
    ):
        path = folder / name
        if data is not None:
            path.write_bytes(data)
        refused(program, reason, path, 32)
    refused(program, "cannot be read", folder, 32)
    refused(program, "cannot be read", "no-such-set", 32)
    refused(program, "between 16 and 128", "classic", 15)
    refused(program, "between 16 and 128", TAGFORCE_CURSOR_SIZE="4000000000")
    for wrong in ("5", "5,", "5,x", "-3,2", "1,2,3"):
        refused(program, "two numbers", TAGFORCE_CURSOR_HOT=wrong)


def main():
    if not shutil.which("gcc") or subprocess.run(["gcc", "-E", "-include", "png.h", "-x", "c", "/dev/null"], capture_output=True).returncode:
        print("needs gcc and libpng with its header")
        return 2
    source = SOURCE.read_text(encoding="utf-8")
    versions = {"": source}
    for name, (right, wrong) in MUTANTS.items():
        if source.count(right) != 1:
            sys.exit(f"update the wrong version {name!r}: its text is not in cursor.c once")
        versions[name] = source.replace(right, wrong)
    for name, text in versions.items():
        with tempfile.TemporaryDirectory() as temporary:
            program, error = compile_into(Path(temporary), text)
            if error and not name:
                sys.exit(error)
            try:
                everything(program, Path(temporary)) if not error else sys.exit(f"{name}: {error}")
            except (Failed, subprocess.TimeoutExpired) as e:
                if not name:
                    print(f"FAIL {e}")
                    return 1
            else:
                if name:
                    print(f"the test accepts a wrong version: {name}")
                    return 1
    print(f"passed, {len(MUTANTS)} wrong versions rejected")
    return 0


if __name__ == "__main__":
    sys.exit(main())
