#!/usr/bin/env python3
"""The Cards menu of the game's page with a patch that has videos, in a headless Chromium: installing, what the menu says, the switch, and what the
game gets. usage: page_check.py [--shots DIR]      exit 0 all checks pass, 1 a check failed, 2 NOT RUN (Chromium is missing)"""
import argparse
import base64
import functools
import http.server
import json
import sys
import tempfile
import threading
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE), str(ROOT / "tests/game-cards"), str(ROOT / "duel/release/browser-solo")]
import cards_check  # noqa: E402
import cdp_check  # noqa: E402
import importlib.util  # noqa: E402
import test_page_clips as made  # noqa: E402

spec = importlib.util.spec_from_file_location("cards_page_check", ROOT / "tests/game-cards/page_check.py")
cards_page = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cards_page)
GIVEN = cards_page.HANDOVER.split("const b = files['/cards.bin'];")[0] + "return JSON.stringify([window.ENV.TAGFORCE_CLIPS || null, files['/clips.bin'] ? Array.from(files['/clips.bin'].slice(0, 9)).join() : null]); })()"
MENU = "(async () => { const b = document.createElement('div'); await TF.features.find(f => f.id === 'cards-list').render(b); return b.textContent; })()"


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
        fox = made.MONSTER.format("fox").encode()
        patch = cards_page.patch(tmp, "volpe.zip", {"fox": {"card.toml": fox, "summon.clip": made.SHORT, "attack.clip": made.SHORT[:-1]}, "owl": {"card.toml": fox.replace(b"fox", b"owl")}})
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

                load()
                data = base64.b64encode(patch.read_bytes()).decode()
                cdp.eval(f"(async () => {{ const b = Uint8Array.from(atob('{data}'), c => c.charCodeAt(0)); await TF.features.find(f => f.id === 'cards-install').onFiles([new File([b], 'volpe.zip')]); }})()")
                log = page.text("#log")
                page.expect("the cards enter, the wrong video is named", "volpe installed, 2 cards" in log and "its video attack.clip does not: it is damaged" in log, log)
                page.expect("the menu has the switch", cdp.eval(MENU) == "volpeRemoveVideos of cards and characters (1)", cdp.eval(MENU))
                load()
                page.expect("the game gets the videos after a reload", json.loads(cdp.eval(GIVEN)) == ["/clips.bin", "84,70,67,83,1,0,0,0,1"], cdp.eval("1"))
                load()
                cdp.eval("GC.setClips(false)")
                page.expect("switched off it gets none", json.loads(cdp.eval(GIVEN)) == [None, None])
                load()
                page.expect("the switch is remembered", cdp.eval("(async () => { const b = document.createElement('div'); await TF.features.find(f => f.id === 'cards-list').render(b); return b.querySelector('[title=\"Videos of cards and characters\"]').checked; })()") is False)
                cdp.eval("GC.setClips(true)")
                page.expect("and on again", json.loads(cdp.eval(GIVEN))[0] == "/clips.bin")
                load()
                cdp.eval("(async () => (await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards')).removeEntry('clips.bin'))()")
                load()
                cdp_check.wait_for(cdp, "(async () => { try { await (await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards')).getFileHandle('clips.bin'); return true; } catch (e) { return false; } })()")
                page.expect("the file that an older page did not write is made when the page opens", json.loads(cdp.eval(GIVEN))[0] == "/clips.bin")
                if args.shots:
                    import time
                    cdp.eval("[...document.querySelectorAll('button')].find(b => b.textContent.trim() === 'Cards').click()")
                    time.sleep(0.6)
                    (Path(args.shots) / "menu-videos.png").write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
        finally:
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else "all checks passed")
    return 1 if page.failures else 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
