#!/usr/bin/env python3
"""Uses the mouse on the game's page (platform/web) in a headless Chromium. The game is a stand-in that writes down what the page sends:
the real one needs the disc, which the project never distributes.

usage: page_test.py      exit 0 all checks pass, 1 a check failed, 2 NOT RUN (no Chromium: set CHROME)"""
import http.server
import json
import shutil
import sys
import tempfile
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "duel/release/browser-solo"))
import cdp_check  # noqa: E402

GAME = """(() => {
  window.mouseLog = [];
  const note = (name) => (...a) => { mouseLog.push([name, ...a]); };
  window.Module = { _web_set_pad: (v) => { window.padNow = v; }, _web_pointer_move: note('move'), _web_pointer_button: note('button'), _web_pointer_wheel: note('wheel'),
    _web_pointer_leave: note('leave'), _web_pointer_enable: note('enable') };
  $('drop').hidden = true; TF.runtimeUp = true; setPhase('running'); TF.emit('running');
})()"""
MUTANTS = {
    "CSS pixels instead of the picture": ("ui/lib/mouse.js", "/ r.width * W", "* 1"),
    "a second button is missed": ("ui/lib/mouse.js", "mouse((e) => { at(e); buttons(e.buttons); }));\n  view.addEventListener('pointerdown'",
                                  "mouse((e) => { at(e); }));\n  view.addEventListener('pointerdown'"),
    "the browser's menu opens over the game": ("ui/lib/mouse.js", "'contextmenu', (e) => { if (on()) e.preventDefault(); }", "'contextmenu', () => {}"),
    "touchpad steps are lost": ("ui/lib/mouse.js", "rest -= steps;", "rest = 0;"),
    "the bars take the edge at once": ("ui/core.js", "REST_MS = 350", "REST_MS = 0"),
    "the bars open during a drag": ("ui/core.js", "if (!edge || e.buttons)", "if (!edge)"),
    "a key released in a text field stays down": ("ui/core.js", "  if (!down) {\n", "  if (!down && e.target instanceof HTMLInputElement) return;\n  if (!down) {\n"),
    "a key that got another button stays down": ("ui/core.js", "kb = [...held.values()].reduce((a, m) => a | m, 0);", "input.buttons.forEach((x) => { if (input.bind[x.id].key === e.code) kb &= ~x.mask; });"),
    "an axis that is always at one end": ("ui/core.js", "return rested.has(id) ? v : 0;", "return v;"),
    "a drag that leaves the picture never ends": ("ui/lib/mouse.js", "view.setPointerCapture(e.pointerId);", ""),
}


class Failed(Exception):
    """A check of the page failed."""


def site(folder):
    """The page as tools/wasm_build.py lays it out, without the game and the card tools."""
    shutil.copytree(ROOT / "platform/web/ui", folder / "ui")
    shutil.copy(ROOT / "platform/web/index.html", folder)
    ui = folder / "ui"
    scripts = [f"ui/{d}/{p.name}" for d in ("lib", "features") for p in sorted((ui / d).glob("*.js")) if "card" not in p.name]
    (ui / "manifest.json").write_text(json.dumps({"scripts": scripts}))


class Page:
    def __init__(self, cdp, url):
        self.cdp, self.url = cdp, url

    def open(self, width, height, density=1, game=True, forget=True):
        self.cdp.call("Emulation.setDeviceMetricsOverride", width=width, height=height, deviceScaleFactor=density, mobile=False)
        self.cdp.call("Page.navigate", url="about:blank")
        cdp_check.wait_for(self.cdp, "location.href === 'about:blank'")
        self.cdp.call("Page.navigate", url=self.url)
        cdp_check.wait_for(self.cdp, "window.TF && !!TF.mouse && TF.features.some(f => f.id === 'mouse')")
        if forget:
            self.cdp.eval("localStorage.clear()")
        self.mouse("mouseMoved", width / 2, height / 2)
        if game:
            self.cdp.eval(GAME)
            self.sent()

    def mouse(self, kind, x, y, button="none", buttons=0, **more):
        self.cdp.call("Input.dispatchMouseEvent", type=kind, x=x, y=y, button=button, buttons=buttons, pointerType="mouse", **more)

    def sent(self):
        """What the page sent since the last call."""
        return json.loads(self.cdp.eval("JSON.stringify(mouseLog.splice(0))"))

    def reveal(self):
        return self.cdp.eval("document.body.dataset.reveal || ''")

    def expect(self, what, got, want):
        if got != want:
            raise Failed(f"{what}: got {got}, want {want}")


