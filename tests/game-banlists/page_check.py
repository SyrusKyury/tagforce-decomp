#!/usr/bin/env python3
"""Banlists in the game's page in a headless Chromium: those of the game, one of a patch, the default, and what the game gets. usage: page_check.py [--shots DIR]     exit 0 passed, 1 failed, 2 NOT RUN (Chromium is missing)"""
import argparse
import base64
import functools
import http.server
import importlib.util
import json
import sys
import tempfile
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(ROOT / "tests/game-cards"), str(ROOT / "duel/release/browser-solo")]
import cards_check  # noqa: E402
import cdp_check  # noqa: E402

spec = importlib.util.spec_from_file_location("cards_page_check", ROOT / "tests/game-cards/page_check.py")
cards_page = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cards_page)
GIVEN = cards_page.HANDOVER.split("const b = files['/cards.bin'];")[0] + "return JSON.stringify([window.ENV.TAGFORCE_BANLISTS || null, files['/banlists.bin'] ? Array.from(files['/banlists.bin']) : null]); })()"
PANEL = """window.panel = async () => { const b = document.createElement('div'); await TF.features.find((f) => f.id === 'cards-banlists').render(b); window.box = b;
  return JSON.stringify([...b.querySelectorAll('.banlist')].map((l) => [l.querySelector('b').textContent, l.querySelector('small').textContent, l.querySelector('input').checked])); };
window.choose = async (id) => { await panel(); document.body.append(box); [...box.querySelectorAll('input')].find((i) => i.value === id).click(); await new Promise((r) => setTimeout(r, 300)); box.remove(); }"""
CARD = 'schema = 1\nid = "me.fox"\nname = "Fox"\ntype = "monster"\nattribute = "fire"\nrace = "beast"\nlevel = 4\natk = 1500\ndef = 1000\ndescription = "A fox."\n'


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
                    cdp_check.wait_for(cdp, "window.TF && TF.features.some(f => f.id === 'cards-banlists') && !!window.TFPatch")
                    cdp.eval(PANEL)

                ev = cdp.eval
                load()
                rows = lambda: json.loads(ev("panel()"))  # noqa: E731
                page.expect("the two lists of the game, and no default", [r[0] for r in rows()] == ["No default", "Default Settings", "Second list of the game"] and [r[2] for r in rows()] == [True, False, False], str(rows()))
                page.expect("the game gets no file without a choice", json.loads(ev(GIVEN))[0] is None, ev(GIVEN))
                ev("choose('game:2')")
                given = json.loads(ev(GIVEN))
                page.expect("one of the game as the default, without a patch", given[0] == "/banlists.bin" and given[1][:16] == [84, 70, 66, 76, 1, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0], str(given))
                card = CARD.replace("\n", "\\n").replace('"', '\\"')
                toml = 'id = "me.casa"\\nname = "Casa"\\ncover = "me.fox"\\n[[card]]\\nnumber = 4100\\nlimit = 0\\n[[card]]\\nid = "me.fox"\\nlimit = 1\\n'.replace('"', '\\"')
                said = json.loads(ev("""(async () => { const t = new TextEncoder(), b = TFPatch.zip([{ path: 'fox/card.toml', bytes: t.encode("%s") }, { path: 'banlists/casa/banlist.toml', bytes: t.encode("%s") }]);
                  const r = await GC.install(new File([b], 'casa.zip')); return JSON.stringify([r.banlists, r.added, r.skipped]); })()""" % (card, toml)))
                page.expect("a patch brings one", said == [["Casa"], 1, []] and [r[:2] for r in rows()][3:] == [["Casa", "1 Forbidden, 1 Limited"]] and rows()[2][2], str(said) + str(rows()))
                ev("choose('me.casa')")
                load()
                given = json.loads(ev(GIVEN))
                page.expect("chosen, and kept after a reload", rows()[3][2] and given[1][8:12] == [2, 0, 0, 0] and given[1][12:16] == given[1][96:100] and given[1][-8:] == [4, 16, 0, 0, 0, 128, 1, 0], str(given[1][-8:]))
                if args.shots:
                    ev("TF.features.find((f) => f.id === 'cards-banlists') && TF.window('Banlists', (b) => { const box = document.createElement('div'); box.className = 'rows'; b.append(box); return TF.features.find((f) => f.id === 'cards-banlists').render(box); })")
                    time.sleep(.5)
                    (Path(args.shots) / "banlists.png").write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
                ev("GC.setEnabled('casa', false)")
                page.expect("with its patch off the save keeps its list", rows()[0][2] and len(rows()) == 3 and json.loads(ev(GIVEN))[0] is None, str(rows()))
                ev("GC.setEnabled('casa', true)")
                page.expect("and it is the default again with it", rows()[3][2], str(rows()))
                ev("choose('')")
                page.expect("no default any more", rows()[0][2] and json.loads(ev(GIVEN))[1][12:16] == [0, 0, 0, 0], str(rows()))
        finally:
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else "all checks passed")
    return 1 if page.failures else 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
