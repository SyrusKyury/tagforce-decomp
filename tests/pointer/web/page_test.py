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
    "the console lies on the picture": ("ui/ui.css", ".win { flex: none;", ".win { position: absolute; bottom: 26px; left: 0; right: 0;"),
    "a new button of the console for each message": ("ui/core.js", "  if (!logButton.isConnected) box.append(logButton);", "  { const b = logButton.cloneNode(true); b.onclick = () => TF.console(); box.querySelectorAll('button').forEach((e) => e.remove()); box.append(b); }\n  if (!logButton.isConnected) { box.append(logButton); logButton.hidden = true; }"),
    "the switch of a menu asks again what it just changed": ("ui/core.js", "const on = !f.value; f.value = on; f.set && f.set(on);", "f.value = !f.value; f.set && f.set(f.value);"),
    "the arrows in a menu play the game": ("ui/core.js", "closest('dialog, #menubar, #statusbar,", "closest('dialog, #statusbar,"),
    "a finger that slides keeps its button": ("ui/features/29-buttons.js", "if (id !== fingers.get(e.pointerId))", "if (false)"),
    "unlocking does not ask": ("ui/features/48-unlock.js", "      ['Cancel'],\n", "      ['Cancel', () => Module._web_unlock_all()],\n"),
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

    def open(self, width, height, density=1, game=True, forget=True, full=True):
        """full: as in full screen, where the picture has the whole window."""
        self.cdp.call("Emulation.setDeviceMetricsOverride", width=width, height=height, deviceScaleFactor=density, mobile=False)
        self.cdp.call("Page.navigate", url="about:blank")
        cdp_check.wait_for(self.cdp, "location.href === 'about:blank'")
        self.cdp.call("Page.navigate", url=self.url)
        cdp_check.wait_for(self.cdp, "window.TF && !!TF.mouse && TF.features.some(f => f.id === 'mouse')")
        if forget:
            self.cdp.eval("localStorage.clear()")
        if full:
            self.cdp.eval("document.body.dataset.full = '1'")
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
    page.open(960, 544, game=False, forget=False)
    page.expect("the choice is kept", page.cdp.eval("TF.mouse.wanted"), False)
    page.cdp.eval(GAME)
    page.sent()
    page.cdp.eval("TF.mouse.set(true)")
    page.mouse("mouseMoved", 320, 200)
    sent = page.sent()
    page.expect("on again", [sent[0], sent[1][0]], [["enable", 1], "move"])
    page.expect("the switch is in a menu", page.cdp.eval("[...document.querySelectorAll('#menu-options .item')].filter(l => l.textContent.includes('Mouse')).map(l => l.getAttribute('role')).join()"), "menuitemcheckbox")


