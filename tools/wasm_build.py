#!/usr/bin/env python3
"""WebAssembly build of the port (docs/wasm.md). Needs emsdk (default ~/opt/emsdk, or EMSDK env).

  wasm_build.py check   compile every src/*/*.c for wasm32 into build/wasm/ (the feasibility gate; layout
                        checks in the headers run here)
  wasm_build.py web     build the layout probe into build/web/ next to platform/web/index.html (+ the game, if linked)
  wasm_build.py serve   serve build/web on http://localhost:8000
  wasm_build.py browser serve + open Chrome with remote debugging on port 9222, so a session can be driven or
                        inspected from outside while you play (a separate profile: nothing of your own is touched)

Sanity check: `check` must end with "0 failed"; `web` runs the probe under node and must print "layout checks: OK".
"""
import hashlib
import json
import concurrent.futures as cf
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EMSDK = Path(os.environ.get("EMSDK", Path.home() / "opt/emsdk"))
# clang is stricter than gcc on mismatched pointer/int types in the decomp's drafts; those stay warnings
CFLAGS = ["-std=gnu89", "-DNON_MATCHING", "-w", "-Wno-error", "-Wno-incompatible-function-pointer-types",
          "-Wno-int-conversion", "-Wno-incompatible-pointer-types", "-Iinclude"]


def env():
    e = os.environ.copy()
    bin_ = EMSDK / "upstream/emscripten"
    if not (bin_ / "emcc").exists():
        sys.exit(f"emcc not found in {bin_} (git clone https://github.com/emscripten-core/emsdk ~/opt/emsdk; ./emsdk install latest)")
    e["PATH"] = f"{bin_}:{e['PATH']}"
    e["EM_CONFIG"] = str(EMSDK / ".emscripten")
    return e


def emcc(args):
    return subprocess.run(["emcc", *args], cwd=ROOT, env=env(), capture_output=True, text=True)


def compile_one(src):
    out = ROOT / "build/wasm" / src.parent.name / (src.stem + ".o")
    out.parent.mkdir(parents=True, exist_ok=True)
    r = emcc([*CFLAGS, f"-I{src.parent}", "-c", "-o", str(out), str(src)])
    return src, r


def check():
    srcs = sorted((ROOT / "src").glob("*/*.c"))
    with cf.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        results = list(ex.map(compile_one, srcs))
    bad = [(s, r) for s, r in results if r.returncode]
    for s, r in bad:
        print(f"FAIL {s.relative_to(ROOT)}\n{r.stderr[:400]}")
    print(f"wasm32: {len(srcs)} units, {len(bad)} failed")
    return 1 if bad else 0


