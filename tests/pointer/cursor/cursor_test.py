#!/usr/bin/env python3
"""C01 to C05: the pointer images of the page, in a headless Chromium. The game is a stand-in that says what is under the pointer.

usage: cursor_test.py [--shot FILE.png]      exit 0 all checks pass, 1 a check failed, 2 NOT RUN (no Chromium: set CHROME)"""
import base64
import functools
import http.server
import json
import re
import struct
import sys
import tempfile
import threading
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.dont_write_bytecode = True
sys.path[:0] = [str(ROOT / "duel/release/browser-solo"), str(ROOT / "tests/pointer/web")]
import cdp_check  # noqa: E402
import page_test  # noqa: E402

STATES = ["normal", "busy", "clickable", "refused", "dragging"]
CURSORS = ROOT / "platform/web/ui/cursors"
MUTANTS = {
    "a file accepted by its name": ("ui/lib/cursor.js", "if (!h) throw", "if (!h && !/png$/.test(file.name)) throw"),
    "no limit of the side": ("ui/lib/cursor.js", " || h[1] > MAX_SIDE || h[2] > MAX_SIDE)", ")"),
    "no limit of the bytes": ("ui/lib/cursor.js", "if (file.size > MAX_BYTES)", "if (0)"),
    "a bad file replaces the pointer": ("ui/lib/cursor.js", "    if (file.size > MAX_BYTES)", "    now.set = 'none'; save(); await build();\n    if (file.size > MAX_BYTES)"),
    "the hot spot of the file, not of the picture": ("ui/lib/cursor.js", "Math.min(Math.floor(v * side), side - 1)", "Math.floor(v * 64)"),
    "the choice is forgotten": ("ui/lib/cursor.js", "      now = { ...now, set, size };\n      save();", "      now = { ...now, set, size };"),
    "the system arrow is lost": ("ui/lib/cursor.js", ": 'auto';\n    }\n    if", ": 'none';\n    }\n    if"),
    "one image for every state": ("ui/lib/cursor.js", "css[hint] || css[0]", "css[0]"),
    "a pointer over the pad": ("ui/lib/cursor.js", "hint < 0 ? 'none' : ", ""),
}


class Failed(Exception):
    pass


def need(ok, text):
    if not ok:
        raise Failed(text)


def png(width, height, rows=None):
    """A real PNG: a red square, or the given rows."""
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    raw = rows or b"".join(b"\0" + b"\xc8\x1e\x1e\xff" * width for _ in range(height))
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")


class Page(page_test.Page):
    hint = 0

    def start(self, forget=True):
        self.open(1100, 700, forget=forget)
        if forget:
            self.open(1100, 700, forget=False)
        self.promise("TF.cursor.ready")
        self.under(0)

    def promise(self, js):
        """The value of a promise, or 'rejected: reason'."""
        text = self.cdp.eval(f"(async () => {js})().then((v) => JSON.stringify(['ok', v === undefined ? null : v]), (e) => JSON.stringify(['rejected', e.message]))")
        need(text, f"no answer to {js[:80]}")
        return json.loads(text)

    def under(self, hint):
        self.cdp.eval(f"Module._web_pointer_hint = () => {hint}; window.drawn = 0; requestAnimationFrame(() => requestAnimationFrame(() => {{ drawn = 1; }})); 0")
        cdp_check.wait_for(self.cdp, "drawn === 1")
        return self.cdp.eval("getComputedStyle($('view')).cursor")

    def install(self, data, name="mine.png", hot=(0, 0), kind="image/png"):
        text = base64.b64encode(data).decode()
        return self.promise(f"(async () => TF.cursor.install(new File([Uint8Array.from(atob('{text}'), (c) => c.charCodeAt(0))], '{name}', {{ type: '{kind}' }}), {json.dumps(hot)}))()")


def hot(css):
    return [int(v) for v in re.search(r"\) (\d+) (\d+), auto$", css).groups()]


