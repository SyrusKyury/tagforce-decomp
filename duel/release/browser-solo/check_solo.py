#!/usr/bin/env python3
"""Builds the synthetic solo duel (solo_web.c) natively, for wasm32 (run under node) and for a browser page, and compares the transcripts. The catalog duels run the real Lua scripts of the cards.

usage: check_browser.py [--keep DIR]
  native   gcc build of solo_web.c + wasm/solo_main.c with every module it uses; output compared with expected_output.txt
  node     the same sources through emcc; output compared byte for byte with the native run
  browser  the same sources as one SINGLE_FILE module with index.html; a headless Firefox renders the page to a PNG when firefox
           is installed. The PNG cannot be compared by this script: it is kept (with --keep DIR) for a person to look at, and the
           script reports "screenshot taken", never "browser PASS".
Exit 0 when native and node agree with expected_output.txt. A missing emsdk or node is reported as NOT RUN with exit code 2, so
a missing tool is never mistaken for a pass. Nothing is written to the repository; build files go to a temporary directory.
Stdlib only, Python 3.11+.
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
LUA = REPO / "third_party" / "lua" / "src"
EMSDK = Path(os.environ.get("EMSDK", Path.home() / "opt/emsdk"))
SEED = "20260101"


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def sources():
    inc = [f"-I{HERE}", f"-isystem{LUA}"]
    src = [str(HERE / "solo_web.c"), str(HERE / "wasm" / "solo_main.c")]
    for rel in (HERE / "deps.txt").read_text().split():
        d = (HERE / rel).resolve()
        inc.append(f"-I{d}")
        src += sorted(str(p) for p in d.glob("*.c") if not p.name.startswith("test_"))
    return inc, src


def native(tmp):
    inc, src = sources()
    exe = str(Path(tmp) / "solo_native")
    objs = []
    for f in sorted(str(p) for p in LUA.glob("*.c") if p.name not in ("lua.c", "luac.c")):
        o = str(Path(tmp) / (Path(f).stem + ".o"))
        lc = run(["gcc", "-std=c99", "-O1", "-c", f, f"-I{LUA}", "-o", o])
        if lc.returncode:
            print(lc.stderr)
            return None
        objs.append(o)
    cc = run(["gcc", "-std=c17", "-O1", *inc, *src, *objs, "-o", exe, "-lm"])
    if cc.returncode:
        print(cc.stderr)
        return None
    table = (HERE / "custom_table.txt").read_text()
    outs = [run([exe, SEED]), run([exe, SEED, "tag"]), run([exe, SEED, "custom", "2", table]), run([exe, SEED, "custom", "4", table]),
            run([exe, SEED, "file", "2", str(HERE / "sample.tfcards")]), run([exe, SEED, "file", "4", str(HERE / "sample.tfcards")])]
    return "".join(o.stdout for o in outs) if all(o.returncode == 0 for o in outs) else None


def emcc_env():
    emcc = EMSDK / "upstream/emscripten/emcc"
    if not emcc.exists():
        return None
    env = os.environ.copy()
    env["PATH"] = f"{emcc.parent}:{env['PATH']}"
    env["EM_CONFIG"] = str(EMSDK / ".emscripten")
    return env


def emcc_build(env, out_js, extra):
    inc, src = sources()
    lua = sorted(str(p) for p in LUA.glob("*.c") if p.name not in ("lua.c", "luac.c"))
    return run(["emcc", "-std=gnu11", "-O1", *inc, *src, *lua, "-o", out_js, "-sALLOW_MEMORY_GROWTH=1", *extra], env=env)


def node_run(tmp, env):
    node = shutil.which("node")
    if node is None:
        return "no node", None
    js = str(Path(tmp) / "solo_node.js")
    cc = emcc_build(env, js, ["-sENVIRONMENT=node", "-sNODERAWFS=1"])
    if cc.returncode:
        return "build failed", cc.stderr[-2000:]
    table = (HERE / "custom_table.txt").read_text()
    outs = [run([node, js, SEED]), run([node, js, SEED, "tag"]), run([node, js, SEED, "custom", "2", table]),
            run([node, js, SEED, "custom", "4", table]),
            run([node, js, SEED, "file", "2", str(HERE / "sample.tfcards")]), run([node, js, SEED, "file", "4", str(HERE / "sample.tfcards")])]
    bad = [o for o in outs if o.returncode]
    return ("ok", "".join(o.stdout for o in outs)) if not bad else ("run failed", bad[0].stderr[-1000:])


WEB_FLAGS = ["-sENVIRONMENT=web", "-sMODULARIZE=1", "-sEXPORT_NAME=createSolo", "-sSINGLE_FILE=1", "-sWASM_ASYNC_COMPILATION=0",
             "-sEXPORTED_FUNCTIONS=_tf1_solo_run,_tf1_tag_run,_tf1_custom_run,_tf1_catalog_run,_tf1_deck_run,_tf1_catalog_check,_malloc,_free,_main",
             "-sEXPORTED_RUNTIME_METHODS=UTF8ToString,stringToUTF8,lengthBytesUTF8,ccall,HEAPU8"]


def browser(tmp, env, keep):
    js = str(Path(tmp) / "solo.js")
    cc = emcc_build(env, js, WEB_FLAGS)
    if cc.returncode:
        return "build failed: " + cc.stderr[-1500:]
    shutil.copy(HERE / "index.html", Path(tmp) / "index.html")
    firefox = shutil.which("firefox")
    if firefox is None:
        return "built; firefox not installed, page not rendered"
    shot = Path(keep if keep else tmp) / "solo_browser.png"
    prof = Path(tmp) / "profile"
    prof.mkdir()
    r = run([firefox, "--headless", "--no-remote", "--profile", str(prof), "--window-size=1000,800", "--screenshot", str(shot),
             (Path(tmp) / "index.html").as_uri()], timeout=120)
    if shot.exists() and shot.stat().st_size > 0:
        return f"screenshot taken: {shot} (look at it: the status line must say 'duel completed')"
    return "firefox ran but produced no screenshot: " + (r.stderr or "")[-500:]


def main():
    keep = None
    if "--keep" in sys.argv:
        keep = Path(sys.argv[sys.argv.index("--keep") + 1])
        keep.mkdir(parents=True, exist_ok=True)
    expected = (HERE / "expected_output.txt").read_text() + (HERE / "expected_tag.txt").read_text() + (HERE / "expected_custom.txt").read_text() + (HERE / "expected_catalog.txt").read_text()
    with tempfile.TemporaryDirectory() as tmp:
        nat = native(tmp)
        if nat is None:
            print("native: BUILD OR RUN FAILED")
            return 1
        print("native:", "equals expected_output.txt + expected_tag.txt + expected_custom.txt + expected_catalog.txt" if nat == expected else "DIFFERS from the golden files")
        if nat != expected:
            return 1
        env = emcc_env()
        if env is None:
            print("node (wasm): NOT RUN (emsdk not found; set EMSDK)")
            return 2
        state, out = node_run(tmp, env)
        if state != "ok":
            print(f"node (wasm): NOT RUN or failed: {state}\n{out or ''}")
            return 2 if state == "no node" else 1
        same = out == nat
        print("node (wasm):", "byte-identical to native" if same else "DIFFERS from native")
        if not same:
            return 1
        print("browser:", browser(tmp, env, keep))
    return 0


if __name__ == "__main__":
    sys.exit(main())
