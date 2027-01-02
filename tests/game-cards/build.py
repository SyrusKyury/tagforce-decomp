#!/usr/bin/env python3
"""Compiles the game sources that know the player's cards for wasm32, the target of the browser port, without emscripten or a disc.

usage: build.py OUTPUT.wasm      needs clang with the wasm32 target and wasm-ld ($EMSDK is searched too). Exit 2 when they are missing.
Functions the sources import and the test does not provide become imports that throw, so an unexpected call is an error, not a guess."""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
GAME = ["src/BOOT/card_db.c", "src/BOOT/card_groups.c", "src/BOOT/inv.c", "src/BOOT/cip.c", "src/BOOT/gim.c", "src/libdeck/dk_parts.c", "src/libdeck_swap/ds_parts.c",
        "src/libdeck_tutorial/dt_parts.c", "src/librecipe_viewer/rv_util.c", "src/liblimitlist/ll_util.c", "src/libduel_eng/card_desc.c", "src/libduel_eng/deck_setup.c", "tests/game-cards/desc.c"]


def tool(name):
    for folder in filter(None, [os.environ.get("EMSDK")]):
        found = Path(folder) / "upstream" / "bin" / name
        if found.exists():
            return str(found)
    return shutil.which(name) or next((p for v in range(22, 13, -1) if (p := shutil.which(f"{name}-{v}"))), None)


def build(out):
    clang, linker = tool("clang"), tool("wasm-ld")
    if clang is None or linker is None:
        return None
    with tempfile.TemporaryDirectory() as tmp:
        objects = []
        base = [clang, "--target=wasm32", "-O1", "-ffreestanding", "-fno-builtin", "-c"]
        jobs = [(ROOT / s, ["-std=gnu89", "-w", "-Wno-int-conversion", "-Wno-incompatible-function-pointer-types", "-DNON_MATCHING", f"-I{ROOT / 'include'}"]) for s in GAME]
        # one function of a file that needs the whole screen
        text = (ROOT / "src/libselect_card/sc_main.c").read_text(encoding="utf-8")
        start = text.index("unsigned short sc_sort_key(unsigned short id, unsigned short *tab)\n{")
        (Path(tmp) / "sc_key.c").write_text('#include "host_cards.h"\n' + text[start:text.index("\n}\n", start) + 3], encoding="utf-8")
        jobs.append((Path(tmp) / "sc_key.c", jobs[0][1]))
        jobs.append((ROOT / "platform/pc/cards.c", ["-std=gnu99", "-Wall", "-Wextra", "-Werror", "-Wno-builtin-requires-header", "-iquote", str(ROOT / "include"), f"-I{HERE / 'shim'}"]))
        jobs.append((ROOT / "platform/pc/frames.c", jobs[-1][1]))
        jobs.append((HERE / "libc.c", ["-std=gnu99"]))
        for i, (source, flags) in enumerate(jobs):
            obj = f"{tmp}/{i}.o"
            subprocess.run([*base, *flags, str(source), "-o", obj], check=True)
            objects.append(obj)
        subprocess.run([linker, "--no-entry", "--export-all", "--import-undefined", "--initial-memory=67108864", "-z", "stack-size=65536", *objects, "-o", str(out)], check=True)
    return out


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    if build(sys.argv[1]) is None:
        print("NOT BUILT: clang or wasm-ld not found")
        sys.exit(2)