def check_window(page):
    """In the window: bars that are always there and never on the picture, menus, windows, the buttons on the screen."""
    ev = page.cdp.eval
    for width, height in ((1280, 760), (700, 900), (1700, 420)):
        page.open(width, height, full=False)
        ev("TF.console(true)")
        over = ev("(() => { const r = (id) => $(id).getBoundingClientRect(), v = r('view'); return [r('menubar').bottom <= v.top + .5, v.bottom <= r('console').top + .5, r('console').bottom <= r('statusbar').top + .5, Math.abs(v.width / v.height - 480 / 272) < .01, document.documentElement.scrollWidth <= innerWidth].join(); })()")
        page.expect(f"nothing covers the picture in {width}x{height}", over, "true,true,true,true,true")
    line = "[...document.querySelectorAll('#menu-view .item')].find(l => l.textContent.includes('Console'))"
    page.expect("View, Console opens the console and closes it", ev(f"(() => {{ TF.console(false); {line}.click(); const a = $('console').hidden; {line}.click(); return [a, $('console').hidden].join(); }})()"), "false,true")
    at = json.loads(ev("(() => { const r = $('facts').querySelector('button').getBoundingClientRect(); return JSON.stringify([r.left + 8, r.top + 8]); })()"))
    page.mouse("mousePressed", *at, "left", 1, clickCount=1)
    ev("TF.log('a message', 'err')")
    page.mouse("mouseReleased", *at, "left", 0, clickCount=1)
    page.expect("a message that comes during the click does not lose it", ev("$('console').hidden"), False)
    page.open(1280, 760, full=False)
    left, top, wide = json.loads(ev("(() => { const v = $('view').getBoundingClientRect(); return JSON.stringify([v.left, v.top, v.width]); })()"))
    page.mouse("mouseMoved", left + 240.5 * wide / 480, top + 136.5 * wide / 480)
    page.expect("the middle of the picture", picture(page.sent()), [[240, 136]])
    # the menus: one click opens, the others follow the pointer, a choice closes; their keys are not for the game
    spot = lambda name: json.loads(ev(f"(() => {{ const r = [...document.querySelectorAll('#menus > button')].find(b => b.textContent === '{name}').getBoundingClientRect(); return JSON.stringify([r.left + 5, r.top + 5]); }})()"))  # noqa: E731
    shown = lambda: ev("[...document.querySelectorAll('[popover]')].filter(p => p.matches(':popover-open')).map(p => p.id).join()")  # noqa: E731
    page.mouse("mouseMoved", *spot("Duel"))
    page.expect("only a click opens the first one", shown(), "")
    page.mouse("mousePressed", *spot("Game"), "left", 1, clickCount=1)
    page.mouse("mouseReleased", *spot("Game"), "left", 0, clickCount=1)
    page.expect("open", shown(), "menu-game")
    page.mouse("mouseMoved", *spot("Options"))
    page.expect("the open menu follows the pointer", shown(), "menu-options")
    words = ev("[...document.querySelectorAll('#menu-options .item')].map(b => b.querySelector('.mark').textContent + b.querySelector('.words').textContent).join('|')")
    page.expect("the speeds have names", words.startswith("●Normal|Fast|Faster|Extreme|"), True)
    before = ev("window.padNow")
    ev("[...document.querySelectorAll('#menu-options .item')][0].focus()")
    page.cdp.call("Input.dispatchKeyEvent", type="keyDown", key="ArrowDown", code="ArrowDown")
    page.cdp.call("Input.dispatchKeyEvent", type="keyUp", key="ArrowDown", code="ArrowDown")
    page.expect("the arrows move in the menu", ev("document.activeElement.textContent"), "Fast")
    page.expect("and not in the game", ev("window.padNow") == before, True)
    ev("document.activeElement.click()")
    page.expect("a choice closes the menu, the game has the keys", [shown(), ev("document.activeElement.id"), ev("TF.get('speed')")], ["", "view", "2"])
    cdp_check.wait_for(page.cdp, "[...document.querySelectorAll('#menu-options .item')].filter(b => b.querySelector('.mark').textContent === '●').map(b => b.querySelector('.words').textContent).join() === 'Fast'", 5)
    # unlocking asks first
    ev("window.asked = 0; Module._web_unlock_all = () => { asked++; }; Module._web_unlocked = () => 7; TF.features.find(f => f.id === 'unlock').run()")
    page.expect("a warning first", [ev("asked"), "no way back" in ev("document.querySelector('dialog').textContent"), ev("document.activeElement.textContent")], [0, True, "Cancel"])
    ev("[...document.querySelectorAll('dialog button')].find(b => b.textContent === 'Cancel').click()")
    page.expect("Cancel does nothing", [ev("asked"), ev("document.querySelector('dialog') === null")], [0, True])
    ev("TF.features.find(f => f.id === 'unlock').run(); [...document.querySelectorAll('dialog button')].find(b => b.textContent === 'Unlock').click()")
    page.expect("Unlock asks the game once", ev("asked"), 1)
    cdp_check.wait_for(page.cdp, "$('status').textContent.startsWith('7 cards unlocked')", 5)
    # a long work: the bar, and no way to close it by hand
    ev("window.work = TF.progress('Installing x'); work.set(1, 4, 'Card 1 of 4')")
    page.expect("the bar", ev("[document.querySelector('progress').value, document.querySelector('dialog').textContent.includes('25%'), document.querySelector('dialog button') === null].join()"), "0.25,true,true")
    ev("work.close()")
    page.expect("and gone", ev("document.querySelector('dialog') === null"), True)
    # the buttons on the screen
    ev("(() => { const f = TF.features.find(f => f.id === 'buttons'); f.value = true; f.set(true); })()")
    at = lambda name: json.loads(ev(f"(() => {{ const r = document.querySelector('.psp.{name}').getBoundingClientRect(); return JSON.stringify([r.left + r.width / 2, r.top + r.height / 2]); }})()"))  # noqa: E731
    page.mouse("mousePressed", *at("cross"), "left", 1, clickCount=1)
    page.expect("cross is down", ev("padNow"), 0x4000)
    page.mouse("mouseMoved", *at("circle"), "left", 1)
    page.expect("a finger that slides", ev("padNow"), 0x2000)
    page.mouse("mouseReleased", *at("circle"), "left", 0, clickCount=1)
    page.expect("and lets go", ev("padNow"), 0)
    page.expect("beside the picture", ev("(() => { const v = $('view').getBoundingClientRect(); return [...document.querySelectorAll('.psp')].every(b => { const r = b.getBoundingClientRect(); return r.right <= v.left + 1 || r.left >= v.right - 1; }); })()"), True)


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


CHECKS = (check_window, check_keys, check_positions, check_buttons, check_leaving, check_wheel, check_bars, check_switch)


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
