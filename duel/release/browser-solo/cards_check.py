#!/usr/bin/env python3
"""Uses the custom cards page (cards.html) in a headless Chromium the way an author does, and checks what it shows (stdlib only).

usage: cards_check.py [--native] [--shots DIR]     exit 0 all checks pass, 1 a check failed, 2 NOT RUN (a tool is missing: never a pass)
  default    the engine is the wasm module, built with emcc as on the published page
  --native   the engine is the same C code built with gcc into a shared library; the page reaches it through this script's server.
             It checks the page without emsdk; it says nothing about the wasm build.
  --shots    writes PNG pictures of the page there, for a person to look at
The page is served over http on 127.0.0.1, because the browser keeps stored data per origin. The cards are made here: no game data.
"""
import argparse
import ctypes
import http.server
import json
import os
import struct
import subprocess
import sys
import tempfile
import threading
import time
import urllib.parse
import urllib.request
import zipfile
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build_demo  # noqa: E402
import cdp_check  # noqa: E402
import check_solo  # noqa: E402

SHIM = """// Stand-in for solo.js: the calls go to the native engine behind the server of cards_check.py.
function createSolo() {
  var heap = new Uint8Array(1 << 25), top = 16;
  function ask(name, query, bytes) {
    var r = new XMLHttpRequest();
    r.open("POST", "/engine/" + name + "?" + new URLSearchParams(query), false);
    r.send(bytes);
    if (r.status !== 200) { throw new Error("engine: " + r.status); }
    return JSON.parse(r.responseText);
  }
  function put(ptr, text) { var b = new TextEncoder().encode(text); heap.set(b, ptr); heap[ptr + b.length] = 0; }
  return Promise.resolve({
    HEAPU8: heap, _free: function () {}, _malloc: function (n) { if (top + n > heap.length) { top = 16; } var p = top; top += n + 8 & ~7; return p; },
    UTF8ToString: function (p) { return new TextDecoder().decode(heap.subarray(p, heap.indexOf(0, p))); },
    _tf1_catalog_check: function (ptr, n, out, room) { var r = ask("check", { room: room }, heap.slice(ptr, ptr + n)); put(out, r.text); return r.status; },
    ccall: function (name, _r, _t, a) { return ask("deck", { seed: a[0], seats: a[3], deck: a[4] }, heap.slice(a[1], a[1] + a[2])).text; }
  });
}
"""


def native_library(tmp):
    """The engine as a shared library with the functions the wasm module exports, or None."""
    inc, src = check_solo.sources()
    lua = sorted(str(p) for p in check_solo.LUA.glob("*.c") if p.name not in ("lua.c", "luac.c"))
    out = Path(tmp) / "engine.so"
    cc = check_solo.run(["gcc", "-std=gnu17", "-O1", "-shared", "-fPIC", *inc, *src, *lua, "-o", str(out), "-lm"])
    if cc.returncode:
        print(cc.stderr[-1500:])
        return None
    lib = ctypes.CDLL(str(out))
    lib.tf1_deck_run.restype = ctypes.c_char_p
    lib.tf1_deck_run.argtypes = [ctypes.c_uint, ctypes.c_char_p, ctypes.c_uint, ctypes.c_uint, ctypes.c_char_p]
    lib.tf1_catalog_check.argtypes = [ctypes.c_char_p, ctypes.c_uint, ctypes.c_char_p, ctypes.c_uint]
    return lib


def handler(site, lib):
    class Handler(http.server.SimpleHTTPRequestHandler):
        def __init__(self, *args):
            super().__init__(*args, directory=str(site))

        def log_message(self, *_args):
            pass

        def do_POST(self):
            url = urllib.parse.urlsplit(self.path)
            query = dict(urllib.parse.parse_qsl(url.query, keep_blank_values=True))
            data = self.rfile.read(int(self.headers["Content-Length"]))
            if url.path == "/engine/check":
                room = int(query["room"])
                out = ctypes.create_string_buffer(room)
                answer = {"status": lib.tf1_catalog_check(data, len(data), out, room), "text": out.value.decode()}
            else:
                answer = {"text": lib.tf1_deck_run(int(query["seed"]), data, len(data), int(query["seats"]), query["deck"].encode()).decode()}
            body = json.dumps(answer).encode()
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
    return Handler


