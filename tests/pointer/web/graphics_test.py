#!/usr/bin/env python3
"""The Graphics menu of the game's page (docs/features/F433) in a headless Chromium: the sizes, what the game is started with, the question before a
reload, a device that holds less and one that loses its graphics card. The game is a stand-in: the real one needs the disc.

usage: graphics_test.py [--shots DIR]      exit 0 all checks pass, 1 a check failed, 2 NOT RUN (no Chromium: set CHROME)"""
import base64
import functools
import http.server
import sys
import tempfile
import threading
from pathlib import Path

import page_test
from page_test import Failed, cdp_check

GAME = "window.scale = -1; Module._web_set_pad = () => {}; Module._web_render_scale = () => scale; Module.onRuntimeInitialized();"
MENU = "ui/features/40-graphics.js"
MUTANTS = {
    "the choice is not used": (MENU, "env[NAME] = String(chosen())", "env[NAME] = '2'"),
    "the address loses": (MENU, "own = !(NAME in env);", "own = true;"),
    "reloads without a question": (MENU, "TF.set('resolution', s); note = ''; draw();", "TF.set('resolution', s); note = ''; draw(); if (started) location.reload();"),
    "never asks": (MENU, "if (started && own && chosen() !== started)", "if (0)"),
    "a smaller size is not remembered": (MENU, "if (own) TF.set('resolution', next);", ""),
    "a lost graphics card is not told": (MENU, "if (now < 0 || now === started) return;", "if (now <= 0 || now === started) return;"),
    "a Textures menu beside it": ("ui/features/40-textures.js", "id: 'tx-extract', group: 'Graphics'", "id: 'tx-extract', group: 'Textures'"),
}


def checks(page, shots=None):
    ev, wait = page.cdp.eval, lambda what: cdp_check.wait_for(page.cdp, what, 10)
    menu = "[...document.querySelectorAll('#menus > button')].find(b => b.textContent === 'Graphics')"
    pop = f"document.getElementById({menu}.getAttribute('popovertarget'))"
    start = "TF.start({ name: 'x.iso', size: 7e8 })"
    given = lambda: ev("Module.webEnv.TAGFORCE_RENDER_SCALE")
    pick = lambda s: ev(f"{pop}.querySelector('input[value=\"{s}\"]').click()")
    text = lambda: ev(f"{pop}.textContent")
    checked = lambda: ev(f"{pop}.querySelector('input:checked').value")
    running = lambda: (ev(start), wait("TF.state.phase === 'running'"))

    # ---- before the game
    page.open(1100, 700, game=False)
    page.open(1100, 700, game=False, forget=False)
    page.expect("one menu for both", ev("[...document.querySelectorAll('#menus > button')].map(b => b.textContent).filter(t => /Graphics|Textures/.test(t)).join()"), "Graphics")
    page.expect("the sizes", ev(f"[...{pop}.querySelectorAll('input[type=radio]')].map(i => i.parentNode.textContent).join('|')"), "480×272|960×544 (default)|1440×816|1920×1088")
    page.expect("the resolution is first, the textures below", [ev(f"[...{pop}.querySelectorAll('.sect')].map(e => e.textContent).join('|')"), "Install patch" in text(), "Extract all game images" in text()],
                ["Resolution|Texture patches|Textures of the game", True, True])
    page.expect("today's size without a choice", checked(), "2")
    ev("TF.set('resolution', '')")
    running()
    page.expect("no choice: the game is told nothing", ev("JSON.stringify(Module.webEnv)"), "{}")
    pick(3)
    page.expect("and its size is known", "needs a reload" in text(), True)
    page.open(1100, 700, game=False, forget=False)
    pick(4)
    page.expect("before the game nothing is asked", "Reload" in text(), False)
    ev(f"{menu}.click()")
    if shots:
        (shots / "graphics.png").write_bytes(base64.b64decode(page.cdp.call("Page.captureScreenshot", format="png")["data"]))
    page.open(1100, 700, game=False, forget=False)
    page.expect("remembered", checked(), "4")
    running()
    page.expect("the game starts with it", given(), "4")

    # ---- during the game
    ev("window.here = 1")
    pick(3)
    page.expect("it asks and warns", ["needs a reload" in text(), "not saved in the game is lost" in text(), ev("window.here")], [True, True, 1])
    if shots:
        ev(f"{pop}.showPopover()")
        (shots / "graphics-running.png").write_bytes(base64.b64decode(page.cdp.call("Page.captureScreenshot", format="png")["data"]))
    pick(4)
    page.expect("back to the size in use: no question", "needs a reload" in text(), False)
    pick(3)
    ev(f"[...{pop}.querySelectorAll('button')].find(b => b.textContent === 'Keep playing').click()")
    page.expect("keep playing", ["needs a reload" in text(), "1440×816 is used the next time" in text(), ev("window.here")], [False, True, 1])
    pick(1)
    ev(f"{pop}.querySelector('#resolution-reload').click()")
    wait("!window.here && window.TF && TF.features.some(f => f.id === 'mouse')")
    wait("!!" + menu)
    page.expect("reloaded, with the new size", checked(), "1")

    # ---- a size in the address
    normal = page.url
    page.url = normal + "?env=TAGFORCE_RENDER_SCALE=3"
    page.open(1100, 700, game=False, forget=False)
    running()
    page.expect("the address wins", [given(), checked()], ["3", "1"])
    ev("scale = 2")
    wait("document.getElementById('status').textContent.includes('cannot hold')")
    page.expect("and is not remembered", ev("TF.get('resolution')"), "1")
    page.url = normal

    # ---- a weak device
    page.open(1100, 700, game=False, forget=False)
    pick(4)
    running()
    ev("scale = 4; new Promise(r => setTimeout(r, 1300))")
    page.expect("the size asked for: nothing to say", ev("document.getElementById('status').textContent"), "running")
    ev("scale = 2")
    wait("document.getElementById('status').textContent.includes('This device cannot hold 1920×1088: the game uses 960×544')")
    page.expect("remembered, without a question", [ev("TF.get('resolution')"), "needs a reload" in text()], ["2", False])
    ev("scale = 0")
    wait("document.getElementById('status').textContent.includes('took the graphics card away')")
    page.expect("the next smaller size for the next time", [ev("TF.get('resolution')"), "480×272 is used then" in text()], ["1", True])
    ev("TF.set('resolution', 'x')")
    page.open(1100, 700, game=False, forget=False)
    page.expect("a damaged choice is the default", checked(), "2")


