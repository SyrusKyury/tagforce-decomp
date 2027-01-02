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
import importlib.util
import json
import re
import struct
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


GIF = bytes.fromhex("47494638396101000100800000ff8000000000 2c00000000010001000002024401003b".replace(" ", ""))


def editor(page, tmp):
    """An author without any file: makes a card, looks at it again, breaks it, repairs it, takes it away as a patch."""
    ev, wait = page.cdp.eval, lambda condition: cdp_check.wait_for(page.cdp, condition)
    typed = "(id, v) => { const e = document.getElementById(id); e.value = v; e.dispatchEvent(new Event('input', {bubbles: true})); e.dispatchEvent(new Event('change', {bubbles: true})); }"
    # A field that is not in use is behind an "Add ..." list or a button, which say what they add. Setting nothing takes a field out again.
    part = ("(i, p, v) => { const root = () => document.querySelectorAll('#e-scripts > li')[i], there = () => root().querySelector(`[data-part=\"${p}\"]`), send = (e) => e.dispatchEvent(new Event('change', {bubbles: true}));"
            "for (let n = 0; n < 8 && !there(); n++) {"
            "  const ways = [...root().querySelectorAll('[data-adds]')].flatMap(e => Object.entries(JSON.parse(e.dataset.adds)).flatMap(([k, parts]) => parts.map(x => [e, k, x])))"
            "    .filter(([, , x]) => p === x || p.startsWith(x + '.') || (x.endsWith('.add') && p.startsWith(x.slice(0, -3))) || (x.endsWith('.kind') && p.startsWith(x.slice(0, -4)))).sort((a, b) => b[2].length - a[2].length);"
            "  if (!ways.length) { throw new Error('nothing adds ' + p); }"
            "  const [e, k] = ways[0]; if (e.tagName === 'SELECT') { e.value = k; send(e); } else { e.click(); } }"
            "const e = there(); if ((v === '' || v === 'none') && /[.](kind|card)$/.test(p) && ![...e.options].some(o => o.value === v)) { e.closest('.clause, .criterion').querySelector(':scope > .drop').click(); return; }"
            "if (e.type === 'checkbox') { if (e.checked !== (v === 'true' || v === '1')) { e.checked = !e.checked; send(e); } } else { e.value = v; send(e); } }")

    def fill(field, value):
        ev(f"({typed})({json.dumps(field)}, {json.dumps(value)})")

    def choose(i, name, value):
        wrong = ev(f"(() => {{ try {{ ({part})({i}, {json.dumps(name)}, {json.dumps(str(value))}); }} catch (e) {{ return String(e); }} }})()")
        page.expect(f"{name} can be set", not wrong, wrong)

    def choose_way(name, value):
        """The same in the way of its own of a monster."""
        ways = part.replace("#e-scripts > li", "#e-summons > li")
        wrong = ev(f"(() => {{ try {{ ({ways})(0, {json.dumps(name)}, {json.dumps(str(value))}); }} catch (e) {{ return String(e); }} }})()")
        page.expect(f"{name} of its own way can be set", not wrong, wrong)

    def click(selector, text=None):
        ev(f"[...document.querySelectorAll({json.dumps(selector)})].find(e => {json.dumps(text)} === null || e.textContent === {json.dumps(text)}).click()")

    def preview(word):
        try:
            wait(f"document.getElementById('e-preview').textContent.includes({json.dumps(word)})")
            return True
        except RuntimeError:
            return False

    page.load()
    click("#new")
    page.expect("the editor replaces the rest of the page", ev("getComputedStyle(document.getElementById('home')).display") == "none")
    click("#e-form button[type=submit]")
    page.expect("a card without a name is not saved", "name" in wait("document.getElementById('e-message').textContent"))
    fill("e-name", "Volpe \"Rossa\"")
    fill("e-atk", "1750")
    fill("e-text", "Prima riga\nSeconda riga")
    click("#e-add")
    choose(0, "timing", "destroyed_battle")
    choose(0, "do.0.verb", "draw")
    choose(0, "do.0.n", 2)
    page.expect("the preview follows the fields and the engine accepts the card", preview("ATK 1750") and preview("Ready"), page.text("#e-preview"))
    fill("e-atk", "1755")
    page.expect("a wrong number is explained while typing", preview("atk: not a multiple of 10"), page.text("#e-preview"))
    fill("e-atk", "1750")
    picture = Path(tmp) / "disegno.gif"
    picture.write_bytes(GIF)
    root = page.cdp.call("DOM.getDocument")["root"]["nodeId"]
    page.cdp.call("DOM.setFileInputFiles", files=[str(picture)], nodeId=page.cdp.call("DOM.querySelector", nodeId=root, selector="#e-art")["nodeId"])
    page.expect("a picture of another format is converted", "PNG of 1 × 1" in wait("document.getElementById('e-art-note').textContent"))
    preview("Ready")
    page.shot("editor.png")
    page.shot("editor-phone.png", 390, 844)
    fill("e-text", "Una riga molto lunga. " * 40)
    preview("Una riga molto lunga")
    for width in (1280, 390):
        page.cdp.call("Emulation.setDeviceMetricsOverride", width=width, height=900, deviceScaleFactor=1, mobile=False)
        size = "JSON.stringify([document.documentElement.scrollWidth, document.querySelector('.side').getBoundingClientRect().right].map(Math.round))"
        before = json.loads(ev(size))
        click("#e-files summary")
        after = json.loads(ev(size))
        page.expect(f"the preview of card.toml does not move the page, {width} wide", after == before and max(after) <= width, f"{before} {after}")
        page.shot(f"editor-toml-{width}.png", width, 900)
        page.cdp.call("Emulation.setDeviceMetricsOverride", width=width, height=900, deviceScaleFactor=1, mobile=False)
        click("#e-files summary")
    page.cdp.call("Emulation.clearDeviceMetricsOverride")
    fill("e-text", "Prima riga\nSeconda riga")
    preview("Seconda riga")
    inked = "(() => { const c = document.querySelector('#e-preview .face'), g = c.getContext('2d'), at = (x, y) => [...g.getImageData(x * 3, y * 3, 1, 1).data].slice(0, 3); return JSON.stringify([c.width, c.height, at(8, 70), at(90, 22)]); })()"
    drawn = json.loads(ev(inked))
    page.expect("the preview is a whole card with the frame of its kind", drawn[:2] == [324, 462] and drawn[2][0] > drawn[2][1] > drawn[2][2]
                and ev("document.querySelector('#e-preview .face').getAttribute('aria-label')") == 'Volpe "Rossa", as a card', str(drawn))
    page.expect("types and attributes have the icons of the game", ev("[...document.querySelectorAll('#e-race option, #e-attribute option')].every(o => o.querySelector('.ico').style.backgroundImage)")
                and ev("document.querySelector('#e-race option').textContent") == "Aqua")
    fill("e-donor", "12")
    click("#e-form button[type=submit]")
    page.expect("a wrong number for the effect of a card of the game is explained and not saved", "No card of the game" in wait("document.getElementById('e-message').textContent") and not ev("document.getElementById('editor').hidden"))
    fill("e-donor", "4546")
    click("#e-form button[type=submit]")
    page.expect("the card is saved", wait("document.getElementById('message').textContent") == 'Volpe "Rossa" saved in My cards.', page.text("#message"))

    page.load()
    page.expect("it is there after a reload, with its picture", 'Volpe "Rossa"' in page.text("#cards") and wait("document.querySelectorAll('#cards .face[data-picture=shown]').length") == 1)
    result = page.duels(30)
    page.expect("it plays", result == "30 duels played, no script failed.", result)
    click("#cards [aria-label^='Edit ']")
    page.expect("the effect opens as choices again", ev("document.querySelector('[data-part=timing]').value + document.querySelector('[data-part=\"do.0.n\"]').value") == "destroyed_battle2")
    page.expect("the fields hold the saved card", ev("document.getElementById('e-id').value + document.getElementById('e-text').value") == "custom.volpe-rossaPrima riga\nSeconda riga")
    page.expect("the number of the game's card whose effect it uses comes back", "(4546)" in ev("document.getElementById('e-donor').value") and ev("document.getElementById('e-donor').value") != "(4546)")
    click("#e-scripts button", "Edit the script")
    ev("(() => { const a = document.querySelector('#e-scripts textarea'); a.value = a.value.replace('ctx:draw(', 'ctx:draw(('); a.dispatchEvent(new Event('input', {bubbles: true})); })()")
    page.expect("a mistake in the script names the line", preview("effect-e1.lua:6:"), page.text("#e-preview"))
    page.expect("and the line is marked in the script", ev("[...document.querySelectorAll('.lua-gutter .wrong')].map(e => e.textContent).join()") == "6")

    def press(name):
        code = {"Enter": 13, "Escape": 27, "Backspace": 8}[name]
        for kind in ("keyDown", "keyUp"):
            page.cdp.call("Input.dispatchKeyEvent", type=kind, key=name, code=name, windowsVirtualKeyCode=code)

    def write(text):
        for c in text:
            page.cdp.call("Input.insertText", text=c)

    offered = "[...document.querySelectorAll('.lua-pop:not([hidden]) .lua-list b')].map(e => e.textContent)"
    click("#e-tree [data-page=effects]")
    ev("(() => { const a = document.querySelector('#e-scripts textarea'); a.focus(); a.select(); })()")
    write("Effect.tri")
    page.expect("functions are suggested while typing, with their help", ev(offered) == ["trigger"] and "answers something that happened" in page.text(".lua-side"), str(ev(offered)))
    page.shot("editor-lua.png")
    press("Enter")
    page.expect("then the fields of the function", "resolve" in ev(offered) and "on" in ev(offered), str(ev(offered)))
    write("on")
    press("Enter")
    page.expect("then the values of the field", "destroyed" in ev(offered), str(ev(offered)))
    write("destr")
    press("Enter")
    page.expect("what is taken is in the script, colored", ev("document.querySelector('#e-scripts textarea').value") == 'Effect.trigger {\n    on = "destroyed",\n}'
                and ev("document.querySelector('.lua-paint').textContent.trim()") == ev("document.querySelector('#e-scripts textarea').value") and ev("document.querySelector('.lua-paint .t-string').textContent") == '"destroyed"',
                ev("document.querySelector('#e-scripts textarea').value"))
    box = json.loads(ev("(() => { document.querySelector('.lua').scrollIntoView({block: 'center'}); const r = document.querySelector('.lua-paint .t-known').getBoundingClientRect(); return JSON.stringify([r.x + 60, r.y + 8]); })()"))
    for shift in (0, 2):
        page.cdp.call("Input.dispatchMouseEvent", type="mouseMoved", x=box[0] + shift, y=box[1])
    page.expect("the pointer on a word explains it", "Effect.trigger" in wait("!document.querySelector('.lua-tip').hidden && document.querySelector('.lua-tip').textContent"))
    click("#e-cancel")
    page.expect("unsaved changes are not dropped at the first click", not ev("document.getElementById('editor').hidden"))
    click("#e-cancel")
    page.expect("the second click drops them", ev("document.getElementById('editor').hidden") and "Ready" in page.text("#cards"))

    click("#new")
    fill("e-name", "Lampo")
    fill("e-type", "trap")
    click("#e-add")
    choose(0, "timing", "on_attack")
    choose(0, "do.0.verb", "destroy")
    choose(0, "do.0.pick", "culprit")
    page.expect("a trap has the choices of a trap", preview("Ready") and ev("document.querySelector('.fields .monster').hidden"), page.text("#e-preview"))
    fill("e-type", "spell")
    page.expect("choices that no longer fit are replaced", preview("Spell") and preview("Ready") and ev("document.querySelector('[data-part=timing]').value") == "activate")
    fill("e-id", "custom.volpe-rossa")
    page.expect("an id already used is refused", preview("also claimed"), page.text("#e-preview"))
    fill("e-id", "custom.lampo")
    preview("Ready")
    click("#e-form button[type=submit]")
    wait("document.getElementById('cards').textContent.includes('Lampo')")

    def toml():
        time.sleep(0.4)                                                                   # the page waits for the author to stop typing
        return page.text("#e-toml")

    material = "(p, v) => { const e = document.querySelector(`#e-summons [data-part=${p}]`); e.value = v; e.dispatchEvent(new Event('change', {bubbles: true})); }"

    def tick_material(name, value, words):
        """Type and attribute of a material are boxes, behind a button until one is ticked."""
        box = f"document.querySelector('#e-summons [data-part=\"{name}.{value}\"]')"
        ev(f"{box} || [...document.querySelectorAll('#e-summons button')].find(e => e.textContent === '+ {words}').click()")
        ev(f"{box}.click()")

    def choose_material(name, value):
        ev(f"({material})({json.dumps(name)}, {json.dumps(value)})")

    click("#new")
    fill("e-name", "Bastione")
    for rule in ("not_destroyed_by_battle", "piercing"):
        click(f"[data-rule={rule}]")
    page.expect("rules are checkboxes and one script", preview("Ready") and "effect" in toml() and not ev("!!document.querySelector('#e-scripts li')"), toml() + page.text("#e-preview"))
    actions = "[...document.querySelectorAll('[data-part=\\\"do.0.verb\\\"] option')].map(o => o.value).join()"
    page.expect("an effect that holds has only what can hold", (click("#e-add"), choose(0, "timing", "always"), ev(actions))[2] == "perish,banish_instead,ritual_material,tributes,two_tributes,use_for,summon_if,more_summons,atk,def,swap_stats,battle_damage,attack_cost,level,attribute,race,name,rule,immune,atk_of_def,def_of_atk,damage_rule,draw_more,hand_limit,open_hand,disable,one_kind,forbid", ev(actions))

    def set_part(name, value):
        choose(0, name, value)

    for name, value in (("timing", "ignition"), ("if.kind", "count"), ("cost.kind", "discard"), ("do.0.verb", "destroy"), ("do.0.filter.attribute.dark", "true"),
                        ("do.0.filter.level_max", "4"), ("do.0.filter.archetype", "Elemental HERO"), ("cost.filter.card", "spell")):
        set_part(name, value)
    click("#e-scripts button", "Add an action")
    set_part("do.1.verb", "draw")
    sentence = lambda: page.text("#e-scripts .sentence")
    page.expect("an effect with a condition, a cost, a filter and two actions says what it does",
                preview("Ready") and all(w in sentence() for w in ("DARK", "Level 4 or lower", "Elemental Hero", "discard", "you draw 1 card")), sentence() + page.text("#e-preview"))
    click("#e-genres-suggest")
    ticked = ev("[...document.querySelectorAll('#e-genres input:checked')].map(e => e.dataset.genre).join()")
    page.expect("the filters of the deck editor are suggested from the effects", "destroy_monster" in ticked and "draw" in ticked and "filters = [" in toml(), ticked + " | " + toml())
    set_part("do.1.verb", "atk")
    set_part("do.1.until", "field")
    set_part("chance.kind", "die")
    set_part("chance.min", "5")
    page.expect("a die and a change that lasts", preview("Ready") and "roll a die, and on 5 or higher" in sentence() and "for as long as it stays on the field" in sentence(), sentence())
    for name, value in (("chance.kind", "none"), ("do.0.verb", "token"), ("do.0.count", "2"), ("do.0.race", "warrior"), ("do.1.verb", "forbid"), ("do.1.only", "did"),
                        ("do.1.forbid.special_summon", "true")):
        set_part(name, value)
    page.expect("Tokens, and what a player cannot do", preview("Ready") and all(w in sentence() for w in ("Special Summon 2 Tokens (Warrior/", "and if you do", "Special Summon this turn")), sentence())
    page.shot("editor-token.png", 1280, 2600)
    set_part("do.0.verb", "fusion")
    set_part("do.0.from.deck", "true")
    set_part("do.0.consume", "banish")
    set_part("do.0.filter.race.dragon", "true")
    click("#e-scripts .gets-add button", "+ ATK")
    page.expect("a Fusion Summon with materials of the Deck, for some monsters, and a bonus", preview("Ready") and all(w in sentence() for w in ("Dragon Fusion Monster", "or Deck", "banished", "gains 500 ATK")), sentence() + page.text("#e-preview"))
    page.shot("editor-fusion-effect.png", 1280, 3000)
    click('#e-scripts button[aria-label="Remove action 2"]')
    for name, value in (("do.0.verb", "token"), ("do.0.count", "2"), ("do.0.race", "fiend")):
        set_part(name, value)
    set_part("timing", "to_graveyard")
    for name, value in (("cause.by", "opponent"), ("cause.why.effect", "true"), ("cause.from.deck", "true"), ("cause.card.card", "trap"), ("do.0.verb", "destroy"), ("do.0.pick", "culprit"), ("do.0.later", "end_phase")):
        set_part(name, value)
    page.expect("where an event comes from, and the card that did it, later", preview("Ready") and all(w in sentence() for w in ("from the Deck, by an effect, by your opponent's Trap", "in the End Phase, destroy that card")), sentence() + page.text("#e-preview"))
    page.shot("editor-cause.png", 1280, 3000)
    set_part("timing", "another_destroyed")
    set_part("which.race.dragon", "true")
    page.expect("another card", preview("Ready") and "another Dragon" in sentence(), sentence())
    for name, value in (("timing", "ignition"), ("do.0.verb", "token"), ("do.0.count", "2"), ("do.0.race", "fiend")):
        set_part(name, value)
    set_part("one_of", "true")
    page.expect("one of the actions", preview("Ready") and "one of these" in sentence() and ev("!document.querySelector('[data-part$=only]')"), sentence())
    before = ev("document.getElementById('e-text').value")
    click("#e-scripts button", "Replace card text")
    page.expect("the sentence of the effect becomes the text of the card", ev("document.getElementById('e-text').value") == sentence().strip(), ev("document.getElementById('e-text').value"))
    click("#e-scripts button", "Add to card text")
    page.expect("and is not there twice", ev("document.getElementById('e-text').value.split('\\n').length") == 1 and "already" in page.text("#e-text-note"), page.text("#e-text-note"))
    fill("e-text", before)
    set_part("do.0.verb", "destroy")
    set_part("do.0.filter.named", "Dark Magician")
    page.expect("a card of the game is found by its name", ev("document.querySelector('[data-part=\"do.0.filter.named\"]').value") == "Dark Magician (4041)" and '"Dark Magician"' in sentence(), sentence())
    set_part("do.0.filter.named.1", "blue-eyes white dragon")
    page.expect("and a second one beside it", preview("Ready") and '"Dark Magician" or "Blue-Eyes White Dragon"' in sentence() and ev("!!document.querySelector('[data-part=\"do.0.filter.named.2\"]')"), sentence())
    set_part("do.0.filter.named", "")
    page.expect("taking the first away leaves the other", ev("document.querySelector('[data-part=\"do.0.filter.named\"]').value") == "Blue-Eyes White Dragon (4007)" and 'destroy 2 "Blue-Eyes White Dragon" your' in sentence(), sentence())
    set_part("do.0.filter.named", "")
    for name in ("light", "dark"):
        set_part(f"do.0.filter.attribute.{name}", "true")
    for name in ("dragon", "fiend"):
        set_part(f"do.0.filter.race.{name}", "true")
    set_part("do.0.filter.archetype", "ojama, Armed Dragon, Ojama, ")
    page.expect("several archetypes, attributes and types", preview("Ready") and all(w in sentence() for w in ("LIGHT or DARK", "Dragon or Fiend", '"Ojama" or "Armed Dragon"'))
                and ev("document.querySelector('[data-part=\"do.0.filter.archetype\"]').value") == "Ojama, Armed Dragon", sentence() + page.text("#e-preview"))
    page.shot("editor-several.png", 1280, 3000)
    set_part("do.0.filter.attribute.light", "false")
    set_part("do.0.filter.archetype", "ojama")
    page.expect("and one again", preview("Ready") and all(w not in sentence() for w in ("LIGHT", "Armed Dragon")) and "DARK" in sentence(), sentence())
    set_part("do.0.filter.archetype", "")
    set_part("do.0.verb", "go")
    page.expect("moving cards starts as a search", preview("Ready") and ev("document.querySelector('[data-part=\"do.0.to\"]').value") == "to_hand" and "your Deck" in sentence(), sentence())
    page.shot("editor-move.png", 1280, 3000)
    for to, word in (("send", "Graveyard"), ("banish", "banish"), ("to_deck", "Deck"), ("place", "Set"), ("summon", "Special Summon")):
        set_part("do.0.to", to)
        page.expect(f"from the Deck to another zone: {to}", preview("Ready") and word in sentence() and "your Deck" in sentence(), sentence() + page.text("#e-preview"))
    set_part("do.0.to", "to_hand")
    set_part("do.0.verb", "summon")
    set_part("do.0.ignore", "true")
    page.expect("a Special Summon can ignore the conditions", preview("Ready") and "ignoring its Summoning conditions" in sentence(), sentence())
    set_part("do.0.verb", "token")
    set_part("if.kind", "counters")
    set_part("timing", "any_summon")
    set_part("turn", "opponent")
    page.expect("counters, and a moment of the other player", preview("Ready") and "The opponent Summons it" in sentence() and "at least 1 Spell Counter" in sentence(), sentence())
    set_part("timing", "destroyed_effect")
    page.expect("the moments that only the game has", preview("Ready") and sentence().startswith("When it is destroyed by a card effect"), sentence())
    ev("document.querySelectorAll('#e-scripts details.filter').forEach(d => { d.open = true; })")
    page.shot("editor-effect.png", 1280, 2600)
    page.shot("editor-effect-phone.png", 390, 3600)
    ev("document.querySelector('#e-scripts .script-head [aria-label^=Remove]').click()")
    name_color = "(() => { const g = document.querySelector('#e-preview .face').getContext('2d'), d = g.getImageData(30, 30, 200, 30).data; let gold = 0; for (let i = 0; i < d.length; i += 4) { if (d[i] > 235 && d[i + 1] > 195 && d[i + 2] < 120) { gold++; } } return gold; })()"
    before = (preview("Ready"), ev(name_color))[1]
    page.expect("a card without a limit says nothing about copies", ev("document.getElementById('e-copies').value") == "3" and "copies" not in toml())
    fill("e-copies", "0")
    page.expect("a forbidden card says so in card.toml", "copies = 0" in toml() and preview("Ready"), toml())
    fill("e-copies", "1")
    fill("e-rarity", "ultra")
    page.expect("a new card is owned from the start and has a password made for it", re.search(r'^password = "\d{8}"$', toml(), re.M) is not None and "obtain" not in toml() and ev("document.getElementById('e-obtain-note').hidden"))
    page.expect("no limit of counters until one is given", "counters_max" not in toml())
    fill("e-counters", "3")
    page.expect("a limit of counters", "counters_max = 3" in toml() and preview("Ready"), toml())
    fill("e-counters", "0")
    page.expect("none at all is refused", preview("Cannot be played"), toml())
    fill("e-counters", "3")
    fill("e-obtain", "found")
    page.expect("a card to find says how it is found", 'obtain = "found"' in toml() and "Its password or a booster pack" in ev("document.getElementById('e-obtain-note').textContent"), toml())
    fill("e-password", "1234")
    page.expect("a short password is refused", preview("Cannot be played") and "password" in ev("document.getElementById('e-preview').textContent"), ev("document.getElementById('e-preview').textContent"))
    fill("e-password", "00000000")
    page.expect("eight zeros are refused", preview("Cannot be played"))
    fill("e-password", "00012345")
    page.expect("a password keeps its zeros", 'password = "00012345"' in toml() and preview("Ready"), toml())
    said = ev("""(async () => {
      const art = async (color) => { const c = document.createElement('canvas'); c.width = c.height = 60; const g = c.getContext('2d'); g.fillStyle = '#888'; g.fillRect(0, 0, 60, 60); g.fillStyle = color; g.fillRect(20, 20, 20, 20); return createImageBitmap(c); };
      const k = document.createElement('canvas'), card = { ...TFCards.get().cards[0].c, rarity: 'ghost' }, look = (kind) => TFFace.light(kind, null, null, k).querySelector('.light-relief'), out = [];
      for (const kind of ['ghost', 'ultimate', 'secret']) { const seen = []; for (const color of ['#000', '#fff']) { TFFace.draw(k, card, await art(color)); const e = look(kind); seen.push(e.style.backgroundImage + (e.querySelector('.light-lines') || e).style.mask); } out.push(seen[0] !== seen[1]); }
      return out.join(); })()""")
    page.expect("the relief of a Ghost and an Ultimate is that of the picture of now, and so is that of a Secret", said == "true,true,true", str(said))
    lit = ev("[...document.querySelectorAll('#e-preview .lit > .light.r-ultra > *')].map(e => e.className).join()")
    page.expect("the preview has the light of the rarity", lit == "light-name,light-foil", lit)
    page.expect("the rarity colors the name", 'rarity = "ultra"' in toml() and ev(name_color) > before + 100, f"{before} {ev(name_color)} {toml()}")
    page.shot("editor-rules.png")
    click("#e-form button[type=submit]")
    wait("document.getElementById('cards').textContent.includes('Bastione')")
    ev("[...document.querySelectorAll('#cards button')].find(b => b.getAttribute('aria-label') === 'Edit Bastione').click()")
    page.expect("rules, rarity and copies come back", ev("[...document.querySelectorAll('#e-rules input:checked')].map(e => e.dataset.rule).join() + document.getElementById('e-rarity').value + document.getElementById('e-copies').value") == "piercing,not_destroyed_by_battleultra1")
    page.expect("the limit of counters comes back", ev("document.getElementById('e-counters').value") == "3")
    page.expect("the password and how it is obtained come back", ev("document.getElementById('e-password').value + document.getElementById('e-obtain').value") == "00012345found")
    fill("e-type", "trap")
    page.expect("a Trap has only the rules of its activation", ev("[...document.querySelectorAll('#e-rules input')].map(e => e.dataset.rule).join()") == "from_hand,set_turn")
    click("#e-form button[type=submit]")
    wait("document.getElementById('editor').hidden")
    click("#new")
    fill("e-name", "Gemello")
    fill("e-password", "00012345")
    page.expect("a password of another card is named", preview("belongs to Bastione") and "belongs to Bastione" in ev("document.getElementById('e-preview').textContent"), ev("document.getElementById('e-preview').textContent"))
    click("#e-form button[type=submit]")
    wait("document.getElementById('e-message').textContent !== ''")
    page.expect("and the card is not saved", "belongs to Bastione" in ev("document.getElementById('e-message').textContent"), ev("document.getElementById('e-message').textContent"))
    fill("e-category", "token")
    page.expect("a Token has no password and is not found", "password" not in toml() and ev("document.getElementById('e-password-box').hidden && document.getElementById('e-obtain-box').hidden"), toml())
    click("#e-cancel")
    click("#e-cancel")
    ev("[...document.querySelectorAll('#cards button')].find(b => b.getAttribute('aria-label') === 'Edit Bastione').click()")
    click("#e-delete")
    click("#e-delete")
    wait("!document.getElementById('cards').textContent.includes('Bastione')")

    click("#new")
    fill("e-name", "Lama dei Guerrieri")
    fill("e-type", "spell")
    fill("e-subtype", "equip")
    click("#e-add")
    set_part("timing", "activate")
    page.expect("an Equip Spell says first who can have it", preview("Ready") and "equip this card to 1 face-up monster" in sentence().lower()
                and ev("[...document.querySelectorAll('[data-part=\"do.0.verb\"] option')].map(o => o.value).join()") == "attach" and not ev("!!document.querySelector('#e-scripts button[aria-label^=\"Remove action\"]')"), sentence() + page.text("#e-preview"))
    for name, value in (("do.0.side", "self"), ("do.0.filter.race.warrior", "true"), ("cost.kind", "life"), ("cost.n", "800")):
        set_part(name, value)
    click("#e-scripts button", "Add an action")
    page.expect("only some monsters, a cost, and another action", preview("Ready") and all(w in sentence() for w in ("pay 800 LP", "Warrior", "you draw 1 card")), sentence())
    page.shot("editor-equip.png", 1280, 2600)
    set_part("do.0.from", "graveyard")
    page.expect("or one of the Graveyard", preview("Ready") and "Special Summon 1 Warrior" in sentence() and "equip it with this card" in sentence(), sentence())
    set_part("timing", "equipped_destroys")
    set_part("which.race.dragon", "true")
    page.expect("the equipped monster destroys another", preview("Ready") and "the equipped monster destroys a Dragon" in sentence(), sentence())
    set_part("timing", "leaves_field")
    set_part("do.0.verb", "destroy")
    set_part("do.0.pick", "equipped")
    page.expect("it takes its monster along", preview("Ready") and "destroy the equipped monster" in sentence(), sentence())
    set_part("timing", "equipped")
    set_part("do.0.verb", "control")
    page.expect("control as long as the monster has it", preview("Ready") and "take control of the equipped monster" in sentence(), sentence())
    click("#e-cancel")
    click("#e-cancel")

    click("#new")
    fill("e-name", "Duellante")
    click("#e-add")
    for name, value in (("timing", "battled"), ("role", "attacker"), ("which.race.dragon", "true"), ("do.0.verb", "go"), ("do.0.to", "banish"), ("do.0.pick", "culprit")):
        set_part(name, value)
    no_icon = "[...document.querySelectorAll('#e-form option')].filter(o => !/^-?\\d+$/.test(o.value) && !(o.querySelector('.ico') || {style: {}}).style.backgroundImage).map(o => (o.closest('select').dataset.part || '') + '=' + o.value).join(' ')"
    page.expect("the part in a battle has icons", ev(no_icon) == "", ev(no_icon))
    page.expect("after a battle, with the monster it has battled", preview("Ready") and all(w in sentence() for w in ("has battled a Dragon Monster", "(it attacks)", "banish that monster")), sentence() + page.text("#e-preview"))
    for name, value in (("timing", "always"), ("do.0.verb", "atk"), ("do.0.n", "1000"), ("do.0.only", "foe"), ("do.0.only.role", "attacker"), ("do.0.only.filter.like.card", "each"), ("do.0.only.filter.like.atk", "higher")):
        set_part(name, value)
    page.expect("ATK for one battle: icons", ev(no_icon) == "", ev(no_icon))
    page.expect("ATK for one battle", preview("Ready") and all(w in sentence() for w in ("it attacks a Monster with a higher ATK", "during damage calculation only", "gains 1000 ATK")), sentence())
    page.shot("editor-battle.png", 1280, 3000)
    for name, value in (("do.0.only", ""), ("do.0.verb", "battle_damage"), ("do.0.whose", "takes"), ("do.0.change", "reflect")):
        set_part(name, value)
    page.expect("its battle damage: icons", ev(no_icon) == "", ev(no_icon))
    page.expect("its battle damage", preview("Ready") and "is taken by the other player instead" in sentence(), sentence())
    for name, value in (("do.0.verb", "attack_cost"), ("do.0.pay", "tribute")):
        set_part(name, value)
    page.expect("a cost to attack: icons", ev(no_icon) == "", ev(no_icon))
    page.expect("a cost to attack", preview("Ready") and "has to Tribute another monster" in sentence() and not ev("!!document.querySelector('[data-part=\"do.0.n\"]')"), sentence())
    for name, value in (("timing", "attacked"), ("do.0.verb", "retarget")):
        set_part(name, value)
    page.expect("another target for an attack: icons", ev(no_icon) == "", ev(no_icon))
    page.expect("another target for an attack", preview("Ready") and "the attack goes on against 1" in sentence(), sentence())
    click("#e-cancel")
    click("#e-cancel")

    click("#new")
    fill("e-name", "Custode")
    click("#e-add")
    for name, value in (("timing", "quick_activation"), ("turn", "both"), ("which.card", "spell"), ("aims", "yours"), ("aims.filter.race.dragon", "true"), ("do.0.verb", "negate")):
        set_part(name, value)
    page.expect("answers: icons", ev(no_icon) == "", ev(no_icon))
    page.expect("a monster that negates", preview("Ready") and "when a player activates a Spell that targets a Dragon card you control: negate that activation" in sentence(), sentence() + page.text("#e-preview"))
    page.shot("editor-answer.png", 1280, 3000)
    set_part("aims", "this")
    page.expect("only what targets this card", preview("Ready") and "that targets this card" in sentence() and not ev("!!document.querySelector('[data-part^=\"aims.filter\"]')"), sentence())
    for name, value in (("timing", "always"), ("do.0.verb", "forbid"), ("do.0.side", "both")):
        set_part(name, value)
    click("#e-cancel")
    click("#e-cancel")

    click("#new")
    fill("e-name", "Reggente")
    click("#e-add")
    for name, value in (("timing", "always"), ("do.0.verb", "forbid"), ("do.0.side", "both"), ("do.0.forbid.special_summon", "true"), ("do.0.forbid.attack", ""), ("do.0.filter.attribute.dark", "true"), ("do.0.except", "1")):
        set_part(name, value)
    page.expect("Special Summons of some monsters", preview("Ready") and "each player cannot Special Summon monsters, except" in sentence(), sentence() + page.text("#e-preview"))
    page.expect("F528: icons", ev(no_icon) == "", ev(no_icon))
    page.shot("editor-forbid.png", 1280, 3000)
    set_part("do.0.verb", "perish")
    page.expect("a card that cannot stay", preview("Ready") and "if there are at most 0 " in sentence() and "this card is destroyed" in sentence(), sentence())
    for name, value in (("timing", "end_phase"), ("waits", "graveyard"), ("do.0.verb", "pay"), ("do.0.n", "300")):
        set_part(name, value)
    page.expect("a phase from the Graveyard", preview("Ready") and "while this card is in your Graveyard" in sentence() and "you pay 300 LP" in sentence(), sentence())
    for name, value in (("timing", "draw_phase"), ("do.0.verb", "atk"), ("do.0.until", "next_turn")):
        set_part(name, value)
    page.expect("instead of the draw", preview("Ready") and "instead of your normal draw" in sentence().lower() and "until the end of the next turn" in sentence(), sentence())
    click("#e-cancel")
    click("#e-cancel")

    click("#new")
    fill("e-name", "Erede")
    fill("e-level", "7")
    click("#e-add")
    for name, value in (("timing", "always"), ("do.0.verb", "tributes"), ("do.0.n", "1"), ("do.0.fits.race.dragon", "true")):
        set_part(name, value)
    page.expect("other Tributes", preview("Ready") and "this card can be Normal Summoned with 1 Tribute (Dragon Monsters)" in sentence(), sentence() + page.text("#e-preview"))
    page.expect("F533: icons", ev(no_icon) == "", ev(no_icon))
    page.shot("editor-tributes.png", 1280, 3000)
    for name, value in (("do.0.verb", "atk"), ("do.0.of.card", "used"), ("do.0.of.stat", "base_atk")):
        set_part(name, value)
    page.expect("the ATK of the cards used", preview("Ready") and "original ATK of the cards used for its Summon" in sentence(), sentence())
    for name, value in (("timing", "standby"), ("if.kind", "used"), ("do.0.verb", "summon"), ("do.0.pick", "used")):
        set_part(name, value)
    page.expect("the cards used come back", preview("Ready") and "used for its Summon: Special Summon the cards used for its Summon" in sentence(), sentence())
    click("#e-cancel")
    click("#e-cancel")

    click("#new")
    fill("e-name", "Drago del Cielo")
    click("#e-unknown-atk")
    click("#e-unknown-def")
    page.expect("ATK and DEF ?", preview("no effect on the card itself says how much") and 'atk = "?"' in toml() and 'def = "?"' in toml() and "until an effect says" in page.text("#e-unknown"), toml() + page.text("#e-preview"))
    click("#e-unknown-rule")
    page.expect("the rule for the ?", preview("Ready") and "gains 1000 ATK for each card in your hand" in sentence() and "1000 DEF" in sentence() and "An effect says" in page.text("#e-unknown"), sentence() + page.text("#e-unknown"))
    page.shot("editor-unknown.png", 1280, 3000)
    click("#e-add")
    for name, value in (("timing", "ignition"), ("do.0.verb", "destroy"), ("do.0.filter.rank", "high_atk"), ("do.0.filter.was", "special"), ("do.0.filter.this_turn", "true"), ("do.0.number.kind", "cards")):
        choose(1, name, value)
    words = lambda: ev("[...document.querySelectorAll('#e-scripts .sentence')].pop().textContent")
    page.expect("the highest ATK, Special Summoned, as many as", preview("Ready") and all(w in words() for w in ("with the highest ATK", "Special Summoned this turn", "as many as")), words())
    page.expect("F540: icons", ev(no_icon) == "", ev(no_icon))
    for name, value in (("do.0.verb", "draw"), ("do.0.mode", "until"), ("do.0.n", "3")):
        choose(1, name, value)
    page.expect("draw until", preview("Ready") and "you draw until you have 3 cards" in words(), words())
    for name, value in (("do.0.verb", "atk"), ("do.0.of.card", "ahead")):
        choose(1, name, value)
    page.expect("the difference of the life points", preview("Ready") and "the LP you have more than your opponent" in words(), words())
    choose(1, "timing", "another_attacks")
    for name, value in (("aims", "any"), ("aims.filter.race.dragon", "true"), ("do.0.verb", "destroy"), ("do.0.pick", "other")):
        choose(1, name, value)
    page.expect("which monster is attacked, and that one", preview("Ready") and "the target is a Dragon" in words() and "destroy the other card" in words(), words())
    choose(1, "aims", "player")
    page.expect("a direct attack", preview("Ready") and ", directly" in words(), words())
    choose(1, "timing", "quick_activation")
    choose(1, "does.special_summon", "true")
    page.expect("only what Special Summons", preview("Ready") and "that Special Summons a monster" in words(), words())
    page.expect("F546: icons", ev(no_icon) == "", ev(no_icon))
    missing = ev("TFWriter.timings({ type: 'monster', abilities: ['effect', 'union'], ability: 'union' }).map(t => t.key).filter(k => k !== 'own_summon' && k !== 'equipped' && ![...[...document.querySelectorAll('[data-part=timing]')].pop().options].some(o => o.value === k)).join()")
    page.expect("every moment of a monster can be chosen", missing == "", missing)
    click("#e-cancel")
    click("#e-cancel")

    click("#new")
    fill("e-name", "Richiamo")
    fill("e-type", "trap")
    fill("e-subtype", "continuous")
    if not ev("document.querySelectorAll('#e-scripts > li').length"):
        click("#e-add")
    for name, value in (("timing", "activate"), ("do.0.verb", "summon"), ("do.0.from.graveyard", "true"), ("do.0.link", "destroy")):
        choose(0, name, value)
    page.expect("a monster linked to a Continuous Trap", preview("Ready") and "linked to this card: when it leaves the field, they are destroyed" in sentence(), sentence())
    click("#e-add")
    for name, value in (("timing", "always"), ("do.0.verb", "atk"), ("do.0.pick", "all"), ("do.0.filter.was", "linked")):
        choose(1, name, value)
    page.expect("and what holds for it", preview("Ready") and "linked to this card" in words(), words())
    choose(0, "do.0.verb", "become_monster")
    choose(0, "do.0.def", "2000")
    page.expect("a Trap Monster", preview("Ready") and "as a monster" in sentence() and "DEF 2000" in sentence(), sentence())
    page.expect("links have icons", ev(no_icon) == "", ev(no_icon))
    click("#e-cancel")
    click("#e-cancel")

    click("#new")
    fill("e-name", "Veggente")
    fill("e-type", "spell")
    if not ev("document.querySelectorAll('#e-scripts > li').length"):
        click("#e-add")
    for name, value in (("timing", "activate"), ("do.0.verb", "excavate"), ("do.0.n", "3")):
        choose(0, name, value)
    page.expect("the top cards are revealed", preview("Ready") and "reveal the top 3 cards of your Deck" in sentence(), sentence())
    choose(0, "do.0.filter.card", "monster")
    page.expect("until some fit", preview("Ready") and "until 3 Monsters are found" in sentence(), sentence())
    choose(0, "do.0.verb", "declare")
    choose(0, "do.0.what", "attribute")
    choose(0, "do.0.side", "opponent")
    page.expect("the opponent declares an attribute", preview("Ready") and "your opponent declares 1 attribute" in sentence(), sentence())
    page.expect("declarations have icons", ev(no_icon) == "", ev(no_icon))
    for name, value in (("do.0.verb", "counter"), ("do.0.counter", "venom"), ("do.0.pick", "choose"), ("if.kind", "counters"), ("if.counter", "fog")):
        choose(0, name, value)
    page.expect("counters with a name", preview("Ready") and "Venom Counter" in sentence() and "Fog Counter" in sentence(), sentence())
    choose(0, "do.0.filter.was", "counters")
    choose(0, "do.0.filter.counter", "any")
    page.expect("cards that have counters", preview("Ready") and sentence().count("counter") >= 1, sentence())
    choose(0, "cost.kind", "counters")
    choose(0, "cost.counter", "venom")
    page.expect("counters of the field are paid", preview("Ready") and "from the field" in sentence(), sentence())
    page.expect("counters have icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "cost.kind", "none")
    choose(0, "if.kind", "")
    for name, value in (("do.0.verb", "ritual"), ("do.0.from.deck", "true"), ("do.0.from.hand", "false"), ("do.0.from.monster", "false"), ("do.0.exact", "1"), ("do.0.fits.attribute.dark", "true"), ("do.0.where.graveyard", "true")):
        choose(0, name, value)
    page.expect("a Ritual Summon with cards of the Deck", preview("Ready") and "monsters of your Deck whose Levels equal its Level exactly" in sentence() and "Graveyard" in sentence() and "DARK" in sentence(), sentence())
    page.expect("Ritual Summons have icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "do.0.verb", "fusion")
    choose(0, "do.0.without_spell", "1")
    page.expect("a Fusion that no Spell of the game can make", preview("Ready") and "also one that cannot be Summoned with a Spell" in page.text("#e-scripts .sentence") and "any_fusion = true" in page.text("#e-scripts details pre"), page.text("#e-scripts .sentence"))
    choose(0, "do.0.without_spell", "0")
    choose(0, "do.0.from.banished", "true")
    choose(0, "do.0.consume", "deck")
    choose(0, "do.0.both", "true")
    page.expect("a Fusion Summon with banished cards and those of the opponent", preview("Ready") and "banished" in sentence() and "monsters of your opponent" in sentence(), sentence())
    choose(0, "do.0.verb", "lay")
    page.expect("monsters as Continuous Spells", preview("Ready") and "as Continuous Spells" in sentence(), sentence())
    fill("e-type", "trap")
    choose(0, "do.0.verb", "wear")
    page.expect("a Trap equips itself", preview("Ready") and "equip this card to 1 Monster" in sentence(), sentence())
    page.expect("equipment has icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "do.0.verb", "draw")
    for name, value in (("chance.kind", "coin"), ("chance.each", "each"), ("chance.coins", "2"), ("do.0.on.0", "false"), ("do.0.on.1", "false")):
        choose(0, name, value)
    page.expect("a result for each action", preview("Ready") and "toss a coin 2 times; on 2 heads you draw" in sentence(), sentence())
    choose(0, "chance.kind", "die")
    choose(0, "chance.each", "each")
    choose(0, "do.0.on.1", "false")
    choose(0, "do.0.on.6", "false")
    page.expect("or of a die", preview("Ready") and "roll a die; on 2, 3, 4 or 5 you draw" in sentence(), sentence())
    page.expect("results have icons", ev(no_icon) == "", ev(no_icon))
    fill("e-type", "monster")
    choose(0, "timing", "always")
    choose(0, "do.0.verb", "name")
    choose(0, "do.0.fits.named", "4041")
    choose(0, "do.0.where.field", "false")
    page.expect("the name of another card", preview("Ready") and "the name of this card is that of \"Dark Magician\" in the Graveyard" in sentence(), sentence())
    page.expect("names have icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "do.0.verb", "immune")
    choose(0, "do.0.against.side", "both")
    choose(0, "do.0.except", "1")
    page.expect("unaffected by all but some", preview("Ready") and "unaffected by the effects of all cards, except" in sentence() and "Divine" in sentence(), sentence())
    choose(0, "do.0.except", "")
    page.expect("or by some", preview("Ready") and "except" not in sentence(), sentence())
    page.expect("the immunity has icons", ev(no_icon) == "", ev(no_icon))
    page.shot("immune.png")
    choose(0, "do.0.verb", "name")
    there = ev("document.querySelectorAll('#e-scripts > li').length")
    fill("e-class", "gemini")
    page.expect("a Gemini has its second Normal Summon", preview("Ready") and "Normal Summon this card again; it becomes an Effect Monster" in page.text("#e-scripts"), page.text("#e-scripts") + page.text("#e-preview"))
    page.expect("a Gemini has icons", ev(no_icon) == "", ev(no_icon))
    fill("e-class", "flip")
    page.expect("a Flip monster has an effect for when it is flipped", preview("Ready") and "flipped face-up" in page.text("#e-scripts"), page.text("#e-scripts") + page.text("#e-preview"))
    page.expect("a Flip monster has icons", ev(no_icon) == "", ev(no_icon))
    fill("e-class", "")
    page.expect("its effect goes with the kind", preview("Ready") and ev("document.querySelectorAll('#e-scripts > li').length") == there, page.text("#e-scripts") + page.text("#e-preview"))
    choose(0, "timing", "summon")
    choose(0, "do.0.verb", "block")
    choose(0, "do.0.n", "2")
    choose(0, "do.0.zone", "spell_trap")
    page.expect("zones are closed", preview("Ready") and "2 free Spell & Trap Zones of your opponent cannot be used" in sentence(), sentence())
    choose(0, "do.0.verb", "destroy")
    choose(0, "do.0.filter.like.card", "column")
    page.expect("the column of the card", preview("Ready") and "in the column of this card" in sentence(), sentence())
    page.expect("zones have icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "timing", "always")
    choose(0, "do.0.verb", "one_kind")
    choose(0, "do.0.what", "attribute")
    page.expect("one attribute", preview("Ready") and "monsters of only 1 attribute" in sentence(), sentence())
    page.expect("one kind has icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "timing", "summon")
    choose(0, "do.0.verb", "copy")
    choose(0, "do.0.until", "field")
    page.expect("a copy", preview("Ready") and "takes the name and the effects of" in sentence() and "for as long as it stays on the field" in sentence(), sentence())
    page.expect("a copy has icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "do.0.verb", "throw")
    page.expect("only a throw", preview("Ready") and "toss a coin; nothing else" in sentence(), sentence())
    choose(0, "timing", "always")
    choose(0, "do.0.verb", "damage_rule")
    choose(0, "do.0.damage", "gained")
    choose(0, "do.0.change", "turn")
    page.expect("a gain is damage", preview("Ready") and "would gain are damage instead" in sentence(), sentence())
    page.expect("throws and gains have icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "do.0.verb", "use_for")
    page.expect("only for a Tribute Summon", preview("Ready") and "can only be Tributed for a Tribute Summon, and for nothing else" in sentence(), sentence())
    choose(0, "do.0.fits.race.dragon", "true")
    page.expect("of a Dragon", preview("Ready") and "for a Tribute Summon only of Dragon Monsters, and for nothing else" in sentence(), sentence())
    choose(0, "do.0.never", "1")
    page.expect("not of a Dragon", preview("Ready") and "cannot be Tributed for a Tribute Summon of Dragon Monsters" in sentence(), sentence())
    page.expect("uses have icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "timing", "summon")
    choose(0, "do.0.verb", "atk")
    choose(0, "timing", "ignition")
    choose(0, "do.0.per.kind", "cards")
    choose(0, "do.0.per.kind", "counters")
    page.expect("a bonus for each counter has no zones", preview("Ready") and "for each" in sentence() and "ounter" in sentence() and ev("!document.querySelector('[data-part=\"do.0.per.from.graveyard\"]')"), sentence())
    choose(0, "timing", "summon")
    choose(0, "do.0.verb", "give")
    choose(0, "do.0.until", "field")
    page.expect("monsters get an effect", preview("Ready") and "the effect this card gives for as long as it stays on the field" in sentence(), sentence())
    page.expect("giving has icons", ev(no_icon) == "", ev(no_icon))
    choose(0, "given", "1")
    choose(0, "timing", "destroys")
    page.expect("an effect for a monster", preview("Ready") and "For the monster it gives this to: When it destroys a monster by battle" in sentence(), sentence())
    choose(0, "given", "")
    page.expect("and for the card again", preview("Ready") and "For the monster it gives this to" not in sentence(), sentence())
    fill("e-type", "trap")
    choose(0, "timing", "activate")
    choose(0, "do.0.verb", "draw")
    ev("[...document.querySelectorAll('#e-scripts button')].find(e => e.textContent.trim() === 'Add an action').click()")
    choose(0, "do.1.verb", "go")
    choose(0, "do.1.only", "maybe")
    page.expect("an action the effect can do without", preview("Ready") and "if possible, " in sentence(), sentence())
    click("#e-cancel")
    click("#e-cancel")

    click("#new")
    fill("e-name", "Colosso")
    fill("e-level", "7")
    page.expect("the Tributes of a Normal Summon are explained", "with 2 Tributes (level 7)" in page.text("#e-summon-help"), page.text("#e-summon-help"))
    fill("e-summon", "own")
    way = lambda: page.text("#e-summons .sentence")
    page.expect("a way of its own is an effect with a cost", preview("Ready") and "normal = false" in toml() and 'special = "restricted"' in toml() and "banish 1 Monster from your Graveyard" in way(), page.text("#e-preview") + toml() + way())
    for name, value in (("cost.side", "self"), ("cost.from.graveyard", "false"), ("cost.from.spell_trap", "true"), ("cost.filter.card", "spell"), ("cost.filter.face", "up")):
        choose_way(name, value)
    page.expect("a face-up Spell can pay", preview("Ready") and "banish 1 face-up Spell from your Spell and Trap Zone" in way(), way())
    choose_way("cost.side", "opponent")
    choose_way("cost.to", "tribute")
    choose_way("cost.n", "2")
    choose_way("do.0.dest", "opponent")
    choose_way("do.0.alone", "true")
    page.expect("two monsters of the opponent, on his field", preview("Ready") and "to your opponent's field" in way() and "Tribute 2" in way() and "your opponent controls" in way() and "cannot Normal Summon" in way(), way())
    ev("[...document.querySelectorAll('#e-summons button')].find(e => e.textContent === 'Add another cost').click()")
    for name, value in (("costs.0.join", "or"), ("costs.0.kind", "move"), ("costs.0.from.hand", "true"), ("costs.0.filter.card", "")):
        choose_way(name, value)
    page.expect("or another cost", preview("Ready") and " or send 1 card from your hand to the Graveyard" in way(), way())
    page.expect("F552: icons", ev(no_icon) == "", ev(no_icon))
    page.shot("editor-own-way.png", 1280, 2600)
    fill("e-summon", "effect")
    fill("e-category", "fusion")
    tick_material("attribute", "fire", "Attribute")
    page.expect("an attribute of a material", preview("Ready") and ev("document.querySelector('#e-summons [data-part=\"attribute.fire\"]').checked"))
    choose_material("named", "custom.volpe-rossa")
    page.expect("a monster can be named as material", "(custom.volpe-rossa)" in ev("document.querySelector('#e-summons [data-part=named]').value")
                and not ev("!!document.querySelector('#e-summons [data-part^=attribute]')"))
    choose_material("named", "")
    tick_material("race", "beast", "Type")
    choose_material("named", "Nobody at all")
    page.expect("a name that no card has is not taken", ev("document.querySelector('#e-summons [data-part=named]').validity.customError") and "original" not in toml())
    choose_material("named", "blue-eyes white dragon")
    page.expect("a card of the game can be a material, by name or number", preview("Ready") and ev("document.querySelector('#e-summons [data-part=named]').value") == "Blue-Eyes White Dragon (4007)"
                and not ev("!!document.querySelector('#e-summons .material-row').querySelector('[data-part^=race]')"), page.text("#e-preview"))
    page.shot("editor-original.png")
    choose_material("named", "")
    tick_material("race", "beast", "Type")
    choose_material("archetype", "Sky  Lord")
    page.expect("an archetype nobody has is explained, the card stays good", preview("Ready") and "No card belongs to Sky Lord yet" in page.text("#e-summons"), page.text("#e-preview") + page.text("#e-summons"))

    def names():
        return ev("[...document.querySelectorAll('.combo [role=listbox]:not([hidden]) [role=option]')].map(o => o.querySelector('b').textContent + '/' + o.querySelector('span').textContent)")

    def type_in(where, value):
        ev(f"(() => {{ const e = document.querySelector({json.dumps(where)}); e.focus(); e.value = {json.dumps(value)}; e.setSelectionRange(e.value.length, e.value.length);"
           "e.dispatchEvent(new Event('input', {bubbles: true})); })()")

    def key(where, name):
        return ev(f"document.querySelector({json.dumps(where)}).dispatchEvent(new KeyboardEvent('keydown', {{key: {json.dumps(name)}, bubbles: true, cancelable: true}}))")

    own, material_field = "#e-archetypes", "#e-summons [data-part=archetype]"
    type_in(own, "sky")
    page.expect("what a material asks for is offered while typing", names() == ["Sky Lord/yours", "Sky/new"], names())
    type_in(own, "hero")
    page.expect("the game's archetypes are offered, and the new name", names() == ["Destiny Hero/the game's", "Elemental Hero/the game's", "Hero/new"], names())
    page.shot("editor-archetypes.png")
    key(own, "ArrowDown")
    key(own, "ArrowDown")
    page.expect("Enter takes the marked one and does not save", key(own, "Enter") is False and ev(f"document.querySelector('{own}').value") == "Elemental Hero, "
                and not names() and not ev("document.getElementById('editor').hidden"), ev(f"document.querySelector('{own}').value"))
    type_in(own, "Elemental Hero, elem")
    page.expect("one that is there already is not offered again", names() == ["Elem/new"], names())
    type_in(own, "Elemental Hero, Volpi d'Oro")
    page.expect("a new name can be taken as it is", names() == ["Volpi Doro/new"] and key(own, "Enter") is False and 'archetypes = ["elemental-hero", "volpi-doro"]' in toml(), toml())
    type_in(material_field, "vol")
    page.expect("the card's own are offered to a material", names() == ["Volpi Doro/yours", "Vol/new"], names())
    ev("document.querySelector('.combo [role=listbox]:not([hidden]) [role=option]').click()")
    page.expect("a click takes it", preview("Ready") and "No card belongs" not in page.text("#e-summons") and 'volpi-doro' in ev(f"document.querySelector('{material_field}').dataset.chosen"))
    type_in(material_field, "elemental hero")
    key(material_field, "Enter")
    page.expect("the game's cards are mentioned", preview("Ready") and "the ones it has" in page.text("#e-summons"), page.text("#e-summons"))
    type_in(material_field, "x")
    key(material_field, "Escape")
    page.expect("Escape closes the list", not names())
    choose_material("archetype", "Sky  Lord")
    fill("e-archetypes", "Sky Lord, sea")
    page.expect("the card's own archetype counts", preview("Ready") and 'archetypes = ["sky-lord", "sea"]' in toml() and "No card belongs" not in page.text("#e-summons"), page.text("#e-preview") + toml())
    page.shot("editor-summon.png")
    page.shot("editor-summon-phone.png", 390, 844)
    fill("e-category", "main")
    fill("e-summon", "own")
    preview("Ready")
    fill("e-summon", "effect")
    page.expect("without its own way the script goes away", "restricted" not in toml() and preview("Ready") and not ev("!!document.querySelector('#e-summons li')"), toml())
    fill("e-summon", "both")
    page.expect("or it is one way more", "[summon]" not in toml() and "Never" not in page.text("#e-summon-help"), toml())
    preview("Ready")
    click("#e-form button[type=submit]")
    wait("document.getElementById('cards').textContent.includes('Colosso')")
    click("#cards [aria-label^='Edit ']")
    page.expect("the way opens as choices again", ev("document.getElementById('e-name').value + document.getElementById('e-summon').value") == "Colossoboth"
                and ev("document.querySelectorAll('#e-summons [data-part=\"cost.kind\"]').length") == 1)
    fill("e-category", "fusion")
    ev("document.getElementById('e-contact').click()")
    page.expect("a Fusion Monster has its materials and may do without the Spell", preview("Ready") and page.text("#e-summons .script-head h4").count("\n") == 1, page.text("#e-summons h4") + page.text("#e-preview"))
    page.expect("by default effects can bring it back", not ev("document.getElementById('e-exclusive').checked") and "[summon]" not in toml() and "bring it back" in page.text("#e-summon-help"), toml())
    ev("document.getElementById('e-exclusive').click()")
    page.expect("it can be one that is only Fusion Summoned", preview("Ready") and 'special = "exclusive"' in toml() and "never Special Summon" in page.text("#e-summon-help") and "Its own way" in page.text("#e-summon-help"), toml() + page.text("#e-summon-help"))
    page.shot("editor-fusion.png")
    page.shot("editor-fusion-phone.png", 390, 844)
    sub = "document.querySelector('#e-summons [data-part=\"substitutes\"]')"
    said = "[...document.querySelectorAll('#e-summons .help')].map((e) => e.textContent).join(' ')"
    page.expect("a new Fusion Monster takes the game's substitutes", ev(f"{sub} !== null && {sub}.checked"), ev(said))
    ev(f"{sub}.click()")
    page.expect("without the choice only the materials themselves", ev(f"{sub} !== null && !{sub}.checked") and "Only with the materials above" in ev(said), ev(said))
    ev(f"{sub}.click()")
    page.expect("a material can be replaced by one of the game's substitutes", ev(f"{sub}.checked") and preview("Ready") and ("no effect yet" in ev(said) or "At most one" in ev(said)), ev(said) + page.text("#e-preview"))
    ev(f"{sub}.click()")
    fill("e-category", "main")
    page.expect("the rule leaves with the kind of card", "exclusive" not in toml() and ev("document.getElementById('e-exclusive-box').hidden"), toml())
    fill("e-category", "fusion")
    page.expect("and is there again", 'special = "exclusive"' in toml(), toml())
    preview("Ready")
    click("#e-form button[type=submit]")
    wait("document.getElementById('editor').hidden")
    ev("[...document.querySelectorAll('#cards button')].find(b => b.getAttribute('aria-label') === 'Edit Colosso').click()")
    page.expect("the rule comes back from the file", ev("document.getElementById('e-exclusive').checked && !document.getElementById('e-exclusive-box').hidden") and 'special = "exclusive"' in toml())
    ev("document.getElementById('e-exclusive').click()")
    page.expect("and can be taken away", "[summon]" not in toml(), toml())
    fill("e-category", "ritual")
    page.expect("a Ritual Monster needs none", preview("Ready") and not ev("!!document.querySelector('#e-summons li')") and "Ritual Spell" in page.text("#e-summon-help"))
    click("#e-delete")
    click("#e-delete")
    wait("!document.getElementById('cards').textContent.includes('Colosso')")

    click("#new")
    fill("e-name", "Batuffolo")
    fill("e-category", "token")
    page.expect("a Token of its own", preview("A Token: an effect puts it on the field") and "token = true" in toml()
                and ev("['e-summon-help', 'e-genres'].every(id => document.getElementById(id).offsetParent === null) && !document.getElementById('e-token-note').hidden"), toml())
    click("#e-add")
    page.expect("only moments on the field", ev("[...document.querySelectorAll('#e-scripts [data-part=timing] option')].every(o => o.value.startsWith('another_') || !/graveyard|hand|drawn|banished/.test(o.value))"))
    page.shot("editor-own-token.png", 1280, 1600)
    ev("document.querySelector('#e-scripts li .remove').click()")
    click("#e-form button[type=submit]")
    wait("document.getElementById('cards').textContent.includes('Batuffolo')")
    click("#new")
    fill("e-name", "Pastore")
    click("#e-add")
    choose(0, "do.0.verb", "token")
    choose(0, "do.0.count", "2")
    choose(0, "do.0.token", "custom.batuffolo")
    page.expect("an action takes it, and asks for no values", preview("Ready") and 'Special Summon 2 "Batuffolo" Tokens' in page.text("#e-scripts")
                and ev("document.querySelector('#e-scripts [data-part=\"do.0.level\"]')") is None, page.text("#e-scripts"))
    choose(0, "do.0.token", "#5368")
    page.expect("a Token of the game", preview("Ready") and "Special Summon 2 Kuriboh Tokens" in page.text("#e-scripts") and ev("document.querySelector('#e-scripts [data-part=\"do.0.level\"]')") is None)
    page.shot("editor-use-token.png", 1280, 1600)
    choose(0, "timing", "end_phase")
    choose(0, "do.0.verb", "nothing")
    said = "document.querySelector('#e-scripts .sentence').textContent"
    page.expect("an effect can be only its cost", preview("Ready") and ev(said) == "In the End Phase: discard 1 card.", ev(said))
    ev("document.querySelector('#e-scripts details.filter').open = true")
    page.expect("the filters of the deck editor and the rules have an icon each", ev("[...document.querySelectorAll('#e-genres .check, #e-rules .check')].every(e => e.querySelector('.ico').style.backgroundImage)"))
    bare = "[...document.querySelectorAll('#e-form option')].filter(o => !/^-?\\d+$/.test(o.value) && !(o.querySelector('.ico') || {style: {}}).style.backgroundImage).map(o => o.closest('select').id + (o.closest('select').dataset.part || '') + '=' + o.value).join(' ')"
    for verb in ("token", "atk", "go", "forbid", "summon", "level", "rule", "life", "choose", "damage_rule", "win"):
        choose(0, "do.0.verb", verb)
        page.expect(f"every choice has an icon: {verb}", ev(bare) == "", ev(bare))
    choose(0, "do.0.verb", "destroy")
    choose(0, "do.0.count", "-3")
    page.expect("up to three cards", preview("Ready") and "destroy up to 3 " in ev(said) and ev("document.querySelector('#e-scripts [data-part=\"do.0.add\"] option[value=no_target]') !== null"), ev(said))
    page.shot("editor-up-to.png", 1280, 1600)
    choose(0, "do.0.count", "1")
    ev("document.querySelectorAll('#e-scripts details').forEach(d => { d.open = true; })")
    click("#e-scripts button", "Add another cost")
    choose(0, "costs.0.join", "or")
    choose(0, "costs.0.kind", "send_self")
    choose(0, "if.kind", "did")
    choose(0, "if.what", "destroyed_monster")
    ev("document.querySelectorAll('#e-scripts details').forEach(d => { d.open = true; })")
    click("#e-scripts button", "Add another condition")
    choose(0, "ifs.0.who", "opponent")
    choose(0, "ifs.0.what", "special_summoned")
    page.expect("two conditions, and one cost or another", preview("Ready") and "if this card destroyed a monster by battle this turn and a card of your opponent was Special Summoned this turn" in ev(said)
                and "discard 1 card or send this card to the Graveyard" in ev(said), ev(said))
    page.expect("those choices have icons", ev(bare) == "", ev(bare))
    page.shot("editor-conditions.png", 1280, 2600)
    for kind in ("compare", "phase", "life", ""):
        choose(0, "ifs.0.kind", kind)
        page.expect(f"every condition has an icon: {kind}", ev(bare) == "", ev(bare))
    choose(0, "costs.0.kind", "none")
    choose(0, "if.kind", "")
    page.expect("taken out again", preview("Ready") and " if " not in ev(said) and " or " not in ev(said), ev(said))
    choose(0, "timing", "always")
    choose(0, "do.0.verb", "atk")
    choose(0, "do.0.n", "500")
    choose(0, "if.kind", "did")
    choose(0, "if.what", "special_summoned")
    choose(0, "if.cause.card.named", "Dark Magician")
    page.expect("stronger if a certain card has Summoned it", preview("Ready") and ev(said) == 'As long as it is face-up, if this card was Special Summoned (by a "Dark Magician"): this card gains 500 ATK.'
                and ev("document.querySelector('#e-scripts [data-part=\"if.when\"]').value") == "summoned", ev(said))
    choose(0, "if.cause.used.race.dragon", "true")
    choose(0, "if.cause.by", "this")
    page.expect("those choices have icons too", ev(bare) == "", ev(bare))
    page.shot("editor-remembers.png", 1280, 2600)
    click("#e-add")
    ev("document.querySelector('#e-scripts .fold').click()")
    page.expect("an effect folds into its sentence", ev("document.querySelectorAll('#e-scripts > li')[0].querySelector('.sentence') !== null && !document.querySelectorAll('#e-scripts > li')[0].querySelector('select')"))
    ev("document.querySelector('#e-scripts .fold').click()")
    ev("document.querySelectorAll('#e-scripts > li')[1].querySelector('.script-head .ghost:last-child').click()")
    choose(0, "if.kind", "")
    choose(0, "timing", "end_phase")
    choose(0, "do.0.verb", "destroy")
    choose(0, "do.0.pick", "choose")
    choose(0, "do.0.side", "opponent")
    choose(0, "cost.kind", "discard")
    ev("document.getElementById('e-names').open = true")
    for i, name in enumerate(("Armed Dragon LV7", "Dark Magician")):
        ev(f"(() => {{ const e = document.querySelector('[data-part=\"names.{i}\"]'); e.value = '{name}'; e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")
    page.expect("the cards its text names", preview("Ready") and 'names = ["6107", "' in toml() and "Armed Dragon LV7, Dark Magician" in page.text("#e-names-now"), toml())
    choose(0, "do.0.filter.like.card", "self")
    choose(0, "do.0.filter.like.named", "by")
    page.expect("cards this one names", "named in the text of this card" in ev(said), ev(said))
    choose(0, "do.0.filter.like.named", "")
    choose(0, "do.0.filter.like.atk", "lower")
    page.expect("cards compared with this one", preview("Ready") and "with a lower ATK than this card" in ev(said), ev(said))
    page.expect("the choices of the comparison have icons", ev(bare) == "", ev(bare))
    page.shot("editor-compared.png", 1280, 3000)
    choose(0, "do.0.filter.like.card", "")
    choose(0, "do.0.no_target", "1")
    click("#e-scripts button", "Add an action")
    choose(0, "do.1.verb", "damage")
    choose(0, "do.1.of.card", "chosen")
    page.expect("an amount from the card chosen before", preview("Ready") and "(without targeting), then inflict damage to your opponent equal to the ATK of the chosen cards" in ev(said), ev(said))
    click("#e-scripts button", "Add an action")
    choose(0, "do.2.only", "!chosen")
    choose(0, "do.2.only.filter.attribute.dark", "true")
    page.expect("only if the chosen card is not", preview("Ready") and "if the chosen card is not a DARK card, you draw 1 card" in ev(said), ev(said))
    page.expect("those choices have icons too", ev(bare) == "", ev(bare))
    page.shot("editor-amount.png", 1280, 2600)
    choose(0, "do.0.verb", "nothing")
    ev("document.querySelector('#e-scripts details.filter').open = true")
    code = "[...document.querySelectorAll('#e-scripts details pre')].pop().textContent"
    page.expect("the effect is there as Lua", 'when = "end_phase"' in ev(code) and "cost = { discard = 1 }" in ev(code) and "Action.nothing {}" in ev(code), ev(code))
    ev("[...document.querySelectorAll('#e-scripts details')].pop().open = true")
    page.shot("editor-lua.png", 1280, 2600)
    click("#e-scripts button", "Edit the script")
    changed = "(() => { const a = document.querySelector('#e-scripts textarea'); a.value = a.value.replace(/^.*\\n/, '').replace('discard = 1', 'discard = %s'); a.dispatchEvent(new Event('input', {bubbles: true})); })()"
    ev(changed % 2)
    page.expect("the same Lua changed by hand is as good", preview("Ready"))
    ev("(() => { const a = document.querySelector('#e-scripts textarea'); a.value = a.value.replace('end_phase', 'end_fase'); a.dispatchEvent(new Event('input', {bubbles: true})); })()")
    page.expect("and a mistake in it is explained", preview("bad when"), page.text("#e-preview"))
    ev("document.querySelector('#e-scripts li .script-head button:last-child').click()")
    click("#e-add")
    choose(0, "timing", "end_phase")
    choose(0, "do.0.verb", "nothing")
    page.shot("editor-only-cost.png", 1280, 2600)
    click("#e-clear")
    page.expect("Clear asks once", "again" in page.text("#e-message") and ev("document.getElementById('e-name').value") == "Pastore")
    click("#e-clear")
    page.expect("and empties every field", ev("[...document.querySelectorAll('#e-name, #e-text, #e-archetypes, #e-donor')].every(e => e.value === '') && !document.querySelector('#e-scripts li')"
                " && document.getElementById('h-editor').textContent === 'New card'"))
    click("#e-cancel")
    click("#e-cancel")
    ev("[...document.querySelectorAll('#cards article')].find(a => a.textContent.includes('Batuffolo')).querySelector('button').click()")
    page.expect("the Token opens again as one", ev("document.getElementById('e-category').value") == "token")
    click("#e-clear")
    page.expect("a saved card keeps its id", ev("document.getElementById('e-id').value + document.getElementById('e-name').value + document.getElementById('e-category').value") == "custom.batuffolomain")
    click("#e-cancel")
    click("#e-cancel")
    page.expect("and is not changed until it is saved", "Batuffolo" in page.text("#cards"))
    ev("[...document.querySelectorAll('#cards article')].find(a => a.textContent.includes('Batuffolo')).querySelector('button').click()")
    click("#e-delete")
    click("#e-delete")
    wait("!document.getElementById('cards').textContent.includes('Batuffolo')")

    page.cdp.call("Browser.setDownloadBehavior", behavior="allow", downloadPath=str(tmp))
    click("#patches button", "Download")
    out = Path(tmp) / "My cards.zip"
    for _ in range(50):
        if out.exists() and out.stat().st_size:
            break
        time.sleep(0.1)
    with zipfile.ZipFile(out) as z:
        names = sorted(z.namelist())
        page.expect("the patch is a normal zip of card folders", z.testzip() is None and names == ["lampo/card.toml", "lampo/effect-e1.lua",
                    "volpe-rossa/artwork.png", "volpe-rossa/card.toml", "volpe-rossa/effect-e1.lua", "volpe-rossa/original-effect.txt"], str(names))
    page.shot("editor-cards.png")
    click("#patches button", "Remove")
    wait("document.querySelectorAll('#patches li').length === 0")
    message = page.pick(out)
    page.expect("the downloaded patch can be imported", message == "My cards added: 2 cards.", message)
    click("#cards [aria-label^='Edit ']")
    click("#e-delete")
    click("#e-delete")
    wait("!document.getElementById('cards').textContent.includes('Lampo')")
    page.expect("one card can be deleted", 'Volpe "Rossa"' in page.text("#cards"))

    # an effect of the choices, seen in a duel of the original game
    click("#new")
    fill("e-name", "Pastore")
    click("#e-add")
    choose(0, "timing", "end_phase")
    choose(0, "cost.kind", "discard")
    choose(0, "do.0.verb", "nothing")
    click("#e-form button[type=submit]")
    wait("document.getElementById('cards').textContent.includes('Pastore')")
    ev("[...document.querySelectorAll('#cards button')].find(b => b.ariaLabel === 'Try Pastore in a duel').click()")
    wait("!document.getElementById('watch').hidden")
    duel = page.text("#watch")
    page.expect("Try shows the effect of a card in a duel", "uses Pastore" in duel and "End Phase" in duel and page.text("#result") == "", page.text("#result") + duel[:200])
    page.shot("try.png")
    page.shot("try-phone.png", 390, 844)
    click("#patches button", "Remove")
    wait("document.querySelectorAll('#patches li').length === 0")


def tree(page):
    """The parts of a card at the left of the editor: one is open at a time, each effect has its own, and a mistake marks the part it is in."""
    ev, wait = page.cdp.eval, lambda condition: cdp_check.wait_for(page.cdp, condition)
    names = "[...document.querySelectorAll('#e-tree button')].map(e => e.querySelector('.t-name') ? e.querySelector('.t-name').textContent : e.textContent)"
    seen = "[...document.querySelectorAll('#editor .fields > section')].filter(e => e.offsetParent).map(e => e.querySelector('h3').textContent)"
    go = lambda key: ev(f"document.querySelector('#e-tree [data-page^=\"{key}\"]').click()")  # noqa: E731
    write = lambda key, v: ev(f"(() => {{ const e = document.getElementById('{key}'); e.value = {json.dumps(v)}; ['input', 'change'].forEach(t => e.dispatchEvent(new Event(t, {{bubbles: true}}))); }})()")  # noqa: E731
    ev("document.getElementById('new').click()")
    parts = ["General", "Summon", "Rules", "Effects", "New effect", "Videos", "Deck editor filters", "Advanced"]
    page.expect("the parts of a card are a tree", ev(names) == parts and ev(seen) == ["General", "Picture"], f"{ev(names)} {ev(seen)}")
    write("e-name", "Quercia")
    write("e-archetypes", "Oak, Sky Lord")
    tags = "[...document.querySelectorAll('#e-archetypes-tags .tag')].map(e => e.style.getPropertyValue('--hue'))"
    hues = ev(tags)
    page.expect("each archetype has a color of its own", len(hues) == 2 and hues[0] != hues[1] and all(0 <= int(x) < 360 for x in hues), hues)
    ev("document.querySelector('#e-archetypes-tags .drop').click()")
    page.expect("a tag can be taken out", ev("document.getElementById('e-archetypes').value") == "Sky Lord" and ev(tags) == hues[1:], ev(tags))
    write("e-level", "13")
    wait("document.getElementById('e-preview').textContent.includes('level:')")
    page.expect("a level that is not 1 to 12 is refused, and its part marked", "level" in page.text("#e-preview") and ev("document.querySelector('#e-tree .wrong').dataset.page") == "general", page.text("#e-preview"))
    write("e-level", "12")
    wait("document.querySelector('#e-tree .wrong') === null")
    go("rules")
    page.expect("the rules are a table, the counters below it", ev(seen) == ["Rules", "Counters"] and ev("document.querySelectorAll('#e-rules tr').length") > 15, ev(seen))
    write("e-rules-search", "destroyed battle")
    found = ev("[...document.querySelectorAll('#e-rules tr')].filter(e => e.offsetParent).map(e => e.querySelector('input').dataset.rule)")
    page.expect("a rule is found by some of its words", "not_destroyed_by_battle" in found and len(found) < 6, found)
    ev("document.querySelector('#e-rules [data-rule=not_destroyed_by_battle]').click()")
    page.expect("the tree counts what a part holds", ev("document.querySelector('#e-tree [data-page=rules] small').textContent") == "1" and ev("document.getElementById('e-rules-search').value") == "destroyed battle")
    for _ in range(2):
        ev("document.querySelector('#e-tree .t-new').click()")
    page.expect("a new effect opens in its own page", ev(names)[4:7] == ["Effect 1", "Effect 2", "New effect"] and ev("[...document.querySelectorAll('#e-scripts > li')].filter(e => e.offsetParent).length") == 1
                and ev("document.querySelector('#e-tree [aria-current] .t-name').textContent") == "Effect 2", ev(names))
    go("effects")
    page.expect("Effects shows them all", ev("[...document.querySelectorAll('#e-scripts > li')].filter(e => e.offsetParent).length") == 2)
    go("effect:")
    ev("document.querySelector('#e-scripts > li:not(.off) .script-head .ghost:last-child').click()")
    page.expect("an effect taken out leaves the tree", ev(names)[4:6] == ["Effect 1", "New effect"] and ev("document.querySelector('#e-tree [aria-current]').dataset.page") == "effects", ev(names))
    def set_part(where, part, value):
        ev(f"(() => {{ const e = document.querySelector('{where} [data-part=\"{part}\"]'); e.value = {json.dumps(value)}; e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")

    toml_of = "[...document.querySelectorAll('#e-scripts > li')].map(e => [...e.querySelectorAll('details pre')].pop()).map(e => e ? e.textContent : '')"
    ev("document.getElementById('e-add-group').click()")
    page.expect("a group is a folder with its effects", ev(names)[4:9] == ["Effect 1", "Group 1", "Effect 2", "Effect 3", "New effect"] and ev(seen) == ["Group 1"], f"{ev(names)} {ev(seen)}")
    set_part("#e-group", "group_more", "more")
    set_part("#e-group", "group_often", "name")
    page.expect("how many and how often are the same for all", all("group = 1" in x and 'group_take = "one_or_more"' in x and 'limit = "once_per_turn_by_name"' in x for x in ev(toml_of)[1:]) and "group" not in ev(toml_of)[0], ev(toml_of))
    ev("document.querySelector('#e-group input[type=checkbox]').click()")
    page.expect("an effect can join, and takes what the group says", "group = 1" in ev(toml_of)[0] and 'limit = "once_per_turn_by_name"' in ev(toml_of)[0], ev(toml_of)[0])
    ev("document.querySelectorAll('#e-group input[type=checkbox]')[1].click()")
    page.expect("and leave", "group" not in ev(toml_of)[1] and ev(names)[4:9] == ["Group 1", "Effect 1", "Effect 3", "Effect 2", "New effect"], ev(names))
    ev("[...document.querySelectorAll('#e-group button')].find(e => e.textContent === 'Add to card text').click()")
    page.expect("the group says itself in the text of the card", ev("document.getElementById('e-text').value").startswith("You can use one or more of these effects, once per turn, all copies together: (1) "), ev("document.getElementById('e-text').value"))
    wait("document.getElementById('e-preview').textContent.includes('Ready')")
    for n in range(4, 9):
        ev("document.getElementById('e-add').click()")
    page.expect("a card has eight effects", ev("document.getElementById('e-add').disabled && document.getElementById('e-add-group').disabled && document.querySelectorAll('#e-scripts > li').length") == 8)
    wait("document.getElementById('e-preview').textContent.includes('Ready')")
    ev("[...document.querySelectorAll('#e-scripts > li')].slice(3).forEach(() => document.querySelector('#e-scripts > li:last-child [aria-label^=Remove]').click())")
    go("summon")
    write("e-summon", "own")
    page.expect("one way of its own, that cannot be taken out", ev("document.querySelectorAll('#e-summons > li').length") == 1 and not ev("!!document.querySelector('#e-summons .script-head [aria-label^=Remove]')"))
    ev("document.getElementById('e-add-way').click()")
    page.expect("more ways to Summon it", ev("[...document.querySelectorAll('#e-summons h4')].map(e => e.textContent.slice(0, 5)).join()") == "Way 1,Way 2" and ev("[...document.querySelectorAll('#e-summons .sentence')].map(e => e.textContent)").count("") == 0, page.text("#e-summons .sentence"))
    wait("document.getElementById('e-preview').textContent.includes('Ready')")
    ev("document.querySelector('#e-summons [aria-label=\"Remove way 1\"]').click()")
    page.expect("one can be taken out while there is another", ev("document.querySelectorAll('#e-summons > li').length") == 1 and "1000" in page.text("#e-summons .sentence"), page.text("#e-summons .sentence"))
    write("e-type", "spell")
    page.expect("a Spell has no Summon, and the page goes back to the first part", "Summon" not in ev(names) and ev(seen) == ["General", "Picture"], f"{ev(names)} {ev(seen)}")
    for _ in range(2):
        ev("document.getElementById('e-cancel').click()")


def sections(page):
    """The frame in React (creator.js): the search and its choices, filters, the order, a card that is not ready, the sections and the address."""
    ev, wait = page.cdp.eval, lambda condition: cdp_check.wait_for(page.cdp, condition)
    write = ("(q, v) => { const e = document.querySelector(q); e.focus(); Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, 'value').set.call(e, v); e.dispatchEvent(new Event('input', {bubbles: true})); }")
    names = "[...document.querySelectorAll('#cards h3')].map(e => e.textContent)"
    key = lambda q, k: ev(f"document.querySelector({json.dumps(q)}).dispatchEvent(new KeyboardEvent('keydown', {{key: '{k}', bubbles: true, cancelable: true}}))")  # noqa: E731
    search, options = "#cards-section .search input", "[...document.querySelectorAll('#cards-section .combo-list li')].map(e => e.querySelector('span').textContent)"
    everything = ev(names)
    page.expect("by name at first", len(everything) == 3 and everything == sorted(everything, key=str.lower), str(everything))
    ev(f"({write})({json.dumps(search)}, 'golem')")
    wait(f"{names}.length === 1")
    page.expect("the search offers what fits while typing", ev(options) == ["Quiet Golem"], str(ev(options)))
    key(search, "Enter")
    wait(f"document.querySelector({json.dumps(search)}).value === 'Quiet Golem'")
    page.expect("a choice completes it", ev(names) == ["Quiet Golem"] and ev(options) == ["Quiet Golem"] or ev(names) == ["Quiet Golem"], str(ev(names)))
    ev("document.querySelector('.search .clear').click()")
    wait(f"{names}.length === 3")
    kind = "#cards-section .c-filters .combo-box:first-child input"
    ev(f"document.querySelector({json.dumps(kind)}).click()")
    wait("document.querySelector('.c-filters .combo-list') !== null")
    ev(f"({write})('.c-filters [aria-label=State]', 'not')")
    wait("[...document.querySelectorAll('.c-filters .combo-list li')].some(e => e.textContent === 'Not ready')")
    key(".c-filters [aria-label=State]", "Enter")
    wait(f"{names}.length === 1")
    page.expect("only the card that is not ready", ev("document.querySelector('#cards .not-ready .c-why').textContent").startswith("effect-wrong.lua:2:") and "1 of 3 cards" in page.text(".c-filters"), page.text(".c-filters") + page.text("#cards"))
    page.expect("it is grey", "grayscale" in ev("getComputedStyle(document.querySelector('#cards .not-ready .c-face')).filter"))
    ev("[...document.querySelectorAll('.c-filters button')].find(b => b.textContent === 'Clear all').click()")
    wait(f"{names}.length === 3")
    ev("document.querySelector('.sort input').click()")
    wait("document.querySelectorAll('.sort li').length > 5")
    ev("[...document.querySelectorAll('.sort li')].find(e => e.textContent.startsWith('Name, Z')).dispatchEvent(new PointerEvent('pointerdown', {bubbles: true, cancelable: true}))")
    wait(f"{names}[0] === {json.dumps(everything[-1])}")
    page.expect("another order", ev(names) == everything[::-1], str(ev(names)))
    ev("localStorage.removeItem('tf.creator.sort')")
    ev("[...document.querySelectorAll('.c-pages button')].find(b => b.textContent === 'Decks').click()")
    wait("!document.getElementById('decks-section').hidden")
    page.expect("one section at a time, in the address too", ev("[...document.querySelectorAll('#home > section')].filter(e => !e.hidden).length") == 1 and ev("location.hash") == "#decks")
    ev("history.back()")
    wait("!document.getElementById('cards-section').hidden")
    page.expect("and the way back", ev("document.querySelector('.c-pages [aria-current]').textContent") == "Cards")
    page.shot("creator.png")
    # a list of a form is searched too, and the form hears of the choice
    ev("document.getElementById('new').click()")
    wait("!document.getElementById('editor').hidden")
    race = "#e-race + .find-icon + .find-in"
    ev(f"document.querySelector({json.dumps(race)}).click(); ({write})({json.dumps(race)}, 'warr')")
    page.expect("the lists of the forms are searched by writing", ev("[...document.querySelectorAll('#e-race ~ .combo-list li')].map(e => e.textContent.trim())") == ["Warrior", "Beast-Warrior"], str(ev("[...document.querySelectorAll('#e-race ~ .combo-list li')].map(e => e.textContent.trim())")))
    key(race, "Enter")
    page.expect("and the form has what was chosen", ev("document.getElementById('e-race').value") == "warrior" and "warrior" in cdp_check.wait_for(page.cdp, "document.getElementById('e-toml').textContent.includes('warrior') && document.getElementById('e-toml').textContent"))
    ev("document.getElementById('e-cancel').click(); document.getElementById('e-cancel').click()")
    wait("document.getElementById('editor').hidden")


def scenario(page, files):
    page.load()
    page.expect("an empty page shows only the way to start", page.cdp.eval("document.getElementById('cards') === null && document.querySelector('#cards-section .empty') !== null"))
    page.shot("empty.png")

    message = page.pick(files["first"])
    cards, notes = page.text("#cards"), page.text("#patches .notes li")
    page.expect("a zip is added and its good cards counted", message == "first patch added: 3 cards.", message)
    page.expect("a name with markup is shown as text", "Ember <b>Drake</b>" in cards and not page.cdp.eval("!!document.querySelector('#cards b')"), cards)
    cdp_check.wait_for(page.cdp, "!document.querySelector('#cards .face[data-picture=loading]')")
    page.expect("the picture of the card is shown", page.cdp.eval("[...document.querySelectorAll('#cards .face')].map(i => i.dataset.picture).filter(p => p !== 'none').join()") == "shown")
    page.expect("a wrong script names its file and line", "Not ready: effect-wrong.lua:2:" in cards, cards)
    page.expect("a wrong card.toml and a picture with another name are listed", "cards/torn: card.toml" in notes and "photo.png is not used" in notes, notes)
    sections(page)
    tree(page)
    result = page.duels(20)
    page.expect("solo duels with the cards run clean", result == "20 duels played, no script failed.", result)
    page.expect("the deck is completed to 20 cards", "usable_cards 20\n" in page.text("#out"), page.text("#out"))
    result = page.duels(5, 4)
    page.expect("Tag duels run clean", result == "5 duels played, no script failed." and "seats 4" in page.text("#out"), result)
    result = page.duels(12, "game")
    page.expect("duels in the original game's engine run clean", result == "12 duels played, nothing went wrong.", result + page.text("#errors"))
    page.expect("the table says which cards came into play", "Quiet Golem" in page.text("#used") and "duels" in page.text("#used") and "nothing to activate" in page.text("#used"), page.text("#used"))
    page.cdp.eval("[...document.querySelectorAll('#used button')].find(b => !b.disabled).click()")
    page.expect("a duel can be read, turn by turn, with the card marked", cdp_check.wait_for(page.cdp, "document.querySelectorAll('#watch h4').length > 3 && document.querySelector('#watch .mine b') !== null"), page.text("#watch")[:300])
    page.shot("duel-game.png")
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
    result = page.duels(20, "game")
    page.expect("the original game reports it too", "mistakes" in result and "effect-late.lua:3" in page.text("#errors"), result + page.text("#errors"))
    page.pick(files["folder"], "#folder")
    page.expect("the folder of one card is a patch too", "Lone Wyrm" in page.text("#cards") and "one card" in page.text("#patches"), page.text("#patches"))
    message = page.pick(files["compiled"])
    page.expect("a compiled file is a patch too", message == "sample added: 23 cards.", message)
    page.shot("many.png")

    while page.cdp.eval("document.querySelectorAll('#patches li').length"):
        left = page.cdp.eval("document.querySelectorAll('#patches li').length")
        page.cdp.eval("document.querySelector('#patches [aria-label^=Remove]').click()")
        cdp_check.wait_for(page.cdp, f"document.querySelectorAll('#patches li').length < {left}")
    page.load()
    page.expect("removed patches do not come back", page.cdp.eval("document.querySelectorAll('#patches li').length === 0"))


def booster_packs(page, tmp):
    """The booster packs: tests/game-packs/page_check.py, which needs this file."""
    sys.modules.setdefault("cards_check", sys.modules[__name__])
    spec = importlib.util.spec_from_file_location("pack_page_check", HERE.parents[2] / "tests/game-packs/page_check.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.packs(page, tmp)


def ban_lists(page, tmp):
    """The banlists: tests/game-banlists/editor_check.py, which needs this file."""
    sys.modules.setdefault("cards_check", sys.modules[__name__])
    spec = importlib.util.spec_from_file_location("ban_editor_check", HERE.parents[2] / "tests/game-banlists/editor_check.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.banlists(page, tmp)


def edited_cards(page):
    """Cards of the game that the author edits: tests/game-cards/edit_check.py."""
    spec = importlib.util.spec_from_file_location("edit_page_check", HERE.parents[2] / "tests/game-cards/edit_check.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    page.load()
    module.edited(page)


def summon_bonuses(page):
    """What the monster that an effect Summons gets: tests/game-cards/bonus_check.py."""
    spec = importlib.util.spec_from_file_location("bonus_page_check", HERE.parents[2] / "tests/game-cards/bonus_check.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    page.load()
    module.bonuses(page)


def event_map(page):
    """People on the map of an event: tests/game-events/map_check.py."""
    spec = importlib.util.spec_from_file_location("event_map_check", HERE.parents[2] / "tests/game-events/map_check.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    page.load()
    module.stage(page)


def deck_builder(page, tmp):
    """The decks of characters: tests/deck-builder/page_check.py, which needs this file."""
    sys.modules.setdefault("cards_check", sys.modules[__name__])
    spec = importlib.util.spec_from_file_location("deck_page_check", HERE.parents[2] / "tests/deck-builder/page_check.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.disc(page, tmp)
    module.builder(page, tmp)
    module.person(page, tmp)
    module.event(page, tmp)
    module.styles(page)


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
            if not build_demo.build_lab(site):
                print("NOT RUN: no clang and wasm-ld with wasm32 for the duels of the original game")
                return 2
        else:
            ok, err = build_demo.build(site, env)
            if not ok:
                print("build failed:\n" + err)
                return 1
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler(site, lib))
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with cdp_check.browser(chrome, tmp) as cdp:
                cdp.sock.settimeout(120)
                cdp.call("Page.enable")
                cdp.call("DOM.enable")
                page = Page(cdp, f"http://127.0.0.1:{server.server_port}/cards.html", args.shots)
                scenario(page, patches(tmp))
                editor(page, tmp)
                booster_packs(page, tmp)
                ban_lists(page, tmp)
                deck_builder(page, tmp)
                edited_cards(page)
                summon_bonuses(page)
                event_map(page)
        finally:
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else f"all checks passed ({'native engine' if args.native else 'wasm engine'})")
    return 1 if page.failures else 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