def png(width, height, top, bottom):
    """A synthetic picture: a vertical blend of two colors."""
    rows = b"".join(b"\0" + bytes(a + (b - a) * y // height for a, b in zip(top, bottom)) * width for y in range(height))

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")


def monster(card_id, name, atk, description=""):
    return (f'id = "{card_id}"\nname = "{name}"\ndescription = "{description}"\ntype = "monster"\nrace = "dragon"\nattribute = "fire"\n'
            f'level = 4\natk = {atk}\ndef = 1000\nabilities = ["effect"]\n').encode()


PIERCE = b'return Effect.continuous { apply = Status.rule("piercing") }\n'
BROKEN = HERE / "fixtures" / "broken"


def patches(tmp):
    """The files an author would have: name -> path."""
    def pack(name, entries):
        path = Path(tmp) / name
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
            for entry, data in entries.items():
                z.writestr(entry, data)
        return path
    first = pack("first patch.zip", {
        "cards/drake/card.toml": monster("me.drake", "Ember <b>Drake</b>", 1700, "Deals piercing battle damage."),
        "cards/drake/effect-pierce.lua": PIERCE, "cards/drake/artwork.png": png(400, 400, (250, 180, 60), (120, 20, 40)),
        "cards/golem/card.toml": monster("me.golem", "Quiet Golem", 1200), "cards/golem/photo.png": png(8, 8, (0, 0, 0), (9, 9, 9)),
        "cards/wrong/card.toml": (BROKEN / "wrong/card.toml").read_bytes(), "cards/wrong/effect-wrong.lua": (BROKEN / "wrong/effect-wrong.lua").read_bytes(),
        "cards/torn/card.toml": b"id = [",
    })
    second = pack("stronger.zip", {"card.toml": monster("me.drake", "Ember Drake", 2300)})
    late = pack("late.zip", {"late/card.toml": (BROKEN / "late/card.toml").read_bytes(), "late/effect-late.lua": (BROKEN / "late/effect-late.lua").read_bytes()})
    damaged = Path(tmp) / "damaged.zip"
    damaged.write_bytes(first.read_bytes()[:-40])
    folder = Path(tmp) / "one card"
    folder.mkdir()
    (folder / "card.toml").write_bytes(monster("me.solo", "Lone Wyrm", 1500))
    (folder / "artwork.png").write_bytes(png(300, 420, (40, 90, 200), (10, 20, 60)))
    return {"first": first, "second": second, "late": late, "damaged": damaged, "folder": folder,
            "compiled": HERE / "sample.tfcards"}


class Page:
    def __init__(self, cdp, url, shots):
        self.cdp, self.url, self.shots, self.failures = cdp, url, shots, []

    def load(self):
        self.cdp.call("Page.navigate", url="about:blank")
        cdp_check.wait_for(self.cdp, "location.href === 'about:blank'")
        self.cdp.call("Page.navigate", url=self.url)
        cdp_check.wait_for(self.cdp, "document.body && document.body.dataset.ready === '1'")

    def text(self, selector):
        return self.cdp.eval(f"[...document.querySelectorAll({json.dumps(selector)})].map(e => e.textContent).join('\\n')")

    def pick(self, path, selector="#file"):
        self.cdp.eval("document.getElementById('message').textContent = ''")
        root = self.cdp.call("DOM.getDocument")["root"]["nodeId"]
        node = self.cdp.call("DOM.querySelector", nodeId=root, selector=selector)["nodeId"]
        self.cdp.call("DOM.setFileInputFiles", files=[str(path)], nodeId=node)
        return cdp_check.wait_for(self.cdp, "document.getElementById('message').textContent")

    def duels(self, rounds, seats=2):
        self.cdp.eval(f"document.getElementById('rounds').value = {rounds}; document.getElementById('seats').value = '{seats}';"
                      "document.getElementById('result').textContent = ''; document.getElementById('run').click()")
        return cdp_check.wait_for(self.cdp, "/played|stopped/.test(document.getElementById('result').textContent) && "
                                            "document.getElementById('result').textContent", 120)

    def expect(self, what, ok, seen=""):
        print(("ok    " if ok else "FAIL  ") + what)
        if not ok:
            self.failures.append(what + (f" (seen: {seen!r})" if seen else ""))

    def shot(self, name, width=1280, height=900):
        if not self.shots:
            return
        import base64
        self.cdp.call("Emulation.setDeviceMetricsOverride", width=width, height=height, deviceScaleFactor=1, mobile=False)
        size = self.cdp.eval("document.documentElement.scrollHeight")
        self.cdp.call("Emulation.setDeviceMetricsOverride", width=width, height=max(height, size), deviceScaleFactor=1, mobile=False)
        data = self.cdp.call("Page.captureScreenshot", format="png")["data"]
        (Path(self.shots) / name).write_bytes(base64.b64decode(data))
        self.cdp.call("Emulation.clearDeviceMetricsOverride")


def scenario(page, files):
    page.load()
    page.expect("an empty page shows only the way to add a patch", page.cdp.eval("document.getElementById('try-section').hidden"))
    page.shot("empty.png")

    message = page.pick(files["first"])
    cards, notes = page.text("#cards"), page.text("#patches .notes li")
    page.expect("a zip is added and its good cards counted", message == "first patch added: 3 cards.", message)
    page.expect("a name with markup is shown as text", "Ember <b>Drake</b>" in cards and not page.cdp.eval("!!document.querySelector('#cards b')"), cards)
    cdp_check.wait_for(page.cdp, "[...document.querySelectorAll('#cards img')].every(i => i.complete)")
    page.expect("the picture of the card is shown", page.cdp.eval("[...document.querySelectorAll('#cards img')].map(i => i.naturalWidth).join()") == "400")
    page.expect("a wrong script names its file and line", "Cannot be played: effect-wrong.lua:2:" in cards, cards)
    page.expect("a wrong card.toml and a picture with another name are listed", "cards/torn: card.toml" in notes and "photo.png is not used" in notes, notes)
    result = page.duels(20)
    page.expect("solo duels with the cards run clean", result == "20 duels played, no script failed.", result)
    page.expect("the deck is completed to 20 cards", "usable_cards 20\n" in page.text("#out"), page.text("#out"))
    result = page.duels(5, 4)
    page.expect("Tag duels run clean", result == "5 duels played, no script failed." and "seats 4" in page.text("#out"), result)
    page.shot("cards.png")
    page.shot("cards-phone.png", 390, 844)

    page.load()
    page.expect("the patch is still there after a reload", "Quiet Golem" in page.text("#cards") and "first patch" in page.text("#patches"))
    page.pick(files["second"])
    page.expect("a later patch replaces the card with the same id", "ATK 2300" in page.text("#cards") and "ATK 1700" not in page.text("#cards"), page.text("#cards"))
    page.cdp.eval("document.querySelectorAll('#patches input')[1].click()")
    cdp_check.wait_for(page.cdp, "document.getElementById('cards').textContent.includes('ATK 1700')")
    page.load()
    page.expect("a patch switched off stays off after a reload", "ATK 1700" in page.text("#cards") and "stronger" in page.text("#patches"))

    message = page.pick(files["damaged"])
    page.expect("a damaged zip is refused with a reason and changes nothing", message.startswith("damaged was not added:") and "damaged" not in page.text("#patches"), message)
    page.pick(files["late"])
    result = page.duels(20)
    page.expect("a script that fails in a duel is reported with its line", "mistakes" in result and "effect-late.lua:3:" in page.text("#errors"), page.text("#errors"))
    page.pick(files["folder"], "#folder")
    page.expect("the folder of one card is a patch too", "Lone Wyrm" in page.text("#cards") and "one card" in page.text("#patches"), page.text("#patches"))
    message = page.pick(files["compiled"])
    page.expect("a compiled file is a patch too", message == "sample added: 23 cards.", message)
    page.shot("many.png")

    while page.cdp.eval("document.querySelectorAll('#patches button').length"):
        left = page.cdp.eval("document.querySelectorAll('#patches button').length")
        page.cdp.eval("document.querySelector('#patches button').click()")
        cdp_check.wait_for(page.cdp, f"document.querySelectorAll('#patches button').length < {left}")
    page.load()
    page.expect("removed patches do not come back", page.cdp.eval("document.getElementById('patches-section').hidden"))


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--native", action="store_true")
    parser.add_argument("--shots")
    args = parser.parse_args(argv)
    chrome, env = cdp_check.find_chrome(), None if args.native else build_demo.find_env()
    if chrome is None or (env is None and not args.native):
        print("NOT RUN: " + ("no Chromium (set CHROME)" if chrome is None else "no emcc (set EMSDK, or use --native)"))
        return 2
    if args.shots:
        Path(args.shots).mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        site, lib = Path(tmp) / "site", None
        if args.native:
            lib = native_library(tmp)
            if lib is None:
                return 1
            site.mkdir()
            build_demo.copy_pages(site)
            (site / "solo.js").write_text(SHIM, encoding="utf-8")
        else:
            ok, err = build_demo.build(site, env)
            if not ok:
                print("build failed:\n" + err)
                return 1
        server = http.server.HTTPServer(("127.0.0.1", 0), handler(site, lib))
        threading.Thread(target=server.serve_forever, daemon=True).start()
        port = 9800 + os.getpid() % 500
        proc = subprocess.Popen([chrome, "--headless=new", "--no-sandbox", "--disable-gpu", f"--remote-debugging-port={port}",
                                 f"--user-data-dir={Path(tmp) / 'profile'}", "about:blank"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            targets = None
            for _ in range(100):
                try:
                    targets = json.load(urllib.request.urlopen(f"http://127.0.0.1:{port}/json", timeout=2))
                    break
                except OSError:
                    time.sleep(0.2)
            if not targets:
                print("NOT RUN: Chromium did not open its debugging port")
                return 2
            cdp = cdp_check.Cdp(next(t for t in targets if t["type"] == "page")["webSocketDebuggerUrl"])
            cdp.sock.settimeout(120)
            cdp.call("Page.enable")
            cdp.call("DOM.enable")
            page = Page(cdp, f"http://127.0.0.1:{server.server_port}/cards.html", args.shots)
            scenario(page, patches(tmp))
        finally:
            proc.terminate()
            try:
                proc.wait(timeout=10)
            except subprocess.TimeoutExpired:
                proc.kill()
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else f"all checks passed ({'native engine' if args.native else 'wasm engine'})")
    return 1 if page.failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
