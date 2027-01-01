#!/usr/bin/env python3
"""Characters of the player in the game's page in a headless Chromium: saving places, installing a character with his deck, and what the game gets. usage: page_check.py [--shots DIR]     exit 0 passed, 1 failed, 2 NOT RUN (Chromium is missing)"""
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
                # ---- places of the map: the game says where the player stands
                ev("""window.here = new Int32Array(6); window.Module = { HEAPU8: new Uint8Array(here.buffer), _web_here: () => 0 }; TF.runtimeUp = true;
                  window.save = TF.features.find((f) => f.id === 'place-save'); save.run()""")
                page.expect("no place while the player is not on the map", ev("!document.querySelector('.place-ask') && document.querySelector('.place-said').textContent === 'Walk on the map first'"), "")
                ev("here.set([9, 12, 7, 3, 14, 15]); document.querySelector('.place-said').remove(); save.run()")
                page.expect("the window says where he is", "Room 9, cell 12, 7. Direction 3. It is 14:15 in the game." in ev("document.querySelector('.place-ask').textContent"), "")
                if args.shots:
                    (Path(args.shots) / "place.png").write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
                ev("document.querySelector('.place-ask input').value = 'Canteen'; document.querySelector('.place-ask form').requestSubmit()")
                page.expect("it says that it is saved", ev("document.querySelector('.place-said').textContent") == '"Canteen" saved' and not ev("!!document.querySelector('.place-ask')"), "")
                page.expect("the editor of the same site can read it", json.loads(ev("localStorage.getItem('tf.places')")) == [{"name": "Canteen", "room": 9, "x": 12, "z": 7, "dir": 3}], "")
                ev("save.run(); document.querySelector('.place-ask input').value = 'Canteen'; document.querySelector('.place-ask form').requestSubmit()")
                page.expect("not two with one name", ev("document.querySelector('.place-ask p + label + p').textContent") == "There is a place with this name.", "")
                ev("document.querySelector('.place-ask').close()")
                ev("""window.places = () => { const b = document.createElement('div'); TF.features.find((f) => f.id === 'places').render(b); return b; }; 
                  (() => { const i = places().querySelector('input'); i.value = 'Window'; i.onchange(); })()""")
                page.expect("another name", json.loads(ev("localStorage.getItem('tf.places')"))[0]["name"] == "Window", "")
                ev("places().querySelector('button').click()")
                page.expect("and gone", ev("localStorage.getItem('tf.places')") == "[]", "")
                # ---- a character in a patch, with his deck
                load()
                deck = 'id = "me.d"\nname = "Storm"\ncharacter = "me.kai"\ncharacter_name = "Kai"\nparts = [1]\nfrom = "05-02"\nto = "05-20"\n' + "".join(f"[[card]]\nnumber = {4100 + i}\ncount = 3\n" for i in range(14))
                kai = 'id = "me.kai"\nname = "Kai"\npage = 3\nrank = "blue"\nlike = 50\n[[place]]\nfrom = "08:00"\nroom = 9\nx = 12\nz = 7\ndir = 3\nsay = ["Hi {player}"]\n'
                give = lambda files: json.loads(ev("""(async () => { const c = Object.assign(document.createElement('canvas'), { width: 40, height: 80 }), g = c.getContext('2d'); g.fillStyle = '#f00'; g.fillRect(0, 0, 40, 80);
                  const face = new Uint8Array(await (await new Promise((r) => c.toBlob(r))).arrayBuffer()), text = %s;
                  const b = TFPatch.zip([...Object.entries(text).map(([path, t]) => ({ path, bytes: new TextEncoder().encode(t) })), { path: 'characters/kai/portrait.png', bytes: face }]);
                  const r = await GC.install(new File([b], 'kai.zip')); return JSON.stringify([r.characters, r.decks, r.skipped]); })()""" % json.dumps(files)))  # noqa: E731
                said = give({"characters/kai/character.toml": kai, "decks/storm/deck.toml": deck})
                page.expect("character and deck are installed", said == [["Kai"], ["Storm"], []], str(said))
                made = json.loads(ev(FILE.replace("recipes.bin", "characters.bin")))
                page.expect("the file for the game", made[12:18] == [47, 3, 3, 50, 1, 1] and made[92:98] == [10, 3, 9, 3, 12, 7] and json.loads(ev(FILE))[14] == 47, str(made[:20]))
                at = made[84] | made[85] << 8
                pixel = lambda x, y: made[at + 128 + 4 * (y * 64 + x):][:4]  # noqa: E731
                page.expect("the picture stands on the lower edge", pixel(25, 80) == [255, 0, 0, 255] and pixel(25, 83)[3] > 200 and pixel(1, 40)[3] == 0 and pixel(60, 40)[3] == 0, str([pixel(25, 80), pixel(1, 40)]))
                page.expect("the list names him", "Characters: Kai" in ev("panel()") and "Deck of Kai: Storm" in ev("panel()"), ev("panel()"))
                given = json.loads(ev(GIVEN.replace("RECIPES", "CHARACTERS").replace("recipes.bin", "characters.bin")))
                page.expect("the game gets him at the next start", given[0] == "/characters.bin" and given[1].startswith("84,70,67,72,3,0,0,0,1,0,0,0,47,3"), str(given))
                films = json.loads(ev("""(() => { const video = new Uint8Array(20), r = GC.buildClips([], 1000, [{ number: 47, character: { name: 'Kai' }, scenes: { win: video, other: video } }, { number: 48, character: { name: 'Teo' }, scenes: { start: new Uint8Array(2000) } }]);
                  return JSON.stringify([[...r.parts[0]], r.out]); })()"""))
                page.expect("his videos go in under his number", films[0][8] == 2 and films[0][16:20] == [47, 128, 8, 0] and films[0][32:36] == [47, 128, 6, 0] and films[1][0][0] == "Teo", str(films))
                ev("GC.setEnabled('kai', false)")
                page.expect("gone with his patch", json.loads(ev(FILE.replace("recipes.bin", "characters.bin"))) == [] and "Kai" not in ev("panel()"), "")
                ev("GC.setEnabled('kai', true)")
                page.expect("and back under the same number", json.loads(ev(FILE.replace("recipes.bin", "characters.bin")))[12] == 47, "")
                scene = 'id = "me.e"\nname = "Meeting"\nstart = "auto"\nfrom = "06-15"\nto = "06-20"\n[[step]]\nkind = "say"\nwho = "me.kai"\nsay = "Hi"\n[[step]]\nkind = "duel"\nwho = "me.kai"\ndeck = "me.d"\n'
                said = give({"characters/kai/character.toml": kai, "decks/storm/deck.toml": deck, "events/meeting/event.toml": scene})
                made = json.loads(ev(FILE.replace("recipes.bin", "events.bin")))
                recipe = json.loads(ev(FILE))[12] | json.loads(ev(FILE))[13] << 8
                code = [made[i] | made[i + 1] << 8 for i in range(68, len(made) - 1, 2)]
                page.expect("an event is there, with the numbers of his character and deck", said == [["Kai"], ["Storm"], []] and made[:4] == [84, 70, 69, 86] and [0xC352, 46, 1, 0, 0] == code[10:15] and [0xC3F6, recipe] == code[20:22] and "Events: Meeting" in ev("panel()"), str(said) + str(code[:40]))
                given = json.loads(ev(GIVEN.replace("RECIPES", "EVENTS").replace("recipes.bin", "events.bin")))
                page.expect("the game gets it at the next start", given[0] == "/events.bin" and given[1].startswith("84,70,69,86,2,0,0,0,1"), str(given)[:80])
                said = give({"events/meeting/event.toml": scene})
                page.expect("an event without its character says why", "me.kai is not installed" in str(said[2]), str(said))
                jay = 'id = "me.jay"\nchanges = true\nlike = 2\nlike_name = "Jaden Yuki"\nname = "Jay"\ntalk = ["Yo"]\n'
                said = give({"characters/kai/character.toml": jay, "decks/storm/deck.toml": deck.replace('"me.kai"', "2")})
                made = json.loads(ev(FILE.replace("recipes.bin", "characters.bin")))
                page.expect("one of the game that changes keeps his number, and his deck is there", said == [[], ["Storm"], []] and made[8] == 1 and made[12:18] == [2, 0, 0, 2, 2, 0] and made[20:26] == [74, 0, 97, 0, 121, 0] and "Jay (changed)" in ev("panel()"), str(said) + str(made[:30]))
                said = give({"decks/storm/deck.toml": deck})
                page.expect("a deck without its character says why", said[2] and "its character is not installed" in str(said[2]), str(said))
        finally:
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else "all checks passed")
    return 1 if page.failures else 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