def sets(page):
    index = json.loads((CURSORS / "sets.json").read_text(encoding="utf-8"))
    need(len(index) >= 6 and len({s["id"] for s in index}) == len(index), "fewer than six sets")
    need(sorted(p.name for p in CURSORS.iterdir() if p.is_dir()) == sorted(s["id"] for s in index), "a set without an entry, or the reverse")
    for s in index:
        files = [CURSORS / s["id"] / f"{state}.png" for state in STATES]
        need(all(f.is_file() for f in files), f"{s['id']}: a state is missing")
        need(all(struct.unpack(">II", f.read_bytes()[16:24]) == (64, 64) for f in files), f"{s['id']}: not 64 x 64")
        need(len({f.read_bytes() for f in files}) == 5, f"{s['id']}: two states look the same")
        # seen on black and on white, and the point that clicks touches the drawing
        found = page.promise(f"""(async () => {{
          const i = await createImageBitmap(await (await fetch('ui/cursors/{s['id']}/normal.png')).blob());
          const c = document.createElement('canvas'); c.width = c.height = 64; const g = c.getContext('2d'); g.drawImage(i, 0, 0);
          const d = g.getImageData(0, 0, 64, 64).data; let dark = 0, light = 0, near = 0;
          for (let n = 0; n < 4096; n++) {{ const [r, gr, b, a] = d.subarray(n * 4, n * 4 + 4), l = r * .3 + gr * .59 + b * .11;
            if (a > 200) {{ dark += l < 90; light += l > 165; near += Math.hypot(n % 64 - {s['hot'][0]}, (n >> 6) - {s['hot'][1]}) < 4; }} }}
          return [dark, light, near];
        }})()""")
        need(found[0] == "ok" and found[1][0] > 60 and found[1][1] > 60 and found[1][2] > 0, f"{s['id']}: hard to see, or a hot spot beside the drawing {found}")
        answer = page.promise(f"TF.cursor.use('{s['id']}', 'medium')")
        need(answer[0] == "ok", f"{s['id']} cannot be used: {answer}")
        need(hot(page.under(0)) == [v // 2 for v in s["hot"]], f"{s['id']}: hot spot")


def states(page):
    looks = [page.under(h) for h in range(5)]
    need(len(set(looks)) == 5 and all("image-set" in v and " 1x" in v.replace("1dppx", " 1x") for v in looks), "the five states do not look different")
    need(page.under(-1) == "none", "the pointer shows while the pad is in use")
    need(page.under(0) == looks[0], "the pointer does not come back")
    page.cdp.eval("TF.mouse.set(false)")
    need(page.under(0) in ("auto", "default"), "the pointer image stays with the mouse off")
    page.cdp.eval("TF.mouse.set(true)")
    need(page.promise("TF.cursor.use('nothing')")[0] == "rejected" and page.promise("TF.cursor.use('blade', 'huge')")[0] == "rejected", "a pointer that does not exist")


def refused(page):
    page.promise("TF.cursor.use('blade', 'large')")
    before = page.under(0)
    good = png(40, 20)
    bad = {
        "svg": (b"<svg xmlns='http://www.w3.org/2000/svg' width='9' height='9'></svg>", "Only PNG"), "jpeg": (b"\xff\xd8\xff\xe0" + bytes(60), "Only PNG"),
        "empty": (b"", "Only PNG"), "too large": (good + bytes(1 << 20), "larger than 1 MB"), "too wide": (png(513, 4), "513 x 4"), "too high": (png(4, 600), "4 x 600"),
        "cut": (good[:50], "damaged"), "broken": (good[:45] + bytes(12) + good[57:], "damaged"), "fake webp": (b"RIFF\x40\0\0\0WEBPVP8X" + bytes(4) + bytes(4) + b"\x0f\0\0\x0f\0\0" + bytes(40), "damaged"),
    }
    for name, (data, reason) in bad.items():
        kind, text = page.install(data)
        need(kind == "rejected" and reason in (text or ""), f"{name}: {kind} {text}")
        need(page.under(0) == before and page.cdp.eval("TF.cursor.now.set") == "blade" and page.cdp.eval("String(TF.cursor.own)") == "null", f"{name}: the pointer changed")
    need(page.install(b"<svg/>", "mine.png")[0] == "rejected", "a type taken from the name")


def own(page):
    need(page.install(png(40, 20), "x.dat", (39, 10), "text/plain")[0] == "ok", "a good PNG is refused")
    # in the square picture the image is centred: x 39 of 40, y 10 + 10 of 40
    for size, side in (("small", 24), ("medium", 32), ("large", 48)):
        page.promise(f"TF.cursor.use('own', '{size}')")
        need(hot(page.under(0)) == [39 * side // 40, 20 * side // 40], f"the hot spot does not follow the size {size}: {hot(page.under(0))}")
    need(len({page.under(h) for h in range(5)}) == 5, "the states of the own image look the same")
    page.promise("TF.cursor.point(0.5, 2)")
    need(hot(page.under(0)) == [24, 47], "the point that clicks")
    webp = page.promise("(async () => { const c = document.createElement('canvas'); c.width = 30; c.height = 50; c.getContext('2d').fillRect(0, 0, 30, 50); return c.toDataURL('image/webp').split(',')[1]; })()")[1]
    need(page.install(base64.b64decode(webp), "x.webp")[0] == "ok", "a good WebP is refused")
    need(page.cdp.eval("performance.getEntriesByType('resource').every((r) => r.name.startsWith(location.origin) || r.name.startsWith('data:') || r.name.startsWith('blob:'))"), "something left the page")


def kept(page):
    """After a reload, and with damaged values in the storage."""
    page.promise("TF.cursor.use('crystal', 'small')")
    before = page.under(2)
    page.start(forget=False)
    need(page.under(2) == before, "the choice is lost after a reload")
    page.install(png(16, 16), hot=(8, 4))
    before = page.under(0)
    page.start(forget=False)
    need(page.under(0) == before and hot(before) == [12, 6], "the own image is lost after a reload")
    for value in ("nonsense", '{"set":"gone","size":"__proto__"}', '{"set":"own","hot":[7,"x"]}', "null"):
        page.cdp.eval(f"localStorage.setItem('tf.cursor', {json.dumps(value)}); 0")
        page.start(forget=False)
        need(json.loads(page.cdp.eval("JSON.stringify(TF.cursor.now)"))["set"] == "classic" and "image-set" in page.under(0), f"stored {value}")
    page.install(png(16, 16))
    page.promise("TF.cursor.remove()")
    need(page.cdp.eval("TF.cursor.now.set") == "classic" and page.cdp.eval("String(TF.cursor.own)") == "null" and page.promise("TF.cursor.use('own')")[0] == "rejected", "removing the own image")


def arrow(page):
    """When an image cannot be loaded."""
    page.cdp.eval("window.realFetch = fetch; window.fetch = () => Promise.reject(new Error('offline')); 0")
    page.promise("TF.cursor.use('blade')")
    need(page.under(2) in ("auto", "default"), "no system arrow when loading fails")
    need("POINTER_IMAGE" in page.cdp.eval("$('log').textContent"), "a failure without a message")
    page.cdp.eval("window.fetch = realFetch; 0")
    page.promise("TF.cursor.use('blade')")
    need("image-set" in page.under(2), "the pointer does not come back")


def panel(page):
    js = page.cdp.eval
    js("[...document.querySelectorAll('#menu-options .item')].find(b => b.textContent.includes('Pointer')).click(); 0")
    need(js("(() => { const r = document.querySelector('.pointers').closest('dialog').getBoundingClientRect(); return r.bottom <= innerHeight; })()"), "the end of the window with the pointers is out of the page")
    js("document.querySelector('.pointer[title=Glove]').click(); 0")
    cdp_check.wait_for(page.cdp, "TF.cursor.now.set === 'glove' && document.querySelector('.pointer[title=Glove]').getAttribute('aria-checked') === 'true'")
    js("(() => { const s = [...document.querySelectorAll('.row select')].find((x) => [...x.options].some((o) => o.value === 'large')); s.value = 'large'; s.onchange(); })()")
    cdp_check.wait_for(page.cdp, "TF.cursor.now.size === 'large'")
    page.install(png(32, 32))
    cdp_check.wait_for(page.cdp, "!!document.querySelector('.spot')")
    x, y, side = json.loads(js("(() => { const p = document.querySelector('.spot'); p.scrollIntoView({ block: 'center' }); const r = p.getBoundingClientRect(); return JSON.stringify([r.left, r.top, r.width]); })()"))
    page.mouse("mousePressed", x + side / 4, y + side / 2, "left", 1, clickCount=1)
    page.mouse("mouseReleased", x + side / 4, y + side / 2, "left", 0, clickCount=1)
    cdp_check.wait_for(page.cdp, "Math.abs(TF.cursor.now.hot[0] - .25) < .02 && Math.abs(TF.cursor.now.hot[1] - .5) < .02")


CHECKS = [sets, states, refused, own, kept, arrow, panel]


def run_checks(page, only_first=False):
    for check in CHECKS:
        try:
            page.start()
            check(page)
        except (Failed, AttributeError, RuntimeError, TimeoutError) as error:
            return f"FAILED {check.__name__}: {error}"
    return ""


def main(argv):
    chrome = cdp_check.find_chrome()
    if chrome is None:
        print("NOT RUN: Chromium is missing (set CHROME)")
        return 2
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as temporary:
        folder = Path(temporary) / "site"
        folder.mkdir()
        page_test.site(folder)

        class Quiet(http.server.SimpleHTTPRequestHandler):
            def end_headers(self):
                self.send_header("Cache-Control", "no-store")
                super().end_headers()

            def log_message(self, *_a):
                pass
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=str(folder)))
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with cdp_check.browser(chrome, temporary) as cdp:
                cdp.call("Page.enable")
                page = Page(cdp, f"http://127.0.0.1:{server.server_port}/index.html")
                failed = run_checks(page)
                if failed:
                    print(failed)
                    return 1
                if argv[:1] == ["--shot"]:
                    Path(argv[1]).write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot")["data"]))
                for name, (file, right, wrong) in MUTANTS.items():
                    path = folder / file
                    text = path.read_text(encoding="utf-8")
                    if text.count(right) != 1:
                        print(f"update the wrong version {name!r}: its text is not in {file} once")
                        return 1
                    path.write_text(text.replace(right, wrong), encoding="utf-8")
                    failed = run_checks(page)
                    path.write_text(text, encoding="utf-8")
                    if not failed:
                        print(f"the test accepts a wrong version: {name}")
                        return 1
        finally:
            server.shutdown()
    print(f"{len(CHECKS)} groups of checks passed, {len(MUTANTS)} wrong versions rejected")
    return 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
