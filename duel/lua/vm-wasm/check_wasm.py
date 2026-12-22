#!/usr/bin/env python3
"""Builds scripts_main.c natively (gcc) and for wasm32 (emscripten), runs both and compares the output byte for byte.

usage: check_wasm.py [--native-only]
Exit 0 when the outputs are equal (or, with --native-only, when the native run works). Without emsdk or node the wasm half
is reported as NOT RUN and the exit code is 2, so a missing tool is never mistaken for a pass.
Stdlib only, Python 3.11+. The output goes to a temporary directory; nothing is written to the repository.
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
LUA = HERE.parents[2] / "third_party" / "lua" / "src"
SOURCES = [str(HERE / "scripts_main.c"), str(HERE.parent / "vm-native" / "duel_lua.c")]
LUA_FILES = sorted(str(p) for p in LUA.glob("*.c"))
EMSDK = Path(os.environ.get("EMSDK", Path.home() / "opt/emsdk"))


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def native(tmp):
    exe = str(Path(tmp) / "native")
    cc = run(["gcc", "-std=c99", "-O1", f"-I{LUA}", f"-I{HERE.parent / 'vm-native'}", *SOURCES, *LUA_FILES, "-o", exe, "-lm"])
    if cc.returncode:
        print(cc.stderr)
        return None
    out = run([exe])
    return out.stdout if out.returncode == 0 else None


def wasm(tmp, extra):
    emcc = EMSDK / "upstream/emscripten/emcc"
    node = shutil.which("node")
    if not emcc.exists() or node is None:
        return "missing", None
    env = os.environ.copy()
    env["PATH"] = f"{emcc.parent}:{env['PATH']}"
    env["EM_CONFIG"] = str(EMSDK / ".emscripten")
    js = str(Path(tmp) / "scripts.js")
    cc = run(["emcc", "-std=c99", "-O1", f"-I{LUA}", f"-I{HERE.parent / 'vm-native'}", *SOURCES, *LUA_FILES, *extra, "-o", js,
              "-sALLOW_MEMORY_GROWTH=1", "-sENVIRONMENT=node"], env=env)
    if cc.returncode:
        return "build", cc.stderr[-2000:]
    out = run([node, js])
    return ("ok", out.stdout) if out.returncode == 0 else ("run", out.stdout + out.stderr)


def main(argv):
    with tempfile.TemporaryDirectory() as tmp:
        nat = native(tmp)
        if nat is None:
            print("native run FAILED")
            return 1
        print(f"native: {len(nat.splitlines())} lines")
        golden = (HERE / "expected_output.txt").read_text(encoding="utf-8")
        if nat != golden:
            print("native output DIFFERS from expected_output.txt (the golden file)")
            return 1
        print("native output equals expected_output.txt")
        if "--native-only" in argv:
            return 0
        rc = 0
        for label, extra in (("emscripten setjmp/longjmp (default)", []), ("wasm exceptions", ["-fwasm-exceptions", "-sSUPPORT_LONGJMP=wasm"])):
            state, out = wasm(tmp, extra)
            if state == "missing":
                print(f"wasm [{label}]: NOT RUN (emsdk or node not found)")
                return 2
            if state != "ok":
                print(f"wasm [{label}]: {state.upper()} FAILED\n{out}")
                rc = 1
                continue
            same = out == nat
            print(f"wasm [{label}]: {'IDENTICAL to native' if same else 'DIFFERS from native'}")
            if not same:
                a, b = nat.splitlines(), out.splitlines()
                for x, y in zip(a, b):
                    if x != y:
                        print(f"  native: {x}\n  wasm:   {y}")
                rc = 1
        return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