def web():
    out = ROOT / os.environ.get("WEB_OUT", "build/web")
    out.mkdir(parents=True, exist_ok=True)
    objs = []
    for name in ("ds", "shop", "title", "duel"):
        o = ROOT / f"build/wasm/probe_{name}.o"
        r = emcc([*CFLAGS, "-c", f"platform/web/probe_{name}.c", "-o", str(o)])
        if r.returncode:
            sys.exit(r.stderr)
        objs.append(str(o))
    main = ROOT / "build/wasm/probe_main.o"
    r = emcc(["-c", "platform/web/probe.c", "-o", str(main)])
    if r.returncode:
        sys.exit(r.stderr)
    r = emcc(["-O2", *objs, str(main), "-o", str(out / "probe.js")])
    if r.returncode:
        sys.exit(r.stderr)
    shutil.copy(ROOT / "platform/web/index.html", out / "index.html")
    shutil.copy(ROOT / "platform/web/prepare.js", out / "prepare.js")
    # the page's UI: ui/ is copied whole and ui/manifest.json lists its scripts (lib/ first, then features/ by name), so a
    # new file in ui/features/ shows up in the page without touching anything else
    ui = out / "ui"
    shutil.rmtree(ui, ignore_errors=True)
    shutil.copytree(ROOT / "platform/web/ui", ui)
    # the readers of card patches, shared with the card editor (duel/release/browser-solo); the numbers give the load order
    for n, source in enumerate(("compile-js/compile_catalog.js", "patch-js/card_patch.js", "patch-js/card_writer.js")):
        shutil.copy(ROOT / "duel/content" / source, ui / "lib" / f"{n:02d}-{Path(source).name}")
    sys.path.insert(0, str(ROOT / "duel/release/browser-solo"))
    import build_demo                                     # the names of the game's cards, for the questions of effects
    shutil.copy(ROOT / "duel/release/browser-solo/web_art.js", ui / "lib" / "04-web_art.js")       # the card of a banlist (ui/features/45-cards.js)
    (ui / "lib" / "03-game_card_names.js").write_text(build_demo.card_names(), encoding="utf-8")
    scripts = [f"ui/{d}/{p.name}" for d in ("lib", "features") for p in sorted((ui / d).glob("*.js"))]
    game = ROOT / os.environ.get("WASM_OUT", "build/wasmhost")
    # which build it is: two players who duel over the internet need the same one (ui/features/44-online.js)
    build = hashlib.sha256((game / "tagforce.wasm").read_bytes()).hexdigest()[:16] if (game / "tagforce.wasm").exists() else ""
    (ui / "manifest.json").write_text(json.dumps({"scripts": scripts, "build": build}, indent=1) + "\n")
    for ext in ("js", "wasm", "data"):   # the game, when tools/wasm_link.py has built it
        if (game / f"tagforce.{ext}").exists():
            shutil.copy(game / f"tagforce.{ext}", out / f"tagforce.{ext}")
    node = subprocess.run(["node", str(out / "probe.js")], capture_output=True, text=True)
    print(node.stdout, end="")
    return 0 if "layout checks: OK" in node.stdout else 1


def serve():
    """http.server with the headers that make the page cross-origin isolated (SharedArrayBuffer, threads)."""
    import http.server
    sys.path.insert(0, str(ROOT / "tools"))
    import meet
    os.chdir(ROOT / os.environ.get("WEB_OUT", "build/web"))

    class Handler(http.server.SimpleHTTPRequestHandler):
        def end_headers(self):
            self.send_header("Cross-Origin-Opener-Policy", "same-origin")
            self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
            self.send_header("Cache-Control", "no-store")
            super().end_headers()

        def do_GET(self):
            if self.path.split("?")[0] == "/meet":            # two players on this server (tools/meet.py)
                meet.talk(self)
            else:
                super().do_GET()

        def log_message(self, *a):
            pass
    http.server.SimpleHTTPRequestHandler.extensions_map[".wasm"] = "application/wasm"
    print("http://localhost:8000/index.html")
    http.server.ThreadingHTTPServer((os.environ.get("TAGFORCE_BIND", "127.0.0.1"), 8000), Handler).serve_forever()
    return 0


def browser():
    """The page in a Chrome started with --remote-debugging-port: whoever has a debugger client (Playwright
    connect_over_cdp) can read the screen and the log, press keys and call into the game while you keep playing."""
    home = os.path.expanduser("~")
    for exe in ("google-chrome", "google-chrome-stable", "chromium", "chromium-browser"):
        if shutil.which(exe):
            cmd, profile = [exe], f"{home}/.cache/tagforce-chrome"
            break
    else:
        if not os.path.isdir(f"{home}/.var/app/com.google.Chrome"):
            sys.exit("no Chrome/Chromium found: start yours with --remote-debugging-port=9222 --user-data-dir=<new dir>")
        cmd, profile = ["flatpak", "run", "com.google.Chrome"], f"{home}/.var/app/com.google.Chrome/data/tagforce-profile"
    import time
    srv = subprocess.Popen([sys.executable, os.path.abspath(__file__), "serve"])
    time.sleep(1.5)
    try:
        subprocess.call(cmd + ["--remote-debugging-port=9222", f"--user-data-dir={profile}", "--no-first-run",
                               "--no-default-browser-check", "http://127.0.0.1:8000/index.html"])
    finally:
        srv.terminate()
    return 0


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else ""
    fn = {"check": check, "web": web, "serve": serve, "browser": browser}.get(cmd)
    sys.exit(fn() if fn else __doc__)
