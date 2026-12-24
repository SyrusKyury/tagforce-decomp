#!/usr/bin/env python3
"""Compares the Lua of the card editor with the programs of the page, and runs the effect examples of the Lua reference with the Lua inside the game (platform/pc/card_script.c), outside of a duel.

usage: script_test.py [--emcc]      --emcc: with the browser port's compiler, in node. Exit 0 as expected, 1 not, 2 no compiler
"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
INCLUDES = ["-iquote", ROOT / "include", "-I", ROOT / "platform/pc", "-I", ROOT / "third_party/lua/src", "-I", ROOT / "duel/lua/vm-native"]
KIND = {"monster": "0", "spell": "3", "trap": "4"}
REFUSED = ["Effect.replacement"]                      # what the reference has and the game does not


def examples(node):
    if isinstance(node, dict):
        if "lua" in node and "card" in node and "Effect." in node["lua"]:
            yield node["card"].split()[0], node["lua"]
        node = list(node.values())
    if isinstance(node, list):
        for item in node:
            yield from examples(item)


def main():
    emcc = "--emcc" in sys.argv[1:]
    compiler = shutil.which("emcc" if emcc else "gcc")
    if compiler is None:
        print("NOT RUN: no compiler")
        return 2
    every = list(examples(json.loads((ROOT / "duel/lua/api/lua_api.json").read_text(encoding="utf-8"))))
    with tempfile.TemporaryDirectory() as tmp:
        program = Path(tmp) / ("t.js" if emcc else "t")
        flags = ["-pthread", "-sPROXY_TO_PTHREAD", "-sEXIT_RUNTIME=1", "-sNODERAWFS=1", "-sEMULATE_FUNCTION_POINTER_CASTS=1", "-sSTACK_SIZE=4MB",
                 "-sDEFAULT_PTHREAD_STACK_SIZE=1MB", "-sINITIAL_MEMORY=64MB"] if emcc else ["-lm"]
        subprocess.run([compiler, "-std=gnu99", "-w", "-O2", *INCLUDES, ROOT / "platform/pc/card_script.c", HERE / "script_test.c", "-o", program, *flags], check=True)
        args = []
        for i, (kind, lua) in enumerate(every):
            path = Path(tmp) / f"e{i:02}.lua"
            path.write_text(lua, encoding="utf-8")
            args += [KIND[kind], path]
        done = subprocess.run([*(["node"] if emcc else []), program, *args], capture_output=True, text=True, timeout=120)
        cases = Path(tmp) / "cases.bin"
        subprocess.run(["node", HERE / "program_cases.js", cases], check=True, capture_output=True)
        compared = subprocess.run([*(["node"] if emcc else []), program, "--programs", cases], capture_output=True, text=True, timeout=300)
        print(compared.stdout.strip() + compared.stderr[:1500])
        for case in re.findall(r"case (\d+)", compared.stdout)[:2]:
            print(json.loads(Path(f"{cases}.json").read_text(encoding="utf-8"))[int(case)])
    ok = done.returncode == 0 and compared.returncode == 0
    lines = done.stdout.splitlines()
    for i, (kind, lua) in enumerate(every):
        line = next((s for s in lines if f"e{i:02}.lua" in s), "nothing")
        why = next((s for s in done.stderr.splitlines() if f"e{i:02}.lua" in s), "").split(".lua", 1)[-1]
        known = next((k for k in REFUSED if k in why), None)
        good = line.startswith("loaded") or known is not None
        ok = ok and good
        print("ok  " if good else "FAIL", kind, "|", lua.splitlines()[0][:80], "|", line.split(".lua ", 1)[-1] if line.startswith("loaded") else "refused" + why)
    print(f"{len(every)} examples" if ok else f"FAILED (exit {done.returncode})\n{done.stderr[-2000:]}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
