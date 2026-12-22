#!/usr/bin/env python3
"""Builds the browser page of the synthetic duel (solo.js with the wasm embedded, index.html) into a directory (W-demo).

usage: build_demo.py OUTDIR      needs emcc: $EMSDK (default ~/opt/emsdk) or emcc already on the PATH
Exit 0 with the files written; exit 2 and nothing written when no emcc is found, so a missing tool is never taken for a build.
The page holds only synthetic cards (no game data): it is safe to publish. Stdlib only, Python 3.11+.
"""
import os
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import check_solo  # noqa: E402


def find_env():
    env = check_solo.emcc_env()
    if env is not None:
        return env
    if shutil.which("emcc"):
        return os.environ.copy()
    return None


def build(outdir, env):
    out = Path(outdir)
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        js = Path(tmp) / "solo.js"
        cc = check_solo.emcc_build(env, str(js), check_solo.WEB_FLAGS)
        if cc.returncode or not js.exists():
            return False, cc.stderr[-1500:]
        shutil.copy(js, out / "solo.js")
    shutil.copy(HERE / "index.html", out / "index.html")
    shutil.copy(HERE.parents[1] / "content" / "compile-js" / "compile_catalog.js", out / "compile_catalog.js")
    return True, ""


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    env = find_env()
    if env is None:
        print("NOT BUILT: emcc not found (set EMSDK or put emcc on the PATH)")
        return 2
    ok, err = build(argv[1], env)
    print("built: " + (str(Path(argv[1]) / "index.html") if ok else "FAILED\n" + err))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
