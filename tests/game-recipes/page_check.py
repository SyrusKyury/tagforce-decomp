#!/usr/bin/env python3
"""Decks of characters that come in a patch, in the game's page in a headless Chromium: installing, the switch of the patch, removing, and what the game gets. usage: page_check.py [--shots DIR]     exit 0 passed, 1 failed, 2 NOT RUN (Chromium is missing)"""
import argparse
import base64
import functools
import http.server
import importlib.util
import json
import sys
import tempfile
import time
import threading
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(ROOT / "tests/game-cards"), str(ROOT / "duel/release/browser-solo")]
import cards_check  # noqa: E402
import cdp_check  # noqa: E402

spec = importlib.util.spec_from_file_location("cards_page_check", ROOT / "tests/game-cards/page_check.py")
cards_page = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cards_page)
GIVEN = cards_page.HANDOVER.split("const b = files['/cards.bin'];")[0] + "return JSON.stringify([window.ENV.TAGFORCE_RECIPES || null, files['/recipes.bin'] ? Array.from(files['/recipes.bin'].slice(0, 21)).join() : null]); })()"
PANEL = """window.panel = async () => { const b = document.createElement('div'); await TF.features.find((f) => f.id === 'cards-list').render(b); return b.textContent; }"""
FILE = """(async () => { const f = await (await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards')).getFileHandle('recipes.bin'); return JSON.stringify([...new Uint8Array(await (await f.getFile()).arrayBuffer())]); })()"""


class Handler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *_a):
        pass


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--shots")
    args = parser.parse_args(argv)
    chrome = cdp_check.find_chrome()
    if chrome is None:
        print("NOT RUN: Chromium (set CHROME) is missing")
        return 2
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Handler, directory=str(cards_page.site(tmp))))
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with cdp_check.browser(chrome, tmp) as cdp:
                cdp.sock.settimeout(120)
                cdp.call("Page.enable")
                page = cards_check.Page(cdp, f"http://127.0.0.1:{server.server_port}/index.html", args.shots)

                def load():
                    cdp.call("Page.navigate", url="about:blank")
                    cdp_check.wait_for(cdp, "location.href === 'about:blank'")
                    cdp.call("Page.navigate", url=page.url)
                    cdp_check.wait_for(cdp, "window.TF && TF.features.some(f => f.id === 'cards-list') && !!window.TFPatch")
                    cdp.eval(PANEL)

                ev = cdp.eval
                load()
                page.expect("the page has no menu to make decks", "ecipes" not in ev("TF.features.filter(f => f.group === 'Cards').map(f => (f.label || '') + (f.section || '')).join('|')"), "")
                old = {"list": [{"id": 0x163, "name": "Old", "character": 5, "characterName": "Ada", "parts": [1], "from": [1, 1], "to": [2, 1], "deck": {"main": [4100] * 40, "extra": [], "side": []}}], "gone": []}
                ev(f"TFRecipes.save({json.dumps(old)})")
                ev("GC.refresh()")
                for _ in range(40):                       # the page may still be busy with its own first refresh
                    if "Old" not in ev("panel()") and len(json.loads(ev(FILE))) == 12:
                        break
                    time.sleep(0.25)
                    ev("GC.refresh()")
                page.expect("a deck once given in that menu goes", "Old" not in ev("panel()") and len(json.loads(ev(FILE))) == 12, "")
                # ---- a deck in a patch
                deck = 'id = "me.d"\\nname = "Storm"\\ncharacter = 9\\ncharacter_name = "Bruno"\\nparts = [1]\\nfrom = "05-02"\\nto = "05-20"\\n' + "".join(f"[[card]]\\nnumber = {4100 + i}\\ncount = 3\\n" for i in range(14))
                said = json.loads(ev("""(async () => { const b = TFPatch.zip([{ path: 'decks/storm/deck.toml', bytes: new TextEncoder().encode("%s") }]);
                  const r = await GC.install(new File([b], 'storm.zip')); return JSON.stringify([r.name, r.decks, r.skipped]); })()""" % deck.replace('"', '\\"')))
                page.expect("a patch with only a deck is installed", said == ["storm", ["Storm"], []], str(said))
                text, made = ev("panel()"), json.loads(ev(FILE))
                page.expect("the character plays it", "Deck of Bruno: Storm. Part 1, 2 May to 20 May" in text and made[14:20] == [9, 1, 1, 2, 1, 20] and made[22:25] == [42, 0, 0], text + str(made[:30]))
                ev("GC.setEnabled('storm', false)")
                page.expect("not with its patch switched off", "Storm" not in ev("panel()") and len(json.loads(ev(FILE))) == 12, "")
                ev("GC.setEnabled('storm', true)")
                page.expect("and again with it", "Storm" in ev("panel()") and json.loads(ev(FILE))[12:14] == made[12:14], "")
                given = json.loads(ev(GIVEN))
                page.expect("the game gets it at the next start", given[0] == "/recipes.bin" and given[1].startswith("84,70,82,67,1,0,0,0,1,0,0,0,"), str(given))
                if args.shots:
                    (Path(args.shots) / "decks.png").write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
                ev("GC.remove('storm')")
                page.expect("gone with the patch", "Storm" not in ev("panel()"), "")
        finally:
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else "all checks passed")
    return 1 if page.failures else 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
