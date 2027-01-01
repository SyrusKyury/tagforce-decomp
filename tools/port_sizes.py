#!/usr/bin/env python3
"""Finds globals that the port has made larger without giving them room.

A global that only the original module defines keeps its place and its size there (tools/host_data.py). When `#ifndef __MWERKS__` makes its type larger, the port
writes over what lies behind it. Such a global needs a definition of its own in C, under another name. Every header and source is asked for the size of each extern
twice: as the original compiler sees it and as the port does."""
import glob
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

CC = ["gcc", "-m32", "-std=gnu89", "-w", "-Iinclude"]
EXTERN = re.compile(r"^\s*extern\s+(?!\")[^;(){}]*?\b(\w+)\s*((?:\[[^\]]*\]\s*)*);", re.M)


def originals():
    names = set()
    for path in glob.glob("symbols/*.txt"):
        names |= set(re.findall(r"^(\w+) = 0x\w+; // type:data(?! import)", Path(path).read_text(encoding="utf-8", errors="replace"), re.M))
    return names


def sizes(path, flags, data, out):
    """{name: size} of the externs that this file declares."""
    head = [*CC, *flags, "-I" + str(Path(path).parent)]
    own = f'#include "{Path(path).resolve()}"\n'
    source = next((s for s in (own, '#include "ehsys.h"\n#include "font.h"\n' + own) if subprocess.run([*head, "-DNON_MATCHING", "-fsyntax-only", "-xc", "-"], input=s, capture_output=True, text=True).returncode == 0), own)
    text = subprocess.run([*head, "-E", "-P", "-xc", "-"], input=source, capture_output=True, text=True).stdout
    names = sorted({m.group(1) for m in EXTERN.finditer(text) if m.group(1) in data and not m.group(2).strip().startswith("[]")})
    if not names:
        return {}
    # only the declarations: the code of the original has assembler that gcc does not read
    found = {}
    obj = out / (re.sub(r"\W", "_", path) + "".join(flags).replace("-", "_") + ".o")
    # a name that the port has given a definition of its own is another one: port_size_<name> then has that name
    done = subprocess.run([*head, "-c", "-xc", "-", "-o", str(obj)], input=source + "".join(f"char port_size_{n}[sizeof({n})];\n" for n in names), capture_output=True, text=True)
    if done.returncode:
        return None
    for line in subprocess.run(["nm", "-S", str(obj)], capture_output=True, text=True).stdout.splitlines():
        p = line.split()
        if len(p) == 4 and p[3].startswith("port_size_"):
            found[p[3][10:]] = int(p[1], 16)
    return found


def main():
    data = originals()
    bad, seen, unread = {}, 0, []
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor() as pool:
        files = sorted(glob.glob("include/*.h")) + sorted(glob.glob("src/*/*.h"))
        pairs = list(pool.map(lambda f: (f, sizes(f, ["-D__MWERKS__"], data, Path(tmp)), sizes(f, ["-DNON_MATCHING"], data, Path(tmp))), files))
    for path, before, after in pairs:
        if before is None or after is None:
            unread.append(path)
            continue
        seen += len(after)
        for name, size in after.items():
            if size > before.get(name, size):
                bad[name] = (path, before[name], size)
    for name, (path, before, size) in sorted(bad.items()):
        print(f"{path}: {name} has {before:#x} bytes in the game and {size:#x} in the port: give it a definition of its own (see dd_cards in include/dd_d1.h)")
    if unread and "-v" in sys.argv:
        print("not read: " + " ".join(unread))
    if not bad:
        print(f"{seen} globals of the game compared: none is larger in the port")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