def picture(moves):
    """Game pixels of the moves sent."""
    return [[m[1] * 480 // m[3], m[2] * 272 // m[4]] for m in moves if m[0] == "move"]


def check_positions(page):
    # as wide as the picture; bars above and below; bars at the sides; a dense display
    for width, height, density in ((960, 544, 1), (800, 1000, 1), (1600, 500, 1), (1000, 700, 1.5)):
        page.open(width, height, density)
        w = min(width, height * 480 / 272)
        h = w * 272 / 480
        left, top = (width - w) / 2, (height - h) / 2
        for gx, gy in ((0, 0), (100, 50), (240, 136), (479, 271)):
            page.mouse("mouseMoved", left + (gx + 0.5) * w / 480, top + (gy + 0.5) * h / 272)
        got = picture(page.sent())
        page.expect(f"positions in {width}x{height} at {density}", [abs(a - b) <= 1 for p, q in zip(got, ((0, 0), (100, 50), (240, 136), (479, 271)))
                                                                  for a, b in zip(p, q)], [True] * 8)


def check_buttons(page):
    page.open(960, 544)
    page.mouse("mousePressed", 200, 100, "left", 1, clickCount=1)
    page.mouse("mouseReleased", 200, 100, "left", 0, clickCount=1)
    sent = page.sent()
    page.expect("a click", [m for m in sent if m[0] != "move"], [["button", 1, 1], ["button", 1, 0]])
    page.expect("the position comes first", sent[0][0], "move")
    page.expect("where", picture(sent)[0], [100, 50])
    # the right button while the left one is down
    page.mouse("mousePressed", 200, 100, "left", 1, clickCount=1)
    page.mouse("mousePressed", 200, 100, "right", 3, clickCount=1)
    page.mouse("mouseReleased", 200, 100, "right", 1, clickCount=1)
    page.mouse("mouseReleased", 200, 100, "left", 0, clickCount=1)
    page.expect("two buttons", [m for m in page.sent() if m[0] != "move"], [["button", 1, 1], ["button", 2, 1], ["button", 2, 0], ["button", 1, 0]])
    page.cdp.eval("window.menu = null; addEventListener('contextmenu', (e) => { menu = e.defaultPrevented; })")
    page.mouse("mousePressed", 200, 100, "right", 2, clickCount=1)
    page.mouse("mouseReleased", 200, 100, "right", 0, clickCount=1)
    page.expect("the browser's menu stays closed", page.cdp.eval("menu"), True)
    page.expect("right", [m for m in page.sent() if m[0] != "move"], [["button", 2, 1], ["button", 2, 0]])
    page.expect("the keyboard still goes to the page", page.cdp.eval("document.activeElement.id"), "view")


def check_leaving(page):
    page.open(960, 800)               # the picture is 128..672
    page.mouse("mouseMoved", 300, 300)
    page.mouse("mousePressed", 300, 300, "left", 1, clickCount=1)
    page.sent()
    page.mouse("mouseMoved", 300, 60, "left", 1)
    page.mouse("mouseReleased", 300, 60, "left", 0, clickCount=1)
    sent = page.sent()
    page.expect("a drag that leaves the picture ends", [m for m in sent if m[0] == "button"], [["button", 1, 0]])
    page.expect("outside", sent[0][2] < 0, True)
    page.mouse("mouseMoved", 300, 300)
    page.sent()
    page.mouse("mouseMoved", 300, 60)
    page.expect("leaving", page.sent(), [["leave"]])
    page.mouse("mouseMoved", 300, 300)
    page.mouse("mousePressed", 300, 300, "left", 1, clickCount=1)
    page.sent()
    page.cdp.eval("dispatchEvent(new Event('blur'))")
    page.expect("losing the focus", page.sent(), [["leave"]])
    page.mouse("mouseReleased", 300, 300, "left", 0, clickCount=1)
    page.expect("no button after it", [m for m in page.sent() if m[0] == "button"], [])


def check_wheel(page):
    page.open(960, 544)

    def wheel(delta, **more):
        page.mouse("mouseWheel", 300, 300, deltaX=0, deltaY=delta, **more)
        return [m[1] for m in page.sent() if m[0] == "wheel"]
    page.expect("a step up", wheel(-100), [1])
    page.expect("two steps down", wheel(200), [-2])
    page.expect("parts of a step add up", [wheel(-40), wheel(-40), wheel(-40)], [[], [], [1]])
    page.expect("the other way starts at once", [wheel(-70), wheel(100)], [[], [-1]])


def check_bars(page):
    page.open(960, 544)
    page.expect("hidden at the start", page.reveal(), "")
    page.mouse("mouseMoved", 480, 30)
    time.sleep(0.6)
    page.expect("the top band belongs to the game", page.reveal(), "")
    page.mouse("mouseMoved", 480, 1)
    page.mouse("mousePressed", 480, 1, "left", 1, clickCount=1)
    page.mouse("mouseReleased", 480, 1, "left", 0, clickCount=1)
    page.expect("a click at the edge is for the game", [m for m in page.sent() if m[0] == "button"], [["button", 1, 1], ["button", 1, 0]])
    page.mouse("mouseMoved", 480, 200)
    page.mouse("mousePressed", 480, 200, "left", 1, clickCount=1)
    page.mouse("mouseMoved", 480, 1, "left", 1)
    time.sleep(0.6)
    page.expect("a drag to the edge", page.reveal(), "")
    page.mouse("mouseReleased", 480, 1, "left", 0, clickCount=1)
    page.mouse("mouseMoved", 480, 200)
    page.mouse("mouseMoved", 480, 1)
    page.expect("not at once", page.reveal(), "")
    cdp_check.wait_for(page.cdp, "document.body.dataset.reveal === 'top'", 5)
    page.mouse("mouseMoved", 480, 300)
    page.expect("gone when the pointer is off it", page.reveal(), "")
    page.mouse("mouseMoved", 480, 543)
    cdp_check.wait_for(page.cdp, "document.body.dataset.reveal === 'bottom'", 5)


def check_switch(page):
    page.open(960, 544, game=False)
    page.mouse("mouseMoved", 480, 200)   # before the game runs nothing is sent and nothing breaks
    page.cdp.eval("TF.mouse.set(false)")
    page.cdp.eval(GAME)
    page.expect("the game is told at the start", page.sent(), [["enable", 0]])
    page.mouse("mouseMoved", 300, 200)
    page.mouse("mousePressed", 300, 200, "left", 1, clickCount=1)
    page.mouse("mouseReleased", 300, 200, "left", 0, clickCount=1)
    page.mouse("mouseWheel", 300, 200, deltaX=0, deltaY=100)
    page.expect("off: nothing is sent", page.sent(), [])
    page.mouse("mouseMoved", 300, 30)
    page.expect("off: the bars as before", page.reveal(), "top")
    page.open(960, 544, game=False, forget=False)
    page.expect("the choice is kept", page.cdp.eval("TF.mouse.wanted"), False)
    page.cdp.eval(GAME)
    page.sent()
    page.cdp.eval("TF.mouse.set(true)")
    page.mouse("mouseMoved", 320, 200)
    sent = page.sent()
    page.expect("on again", [sent[0], sent[1][0]], [["enable", 1], "move"])
    page.expect("the switch is on the page", page.cdp.eval("[...document.querySelectorAll('#quick label')].some(l => l.textContent === 'Mouse')"), True)


def check_keys(page):
    page.open(960, 544)

    def key(kind, code, target="document.body", name=""):
        page.cdp.eval(f"{target}.dispatchEvent(new KeyboardEvent('{kind}', {{ code: '{code}', key: '{name}', bubbles: true, cancelable: true }}))")
        return page.cdp.eval("padNow")
    page.expect("two arrows, one released", [key("keydown", "ArrowUp"), key("keydown", "ArrowRight"), key("keyup", "ArrowUp"), key("keyup", "ArrowRight")],
                [0x10, 0x30, 0x20, 0])
    page.cdp.eval("window.field = document.body.appendChild(Object.assign(document.createElement('input'), { type: 'text' }))")
    page.expect("released in a text field", [key("keydown", "ArrowLeft"), key("keyup", "ArrowLeft", "field")], [0x80, 0])
    page.expect("typing is not for the game", key("keydown", "ArrowLeft", "field"), 0)
    key("keydown", "ArrowLeft")
    page.cdp.eval("TF.input.assign('up', 'key', 'ArrowLeft')")
    page.expect("the key got another button while it was down", key("keyup", "ArrowLeft"), 0)
    page.cdp.eval("TF.input.reset()")
    page.expect("macOS: no release while Command is down", [key("keydown", "ArrowUp"), key("keyup", "MetaLeft", name="Meta")], [0x10, 0])
    # a device with an axis at one end, then a stick that moves
    page.cdp.eval("window.axes = [-1, 0]; navigator.getGamepads = () => [{ index: 0, id: 'x', buttons: [], axes }]")
    time.sleep(0.2)
    page.expect("an axis that never rests", page.cdp.eval("padNow"), 0)
    page.cdp.eval("axes[0] = 0")
    time.sleep(0.2)
    page.cdp.eval("axes[0] = 1")
    cdp_check.wait_for(page.cdp, "padNow === 0x20", 5)
    page.cdp.eval("axes[0] = 0")
    cdp_check.wait_for(page.cdp, "padNow === 0", 5)


CHECKS = (check_keys, check_positions, check_buttons, check_leaving, check_wheel, check_bars, check_switch)


def run_checks(page, checks=CHECKS):
    """None, or the first check that failed."""
    for check in checks:
        try:
            check(page)
        except (Failed, AssertionError, TimeoutError, RuntimeError, IndexError) as error:
            return f"{check.__name__}: {error}"
        except SystemExit as error:
            return f"{check.__name__}: {error}"
    return None


def main():
    chrome = cdp_check.find_chrome()
    if chrome is None:
        print("NOT RUN: Chromium is missing (set CHROME)")
        return 2
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as temporary:
        folder = Path(temporary) / "site"
        folder.mkdir()
        site(folder)

        class Handler(http.server.SimpleHTTPRequestHandler):
            def __init__(self, *a):
                super().__init__(*a, directory=str(folder))

            def end_headers(self):
                self.send_header("Cross-Origin-Opener-Policy", "same-origin")
                self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
                self.send_header("Cache-Control", "no-store")
                super().end_headers()

            def log_message(self, *_a):
                pass
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with cdp_check.browser(chrome, temporary) as cdp:
                cdp.call("Page.enable")
                page = Page(cdp, f"http://127.0.0.1:{server.server_port}/index.html")
                failed = run_checks(page)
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
    sys.exit(cdp_check.run(main))