def run(page, shots=None):
    try:
        checks(page, shots)
    except (Failed, AssertionError, TimeoutError, RuntimeError, IndexError, TypeError, SystemExit) as error:
        return str(error) or type(error).__name__
    return None


def main():
    chrome = cdp_check.find_chrome()
    if chrome is None:
        print("NOT RUN: Chromium is missing (set CHROME)")
        return 2
    shots = Path(sys.argv[sys.argv.index("--shots") + 1]) if "--shots" in sys.argv else None
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as temporary:
        folder = Path(temporary) / "site"
        folder.mkdir()
        page_test.site(folder)
        (folder / "tagforce.js").write_text(GAME)

        class Handler(http.server.SimpleHTTPRequestHandler):
            def end_headers(self):
                self.send_header("Cross-Origin-Opener-Policy", "same-origin")
                self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
                self.send_header("Cache-Control", "no-store")
                super().end_headers()

            def log_message(self, *_a):
                pass
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Handler, directory=str(folder)))
        threading.Thread(target=server.serve_forever, daemon=True).start()
        url = f"http://127.0.0.1:{server.server_port}/index.html"
        try:
            with cdp_check.browser(chrome, temporary) as cdp:
                cdp.call("Page.enable")
                failed = run(page_test.Page(cdp, url), shots)
                if failed:
                    print(failed)
                    return 1
                for name, (file, right, wrong) in MUTANTS.items():
                    path = folder / file
                    text = path.read_text(encoding="utf-8")
                    if text.count(right) != 1:
                        print(f"update the wrong version {name!r}: its text is not in {file} once")
                        return 1
                    path.write_text(text.replace(right, wrong), encoding="utf-8")
                    failed = run(page_test.Page(cdp, url))
                    path.write_text(text, encoding="utf-8")
                    if not failed:
                        print(f"the test accepts a wrong version: {name}")
                        return 1
        finally:
            server.shutdown()
    print(f"the Graphics menu passed, {len(MUTANTS)} wrong versions rejected")
    return 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main))
