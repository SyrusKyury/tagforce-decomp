#!/usr/bin/env python3
"""Links the game's whole duel engine (src/libduel_eng) into a 32-bit Linux program with a test in place of the game.

usage: build.py OUTPUT      needs gcc and ld for i386 (no 32-bit libraries). Exit 2 when they are missing.
No disc: the engine's data that comes from the original module (tables of effects, texts, lists of the computer player) is a block of
zeros at the original addresses, taken from symbols/. So the cards of the game have no effects here and the computer player never
answers; the state, the rules, the chain and the operations are the game's own code. Functions of the other modules that the test does
not provide stop the program with their name. i386 is the reference target of the port and, unlike wasm, lets the original code call a
function with other arguments than the ones it takes."""
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
FLAGS = ["-m32", "-mno-sse", "-O1", "-g", "-w", "-fno-aggressive-loop-optimizations", "-ffreestanding", "-fno-builtin", "-fno-common", "-fno-pie", "-fno-stack-protector", "-fno-asynchronous-unwind-tables"]
DATA = 0x08800000                     # the block of zeros covers 0x08800000..0x09800000


def symbols():
    found = {}
    for name in ("BOOT", "libduel_eng"):
        for m in re.finditer(r"^(\w+) = (0x[0-9A-Fa-f]+); // (.*)$", (ROOT / "symbols" / f"{name}.txt").read_text(encoding="utf-8"), re.M):
            found[m[1]] = (int(m[2], 16), "type:func" in m[3])
    return found


def run(*args, **kw):
    return subprocess.run([str(a) for a in args], check=True, capture_output=True, text=True, **kw)


def build(out, test="duel_test.c", more=()):
    if not all(map(shutil.which, ("gcc", "ld", "nm"))) or "elf_i386" not in run("ld", "-V").stdout:
        return None
    game = [*sorted((ROOT / "src/libduel_eng").glob("*.c")), *(ROOT / "src/BOOT" / n for n in ("card_db.c", "card_groups.c", "inv.c"))]
    jobs = [(s, ["-std=gnu89", "-DNON_MATCHING", f"-I{ROOT / 'include'}"]) for s in game]
    jobs += [(ROOT / s, ["-std=gnu99", f"-I{ROOT / 'tests/game-cards/shim'}", "-iquote", ROOT / "include"] if s.startswith("platform") else ["-std=gnu89", "-DNON_MATCHING", f"-I{ROOT / 'include'}"]) for s in more]
    jobs.append((HERE / "engine_end.c", ["-std=gnu99"]))        # after the engine's files: where their data ends, for the copies of host_think.h
    shim = f"-I{ROOT / 'tests/game-cards/shim'}"
    jobs.append((ROOT / "platform/pc/cards.c", ["-std=gnu99", shim, "-iquote", ROOT / "include"]))
    jobs.append((HERE / test, ["-std=gnu99", "-Wall", "-Werror=implicit-function-declaration", shim, f"-I{ROOT / 'platform/lab'}", "-iquote", ROOT / "include"]))
    if test != "duel_test.c":
        jobs.append((ROOT / "platform/lab/lab.c", jobs[-1][1]))
    if test == "log_test.c":
        jobs.append((ROOT / "platform/pc/duel_log.c", jobs[-1][1]))
    # Lua and the scripts written by hand: the system's headers, platform/lab/libc32/ for what a 32-bit C library would give
    lua = ["-std=gnu99", "-fbuiltin", "-U_FORTIFY_SOURCE", f"-I{ROOT / 'platform/lab/libc32'}", "-isystem", f"/usr/include/{run('gcc', '-print-multiarch').stdout.strip()}"]
    jobs.append((ROOT / "platform/pc/card_script.c", [*lua, "-iquote", ROOT / "include", f"-I{ROOT / 'third_party/lua/src'}", f"-I{ROOT / 'duel/lua/vm-native'}"]))
    jobs.append((ROOT / "platform/lab/libc32/libc.c", ["-std=gnu99"]))
    with tempfile.TemporaryDirectory() as tmp:
        with ThreadPoolExecutor() as pool:
            objects = [f"{tmp}/{i}.o" for i in range(len(jobs))]
            list(pool.map(lambda j: run("gcc", *(f for f in FLAGS if f != "-w" or "-Wall" not in j[0][1]), *j[0][1], "-c", j[0][0], "-o", j[1]), zip(jobs, objects)))
        run("ld", "-m", "elf_i386", "-r", *objects, "-o", f"{tmp}/all.o")
        known, defs, stubs = symbols(), [], []
        for name in re.findall(r"^\s+U (\w+)$", run("nm", f"{tmp}/all.o").stdout, re.M):
            address, function = known.get(name, (0, True))
            if function:
                stubs.append(name)
            else:
                assert DATA <= address < DATA + 0x1000000, name
                defs += ["--defsym", f"{name}={address:#x}"]
        Path(f"{tmp}/stubs.c").write_text("void unexpected(const char *);\n" + "".join(f'int {n}(void) {{ unexpected("{n}"); return 0; }}\n' for n in stubs)
                                          + '__asm__(".section .zeros,\\"aw\\",@nobits\\n.skip 0x1000000\\n.text");\n')
        run("gcc", *FLAGS, "-c", f"{tmp}/stubs.c", "-o", f"{tmp}/stubs.o")
        run("ld", "-m", "elf_i386", "-Ttext-segment=0x10000000", f"--section-start=.zeros={DATA:#x}", *defs, f"{tmp}/all.o", f"{tmp}/stubs.o", "-o", out)
    return out


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    if build(sys.argv[1]) is None:
        print("NOT BUILT: gcc or ld without i386")
        sys.exit(2)
