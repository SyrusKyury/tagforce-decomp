#!/usr/bin/env python3
"""The menu of the recipes in the game's page, in a headless Chromium with a stand-in for the running game: giving a deck, what the menu says, the switch,
removing, and what the game gets at the next start. usage: page_check.py [--shots DIR]     exit 0 passed, 1 failed, 2 NOT RUN (Chromium is missing)"""
import argparse
import base64
import functools
import http.server
import importlib.util
import json
import sys
import tempfile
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
# deck 0 has 40 cards, deck 2 has 39; characters 5 and 9; texts are at 256 bytes each
GAME = """(() => {
  const heap = new Uint8Array(8192), names = ['', 'Mine', 'Small', 'Ada', 'Bruno'];
  names.forEach((s, i) => [...s].forEach((c, k) => { heap[i * 256 + 2 * k] = c.charCodeAt(0); }));
  window.written = []; window.told = 0;
  window.Module = { HEAPU8: heap, FS: { writeFile: (p, b) => window.written.push([p, b.length]) }, _web_deck_name: (i) => ({ 0: 256, 2: 512 })[i] || 0,
    _web_deck_count: (i, w) => (w === 0 ? (i === 0 ? 40 : i === 2 ? 39 : 0) : w === 1 && i === 0 ? 1 : 0), _web_deck_card: (i, w, n) => (n === 3 ? 0x8001 : 4100 + n), _web_character_name: (t) => ({ 5: 768, 9: 1024 })[t] || 0,
    _web_recipes_changed: () => { window.told++; } };
  TF.runtimeUp = true; TF.state.phase = 'running';
})()"""
PANEL = """window.panel = async () => { document.querySelector('#recipes-here')?.remove(); const b = document.createElement('div'); b.id = 'recipes-here'; b.className = 'rows'; b.style = 'position:fixed;top:8px;left:8px;width:340px;padding:12px;z-index:99;background:Canvas';
  document.body.append(b); await TF.features.find((f) => f.id === 'recipes').render(b); return b.textContent; };
window.row = (label) => [...document.querySelectorAll('#recipes-here .row')].find((r) => r.firstChild.textContent === label);
window.press = async (e, value) => { if (value !== undefined) { e.value = value; e.dispatchEvent(new Event(e.tagName === 'INPUT' ? 'input' : 'change')); } else e.click(); await new Promise((ok) => setTimeout(ok, 150)); return document.querySelector('#recipes-here').textContent; };"""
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
                    cdp_check.wait_for(cdp, "window.TF && TF.features.some(f => f.id === 'recipes') && !!window.TFPatch")
                    cdp.eval(PANEL)

                ev = cdp.eval
                load()
                page.expect("without the game there is nothing to choose", "Start the game" in ev("panel()"), ev("panel()"))
                ev(GAME)
                text = ev("panel()")
                page.expect("the decks and the characters", "In use: Mine (40)" in text and "Small (39)" in text and text.index("Ada") < text.index("Bruno"), text)
                ev("press(document.querySelector('#recipes-here button'))")
                page.expect("a character has to be chosen", "choose a character" in ev("document.querySelector('#log').textContent"), "")
                ev("press(row('Character').querySelector('select'), '5')")
                ev("press(row('Deck').querySelector('select'), '2')")
                ev("press(document.querySelector('#recipes-here button'))")
                page.expect("a small deck is refused", "the deck has 39 cards" in ev("document.querySelector('#log').textContent"), "")
                ev("press(row('Deck').querySelector('select'), '0')")
                text = ev("press(row('To').querySelectorAll('select')[1], '2')")
                page.expect("a part that begins later", "Part 2 and 3 begins later" in text, text)
                page.expect("the days of the month", ev("row('To').querySelector('select').options.length") == 30, "")
                ev("press(row('Part of the story').querySelectorAll('input')[1])")
                ev("press(row('Part of the story').querySelectorAll('input')[2])")
                ev("press(row('Name').querySelector('input'), 'Dragons')")
                text = ev("press([...document.querySelectorAll('#recipes-here button')].find(b => b.textContent.startsWith('Give')))")
                page.expect("it is given", "Ada: Dragons" in text and "Part 1, 1 May to 30 June" in text, text)
                text = ev("press(row('Character').querySelector('select'), '5')")
                page.expect("and the next one says who has these days", "On some of these days Ada has Dragons too" in text, text)
                made = json.loads(ev(FILE))
                page.expect("the file", len(made) == 12 + 330 and made[12:25] == [0x63, 1, 5, 1, 1, 1, 2, 30, 0, 0, 40, 1, 0], str(made[:30]))
                page.expect("a card of the player", made[12 + 78 + 6:12 + 78 + 8] == [1, 0x80], str(made[90:100]))
                page.expect("the running game has it", ev("JSON.stringify([written, told])") == '[[["/recipes.bin",342]],1]', ev("JSON.stringify([written, told])"))
                if args.shots:
                    (Path(args.shots) / "recipes.png").write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
                ev("press(document.querySelector('#recipes-here .row .switch[title=Enabled]'))")
                page.expect("switched off", len(json.loads(ev(FILE))) == 12, "")
                ev("press(document.querySelector('#recipes-here .row .switch[title=Enabled]'))")
                given = json.loads(ev(GIVEN))
                page.expect("the game gets it at the next start", given[0] == "/recipes.bin" and given[1].startswith("84,70,82,67,1,0,0,0,1,0,0,0,99,1,5,"), str(given))
                load()
                text = ev("panel()")
                page.expect("the list is there without the game", "Ada: Dragons" in text, text)
                text = ev("press([...document.querySelectorAll('#recipes-here button')].find(b => b.textContent === 'Remove'))")
                page.expect("removed", "Dragons" not in text and len(json.loads(ev(FILE))) == 12, text)
                # ---- a deck in a patch
                deck = 'id = "me.d"\\nname = "Storm"\\ncharacter = 9\\ncharacter_name = "Bruno"\\nparts = [1]\\nfrom = "05-02"\\nto = "05-20"\\n' + "".join(f"[[card]]\\nnumber = {4100 + i}\\ncount = 3\\n" for i in range(14))
                said = json.loads(ev("""(async () => { const b = TFPatch.zip([{ path: 'decks/storm/deck.toml', bytes: new TextEncoder().encode("%s") }]);
                  const r = await GC.install(new File([b], 'storm.zip')); return JSON.stringify([r.name, r.decks, r.skipped]); })()""" % deck.replace('"', '\\"')))
                page.expect("a patch with only a deck is installed", said == ["storm", ["Storm"], []], str(said))
                text, made = ev("panel()"), json.loads(ev(FILE))
                page.expect("the character plays it", "Bruno: Storm" in text and "From a patch" in text and "Remove" not in text and made[14:20] == [9, 1, 1, 2, 1, 20] and made[22] == 42, text + str(made[:30]))
                ev("GC.setEnabled('storm', false)")
                page.expect("not with its patch switched off", "Storm" not in ev("panel()") and len(json.loads(ev(FILE))) == 12, "")
                ev("GC.setEnabled('storm', true)")
                page.expect("and again with it", "Bruno: Storm" in ev("panel()") and json.loads(ev(FILE))[12:14] == made[12:14], "")
                ev("GC.remove('storm')")
                page.expect("gone with the patch", "Storm" not in ev("panel()"), "")
        finally:
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else "all checks passed")
    return 1 if page.failures else 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
