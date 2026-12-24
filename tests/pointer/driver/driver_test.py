#!/usr/bin/env python3
"""H04: the mouse steps of tools/wasm_drive.py on a page without the game, in a headless Chromium.

The page is a picture in an odd place that writes down the events it gets. The steps run through a small stand-in for Playwright's page,
and through Playwright itself when it is installed.

usage: driver_test.py      exit 0 all checks pass, 1 a check failed, 2 NOT RUN (no Chromium: set CHROME)"""
import json
import sys
import tempfile
from pathlib import Path
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[3]
sys.dont_write_bytecode = True
sys.path[:0] = [str(ROOT / "duel/release/browser-solo"), str(ROOT / "tools")]
import cdp_check  # noqa: E402
import wasm_drive  # noqa: E402

PAGE = """<!doctype html><style>body { margin: 0; } #view { position: absolute; left: 37px; top: 21px; width: 720px; height: 408px; }</style>
<div id="view"></div><script>
const seen = [], view = document.getElementById('view');
const at = (e) => { const r = view.getBoundingClientRect(); return [Math.floor((e.clientX - r.left) / r.width * 480), Math.floor((e.clientY - r.top) / r.height * 272)]; };
['mousemove', 'mousedown', 'mouseup'].forEach((n) => view.addEventListener(n, (e) => seen.push([n.slice(5), ...at(e), e.button])));
view.addEventListener('wheel', (e) => seen.push(['wheel', ...at(e), e.deltaY]));
addEventListener('keydown', (e) => seen.push(['key', e.code]));
</script>"""
ORDER = ["--keys", "KeyZ,Enter", "--mouse", "0,0;479,271,left;10,20,right", "--keys", "KeyX", "--mouse", "240,136,double;100,50,wheel-2;100,50,wheel+1"]
WANT = [["key", "KeyZ"], ["key", "Enter"], ["move", 0, 0, 0], ["move", 479, 271, 0], ["down", 479, 271, 0], ["up", 479, 271, 0],
        ["move", 10, 20, 0], ["down", 10, 20, 2], ["up", 10, 20, 2], ["key", "KeyX"],
        ["move", 240, 136, 0], ["down", 240, 136, 0], ["up", 240, 136, 0], ["down", 240, 136, 0], ["up", 240, 136, 0],
        ["move", 100, 50, 0], ["wheel", 100, 50, 200], ["wheel", 100, 50, -100]]


class Stand:
    """The few parts of Playwright's page that the driver uses, over the DevTools protocol."""

    def __init__(self, cdp):
        self.cdp, self.at, self.held = cdp, (0, 0), 0
        self.mouse = SimpleNamespace(move=self.move, down=lambda button: self.press(button, 1), up=lambda button: self.press(button, 0), wheel=self.wheel)
        self.keyboard = SimpleNamespace(press=self.key)

    def evaluate(self, js):
        return json.loads(self.cdp.eval(f"JSON.stringify({js})"))

    def event(self, kind, **more):
        self.cdp.call("Input.dispatchMouseEvent", type=kind, x=self.at[0], y=self.at[1], buttons=self.held, pointerType="mouse", **more)

    def move(self, x, y):
        self.at = (x, y)
        self.event("mouseMoved")

    def press(self, button, down):
        self.held = {"left": 1, "right": 2}[button] if down else 0
        self.event("mousePressed" if down else "mouseReleased", button=button, clickCount=1)

    def wheel(self, dx, dy):
        self.event("mouseWheel", deltaX=dx, deltaY=dy)

    def key(self, code):
        for kind in ("rawKeyDown", "keyUp"):
            self.cdp.call("Input.dispatchKeyEvent", type=kind, code=code)


def check(name, page, errors):
    page.evaluate("seen.splice(0).length")
    wasm_drive.play(page, wasm_drive.arguments(ORDER).steps, 0.05)
    # a wheel or a second press at the same place may come with a move of its own
    got = page.evaluate("seen")
    seen = [e for i, e in enumerate(got) if e[0] != "move" or not i or got[i - 1][1:3] != e[1:3]]
    if seen != WANT:
        errors.append(f"{name}: the page saw {seen}")


def parsing(errors):
    if wasm_drive.mouse_steps(" 1,2 ; 3,4,wheel-12;") != [(1, 2, "move", 0), (3, 4, "wheel", -12)]:
        errors.append("the text of --mouse is read wrong")
    for bad in ("480,0", "0,272", "1", "1,2,middle", "1,2,wheel", "1,2,wheel3", "1,2,wheel+0", "-1,2", "1,2,left,3", "1.5,2"):
        try:
            wasm_drive.mouse_steps(bad)
            errors.append(f"{bad!r} is accepted")
        except ValueError:
            pass
    if wasm_drive.arguments([]).steps or [k for k, _ in wasm_drive.arguments(ORDER).steps] != ["key"] * 2 + ["mouse"] * 3 + ["key"] + ["mouse"] * 3:
        errors.append("the order of --keys and --mouse is lost")


def main():
    errors = []
    parsing(errors)
    chrome = cdp_check.find_chrome()
    if errors:
        print("\n".join(errors))
        return 1
    if chrome is None:
        print("NOT RUN: Chromium is missing (set CHROME)")
        return 2
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        page = Path(tmp) / "page.html"
        page.write_text(PAGE, encoding="utf-8")
        with cdp_check.browser(chrome, tmp) as cdp:
            cdp.call("Page.enable")
            cdp.call("Emulation.setDeviceMetricsOverride", width=1100, height=700, deviceScaleFactor=1, mobile=False)
            cdp.call("Page.navigate", url=page.as_uri())
            cdp_check.wait_for(cdp, "typeof view === 'object' && !!view")
            check("DevTools", Stand(cdp), errors)
        try:
            from playwright.sync_api import sync_playwright
        except ImportError:
            print("Playwright is not installed: checked over the DevTools protocol only")
        else:
            with sync_playwright() as p:
                browser = p.chromium.launch(executable_path=chrome, args=["--no-sandbox"])
                real = browser.new_page()
                real.goto(page.as_uri())
                check("Playwright", real, errors)
                browser.close()
            print("checked with Playwright too")
    print("\n".join(errors) or "parsing, order and coordinates are right")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
