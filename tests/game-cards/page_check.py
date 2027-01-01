#!/usr/bin/env python3
"""Uses the Cards menu of the game's page (platform/web) in a headless Chromium: installs a patch, reloads, starts the hand-over to the
game (pre.js with a stand-in file system) and gives the resulting file to the game's own code (build.py).

usage: page_check.py [--shots DIR]      exit 0 all checks pass, 1 a check failed, 2 NOT RUN (Chromium, clang or wasm-ld is missing)
The game itself is not started: that needs the disc, which the project never distributes. The cards are made here."""
import argparse
import base64
import http.server
import json
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE), str(ROOT / "duel" / "release" / "browser-solo")]
import build  # noqa: E402
import cards_check  # noqa: E402
import cdp_check  # noqa: E402

# what the editor writes for "When it is Normal Summoned: draw 2 cards"
SPELL = """-- editor: {"timing":"activate","action":"draw","n":1}
return Effect.activate {
    resolve = function(ctx, event, targets, picks)
        ctx:draw(ctx.controller, 1)
    end
}
"""
EFFECT = """-- editor: {"timing":"normal_summon","action":"draw","n":2}
return Effect.trigger {
    on = Event.normal_summon,
    resolve = function(ctx, event, targets, picks)
        ctx:draw(ctx.controller, 2)
    end
}
"""

# the first effect of each of the first two cards (when, flags, actions, cost) and the donor it borrows
WORDS = """(async () => {
  const f = await (await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards')).getFileHandle('cards.bin');
  const v = new DataView(await (await f.getFile()).arrayBuffer());
  const word = (at) => v.getUint32(at, true);
  return JSON.stringify([0, 1].flatMap((i) => { const at = 16 + 172 * i + 24, program = word(at); return [program ? word(program) : 0, word(at + 4)]; }));
})()"""

HANDOVER = """(async () => {
  const files = {}; let waiting = 0, done;
  const ready = new Promise((ok) => { done = ok; });
  window.Module = {}; window.ENV = {}; window.IDBFS = {};
  window.FS = { analyzePath: () => ({ exists: false }), mkdir() {}, mount() {}, syncfs: (_p, cb) => setTimeout(cb), writeFile: (p, b) => { files[p] = b; } };
  window.addRunDependency = () => { waiting++; }; window.removeRunDependency = () => { if (!--waiting) { done(); } };
  await new Promise((ok) => { const s = document.createElement('script'); s.src = 'pre.js'; s.onload = ok; document.head.append(s); });
  window.Module.preRun.forEach((f) => f());
  await ready;
  const b = files['/cards.bin'];
  return JSON.stringify({ env: window.ENV.TAGFORCE_CARDS || null, packs: [window.ENV.TAGFORCE_PACKS || null, files['/packs.bin'] ? Array.from(files['/packs.bin'].slice(0, 12)).join() : null], file: b ? btoa(Array.from(b, (c) => String.fromCharCode(c)).join('')) : null });
})()"""


def site(tmp):
    """The page as tools/wasm_build.py lays it out, without the game."""
    out = Path(tmp) / "site"
    shutil.copytree(ROOT / "platform/web/ui", out / "ui")
    for name in ("index.html", "prepare.js", "pre.js"):
        shutil.copy(ROOT / "platform/web" / name, out / name)
    source = (ROOT / "tools/wasm_build.py").read_text(encoding="utf-8")
    for n, part in enumerate(("compile-js/compile_catalog.js", "patch-js/card_patch.js", "patch-js/card_writer.js")):
        assert part in source
        shutil.copy(ROOT / "duel/content" / part, out / "ui/lib" / f"{n:02d}-{Path(part).name}")
    scripts = [f"ui/{d}/{p.name}" for d in ("lib", "features") for p in sorted((out / "ui" / d).glob("*.js"))]
    (out / "ui/manifest.json").write_text(json.dumps({"scripts": scripts}))
    return out


def patch(tmp, name, cards):
    path = Path(tmp) / name
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for folder, files in cards.items():
            for file, data in files.items():
                z.writestr(f"{folder}/{file}", data)
    return path


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--shots")
    args = parser.parse_args(argv)
    chrome = cdp_check.find_chrome()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        game = build.build(Path(tmp) / "game.wasm")
        if chrome is None or game is None:
            print("NOT RUN: Chromium (set CHROME), clang or wasm-ld is missing")
            return 2
        folder = site(tmp)
        art = cards_check.png(300, 200, (250, 180, 60), (120, 20, 40))
        spell = b'id = "me.s"\nname = "Lampo"\ntype = "spell"\n'
        first = patch(tmp, "prima.zip", {"drago": {"card.toml": cards_check.monster("me.drago", "Drago di Brace", 1700, "Testo"), "artwork.png": art, "effect-a.lua": EFFECT},
                                         "golem": {"card.toml": cards_check.monster("me.golem", "Golem", 1200), "effect-a.lua": EFFECT.split("\n", 1)[1]}, "lampo": {"card.toml": spell}})
        second = patch(tmp, "seconda.zip", {"alba": {"card.toml": cards_check.monster("me.alba", "Alba", 900)},
                                              "folata": {"card.toml": spell.replace(b"Lampo", b"Folata").replace(b"me.s", b"me.t"), "effect-a.lua": SPELL}})

        class Handler(http.server.SimpleHTTPRequestHandler):
            def __init__(self, *a):
                super().__init__(*a, directory=str(folder))

            def end_headers(self):
                self.send_header("Cross-Origin-Opener-Policy", "same-origin")
                self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
                super().end_headers()

            def log_message(self, *_a):
                pass
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with cdp_check.browser(chrome, tmp) as cdp:
                cdp.sock.settimeout(120)
                cdp.call("Page.enable")
                cdp.call("DOM.enable")
                page = cards_check.Page(cdp, f"http://127.0.0.1:{server.server_port}/index.html", args.shots)
                wait = lambda expression: cdp_check.wait_for(cdp, expression)  # noqa: E731

                def load():
                    cdp.call("Page.navigate", url="about:blank")
                    wait("location.href === 'about:blank'")
                    cdp.call("Page.navigate", url=page.url)
                    wait("window.TF && TF.features.some(f => f.id === 'cards-list') && !!window.TFPatch")

                def install(path):
                    data = base64.b64encode(path.read_bytes()).decode()
                    cdp.eval(f"(async () => {{ const b = Uint8Array.from(atob('{data}'), c => c.charCodeAt(0));"
                             f"await TF.features.find(f => f.id === 'cards-install').onFiles([new File([b], {json.dumps(path.name)})]); }})()")
                    return page.text("#log")

                def packs():
                    return json.loads(cdp.eval(HANDOVER))["packs"]

                def handover():
                    answer = json.loads(cdp.eval(HANDOVER))
                    out = Path(tmp) / "cards.bin"
                    out.write_bytes(base64.b64decode(answer["file"] or ""))
                    run = subprocess.run(["node", str(HERE / "check.js"), str(game), str(out)], capture_output=True, text=True)
                    return answer["env"], run.stdout + run.stderr

                load()
                page.expect("without cards the game gets nothing", handover() == (None, "[]\n"))
                load()
                log = install(first)
                page.expect("a patch is installed and says what enters", "prima installed, 2 cards for the game" in log and "Lampo: its effect cannot run in the game" in log
                            and "Golem: " not in log and "Drago di Brace: " not in log, log)
                page.expect("the effect is in the file of the game", cdp.eval(WORDS) == "[65537,0,31,0]", cdp.eval(WORDS))
                load()
                env, cards = handover()
                page.expect("the game's code reads its cards after a reload", env == "/cards.bin" and json.loads(cards) == [[0, "Drago di Brace", 1700], [1, "Golem", 1200]], cards)
                load()
                install(second)
                load()
                cards = handover()[1]
                page.expect("a second patch adds to it", json.loads(cards) == [[0, "Drago di Brace", 1700], [1, "Golem", 1200], [2, "Alba", 900], [3, "Folata", 0]], cards)
                load()
                cdp.eval("GC.remove('prima')")
                load()
                cards = handover()[1]
                page.expect("removing a patch leaves the other cards in their places", json.loads(cards) == [[2, "Alba", 900], [3, "Folata", 0]], cards)
                load()
                install(first)
                load()
                cdp.eval("GC.setEnabled('seconda', false)")
                cards = handover()[1]
                page.expect("a patch put back finds its old places", json.loads(cards) == [[0, "Drago di Brace", 1700], [1, "Golem", 1200]], cards)
                load()
                page.expect("without booster packs the game gets none", packs() == [None, None], str(packs))
                load()
                rare = b'[[rarity]]\nname = "rare"\nweight = 1\n'
                card = b'[[game_card]]\nnumber = 4010\nrarity = "rare"\n'
                shop = patch(tmp, "bustine.zip", {"packs/cielo": {"pack.toml": b'id = "me.cielo"\nname = "Cielo"\nprice = 100\nslots = 1\n' + rare + card},
                                                  "packs/vuota": {"pack.toml": b'id = "me.vuota"\nname = "Vuota"\nprice = 100\nslots = 1\n' + rare}})
                log = install(shop)
                page.expect("a patch with booster packs says which enter and why others do not", "bustine installed, 0 cards and 1 booster pack (Cielo)" in log
                            and "Vuota: not in the shop: it has odds for rare cards, but no such card" in log, log)
                menu = "(async () => { const b = document.createElement('div'); await TF.features.find(f => f.id === 'cards-list').render(b); return b.textContent; })()"
                page.expect("and so does the menu", cdp.eval(menu).endswith("In the shop: CieloNot in the shop: Vuota, it has odds for rare cards, but no such card"), cdp.eval(menu))
                load()
                page.expect("the game gets the packs after a reload", packs() == ["/packs.bin", "84,70,80,75,2,0,0,0,1,0,0,0"])
                load()
                cdp.eval("GC.setEnabled('bustine', false)")
                page.expect("a patch that is off has no packs in the shop", packs() == [None, None])
                load()
                cdp.eval("GC.remove('bustine')")
                cdp.eval("(async () => (await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards')).removeEntry('packs.bin'))()")
                load()
                wait("(async () => { try { await (await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards')).getFileHandle('packs.bin'); return true; } catch (e) { return false; } })()")
                page.expect("the file that an older page did not write is made when the page opens", handover()[0] == "/cards.bin")
                load()
                log = install(Path(shutil.copy(HERE / "check.js", Path(tmp) / "wrong.zip")))
                page.expect("a file that is no patch is refused with a reason", "not a zip archive" in log, log)
                page.expect("the menu lists the patches", cdp.eval("(async () => { const b = document.createElement('div'); await TF.features.find(f => f.id === 'cards-list').render(b); return b.textContent; })()") == "secondaRemoveprimaRemove")
                made = cdp.eval("""(() => { const m = new Uint8Array(64); 'Drago'.split('').forEach((c, i) => { m[8 + 2 * i] = c.charCodeAt(0); }); let text = null;
                  const was = [window.Module, TF.runtimeUp, TF.download], f = TF.features.find((x) => x.id === 'cards-numbers');
                  TF.download = (name, blob) => { text = name + ' ' + blob.size; }; TF.runtimeUp = false; window.Module = { HEAPU8: m, _web_card_name: (id) => (id === 4007 ? 8 : 0) };
                  f.run(); const early = text; TF.runtimeUp = true; f.run(); [window.Module, TF.runtimeUp, TF.download] = was; return JSON.stringify([early, text]); })()""")
                page.expect("the numbers of the game's cards are saved, once the game runs", json.loads(made) == [None, "tagforce-card-numbers.txt 15"], made)
                result = json.loads(cdp.eval(SAVES))
                page.expect("the saves go into a zip and come back the same", result["back"] == [["PSP/SAVEDATA/A/DATA.BIN", "1,2,3"], ["PSP/SAVEDATA/B/DATA.BIN", "4"]], str(result))
                page.expect("a zip of something else restores nothing", result["other"] == 0, str(result))
                other_art = patch(tmp, "terza.zip", {"drago": {"card.toml": cards_check.monster("me.drago", "Drago di Brace", 1700, "Testo"), "effect-a.lua": EFFECT},
                                                        "golem": {"card.toml": cards_check.monster("me.golem", "Golem", 1200), "effect-a.lua": EFFECT.split("\n", 1)[1]}, "lampo": {"card.toml": spell}})
                files = json.dumps([[p.name, base64.b64encode(Path(p).read_bytes()).decode()] for p in (Path(first), Path(second), Path(other_art))])
                two = json.loads(cdp.eval(f"({TWO})({files})"))
                page.expect("two browsers can give a card different numbers", [{k: v for k, v in x.items() if k in ("me.alba", "me.drago")} for x in two["before"]] == [{"me.alba": 0, "me.drago": 2}, {"me.drago": 0, "me.alba": 2}] and "number them differently" in two["words"], str(two))
                page.expect("a restored copy of the saves brings the numbers", two["after"] == two["before"][0] and two["same"] and two["saved"] == "1,2" and two["now"] == "", str(two))
                page.expect("an old copy without them says so", two["old"], str(two))
                page.expect("other pictures are no other cards, other values are", two["art"] == [True, False, True], str(two))
                page.expect("a game with cards that the page does not know is told to reload, an older page to update", two["strange"].startswith("they were changed") and [x.split(" an older")[0] for x in two["older"]] == ["The other player has", "You have"], str(two))
                page.expect("damaged numbers change nothing", two["bad"], str(two))
                copied = cdp.eval("(async () => { TF.log('linea di prova'); window.__copied = null; Object.defineProperty(navigator, 'clipboard', { value: { writeText: async (t) => { window.__copied = t; } }, configurable: true }); const b = document.getElementById('console-copy'); b.click(); await new Promise((r) => setTimeout(r, 100)); return JSON.stringify([window.__copied === document.getElementById('log').textContent, window.__copied.includes('linea di prova'), b.textContent]); })()")
                page.expect("the console has a button that copies all of it", json.loads(copied) == [True, True, "Copied"], copied)
                if args.shots:
                    cdp.eval("[...document.querySelectorAll('button')].find(b => b.textContent.trim() === 'Cards').click()")
                    time.sleep(0.6)
                    shot = cdp.call("Page.captureScreenshot", format="png")["data"]
                    (Path(args.shots) / "menu.png").write_bytes(base64.b64decode(shot))
                    (Path(args.shots) / "pictures.png").write_bytes(base64.b64decode(cdp.eval(PICTURES)))
                # each duel and each visit to the shop starts its random numbers from the clock: stopped, every duel has the same hands
                env = cdp.eval("(() => { TF.state.phase = 'idle'; TF.start({ name: 'x.iso', size: 7e8 }); return JSON.stringify(Object.keys(Module.webEnv)); })()")
                page.expect("the page does not stop the clock of the game", env == "[]", env)
        finally:
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else "all checks passed")
    return 1 if page.failures else 0


# a small file system in place of the game's
SAVES = """(async () => {
  const make = (files) => { const dirs = new Set(['/saves/ms0']); const add = (p) => { for (let d = p; (d = d.slice(0, d.lastIndexOf('/'))).length > 10;) dirs.add(d); }; Object.keys(files).forEach(add);
    return { files, readdir: (d) => ['.', '..', ...new Set([...dirs, ...Object.keys(files)].filter((p) => p.startsWith(d + '/')).map((p) => p.slice(d.length + 1).split('/')[0]))],
      stat: (p) => ({ mode: dirs.has(p) ? 1 : 0 }), isDir: (m) => m === 1, readFile: (p) => files[p], analyzePath: (p) => ({ exists: dirs.has(p) || p in files }),
      mkdir: (p) => { if (!dirs.has(p.slice(0, p.lastIndexOf('/')))) throw new Error('no parent'); dirs.add(p); },
      writeFile: (p, b) => { if (!dirs.has(p.slice(0, p.lastIndexOf('/')))) throw new Error('no folder'); files[p] = b; } }; };
  const at = (id) => TF.features.find((f) => f.id === id); let zip;
  TF.download = (name, blob) => { zip = new File([blob], name); };
  window.Module = { FS: make({ '/saves/ms0/PSP/SAVEDATA/A/DATA.BIN': new Uint8Array([1, 2, 3]), '/saves/ms0/PSP/SAVEDATA/B/DATA.BIN': new Uint8Array([4]) }) };
  await at('save-export').run();
  window.Module = { FS: make({}) };
  await at('save-import').onFiles([zip]);
  const back = Object.entries(Module.FS.files).map(([p, b]) => [p.slice(11), [...b].join()]);
  window.Module = { FS: make({}) };
  await at('save-import').onFiles([new File([TX.zipBuild([{ path: 'PSP/SAVEDATA/A/OK', data: new Uint8Array(1) }, { path: 'other.txt', data: new Uint8Array(1) }])], 'x.zip')]);
  return JSON.stringify({ back, other: Object.keys(Module.FS.files).length });
})()"""

# two browsers, one after the other, that got the same two patches in another order; the second one restores the saves of the first
TWO = """async (packed) => {
  const file = ([name, b]) => new File([Uint8Array.from(atob(b), (c) => c.charCodeAt(0))], name), [first, second, third] = packed.map(file), at = (id) => TF.features.find((f) => f.id === id), root = await navigator.storage.getDirectory();
  const clean = () => root.removeEntry('tagforce-cards', { recursive: true }).catch(() => {}), bin = async () => new Uint8Array(await (await (await (await root.getDirectoryHandle('tagforce-cards')).getFileHandle('cards.bin')).getFile()).arrayBuffer());
  const disk = (files) => { const dirs = new Set(['/saves/ms0']); return { files, readdir: (d) => ['.', '..', ...new Set(Object.keys(files).filter((p) => p.startsWith(d + '/')).map((p) => p.slice(d.length + 1).split('/')[0]))], stat: (p) => ({ mode: p in files ? 0 : 1 }), isDir: (m) => m === 1,
    readFile: (p) => files[p], analyzePath: (p) => ({ exists: dirs.has(p) || p in files }), mkdir: (p) => dirs.add(p), writeFile: (p, b) => { files[p] = b; } }; };
  const said = () => document.getElementById('log').textContent, was = [window.Module, TF.download]; let zip;
  TF.download = (name, blob) => { zip = new File([blob], name); };
  await clean(); await GC.install(second); await GC.install(first);
  const one = (await GC.state()).slots, bytes = await bin(), mine = await GC.sameAs(bytes);
  window.Module = { FS: disk({ '/saves/ms0/PSP/SAVEDATA/A/DATA0': new Uint8Array([1, 2]) }) };
  await at('save-export').run();
  await clean(); await GC.install(first); await GC.install(second);
  const other = (await GC.state()).slots, theirs = await GC.sameAs(await bin());
  const words = TFLink.differ({ v: 1, build: '', ...mine }, { v: 1, build: '', ...theirs });
  window.Module = { FS: disk({}) };
  await at('save-import').onFiles([zip]);
  const after = (await GC.state()).slots, again = await bin(), now = TFLink.differ({ v: 1, build: '', ...mine }, { v: 1, build: '', ...await GC.sameAs(again) }), saved = String(Module.FS.files['/saves/ms0/PSP/SAVEDATA/A/DATA0']);
  const had = said(); await at('save-import').onFiles([new File([TX.zipBuild([{ path: 'PSP/SAVEDATA/A/DATA0', data: new Uint8Array(1) }])], 'x.zip')]);
  const old = said().slice(had.length).includes('mixed up');
  const before = JSON.stringify((await GC.state()).slots); window.Module = { FS: disk({}) };
  await at('save-import').onFiles([new File([TX.zipBuild([{ path: 'tagforce-numbers.json', data: new TextEncoder().encode('{"v":1,"cards":{"a.a":3,"a.b":3}}') }, { path: 'PSP/SAVEDATA/A/DATA0', data: new Uint8Array(1) }])], 'y.zip')]);
  const bad = JSON.stringify((await GC.state()).slots) === before && !Object.keys(Module.FS.files).length;
  await clean(); await GC.install(first); const a = await bin(), sa = await GC.sameAs(a);
  await clean(); await GC.install(third); const b = await bin(), sb = await GC.sameAs(b);
  await clean(); await GC.install(second); const sc = await GC.sameAs(await bin());
  const strange = await GC.sameAs(new Uint8Array([1])).then(() => '', (e) => e.message), older = [TFLink.differ({ v: 2 }, { v: 1 }), TFLink.differ({ v: 1 }, { v: 2 })];
  await clean(); await GC.install(first);               // the pictures below are of these cards
  [window.Module, TF.download] = was;
  return JSON.stringify({ before: [one, other], words, after, same: String(again) === String(bytes), saved, now, old, bad, strange, older, art: [String(a) !== String(b) && sa.cards === sb.cards && sa.numbers === sb.numbers, sa.cards === sc.cards, sa.cards.length === 24] });
}"""

# the pictures of the first card as the game holds them, side by side
PICTURES = """(async () => {
  const f = new Uint8Array(await (await (await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards')).getFileHandle('cards.bin')).getFile().then(x => x.arrayBuffer()));
  const v = new DataView(f.buffer), c = Object.assign(document.createElement('canvas'), { width: 900, height: 360 }), g = c.getContext('2d');
  g.fillStyle = '#888'; g.fillRect(0, 0, 900, 360); g.imageSmoothingEnabled = false;
  const show = (rgba, w, h, x, y, s, r) => { const t = Object.assign(document.createElement('canvas'), { width: w, height: h }); t.getContext('2d').putImageData(new ImageData(rgba, w, h), 0, 0); const q = r || [0, 0, w, h]; g.drawImage(t, ...q, x, y, q[2] * s, q[3] * s); };
  const dxt = (at, w, h) => { const o = new Uint8ClampedArray(w * h * 4); for (let i = 0; i < w * h / 16; i++) { const b = v.getUint32(at + i * 8, true), c0 = v.getUint16(at + i * 8 + 4, true), c1 = v.getUint16(at + i * 8 + 6, true), W = (c) => [(c >> 11) * 8.2, (c >> 5 & 63) * 4.05, (c & 31) * 8.2, 255], p = W(c0), q = W(c1), m = (s, t) => p.map((x, k) => (x * s + q[k] * t) / (s + t)), k4 = c0 > c1 ? [p, q, m(2, 1), m(1, 2)] : [p, q, m(1, 1), [0, 0, 0, 0]]; for (let k = 0; k < 16; k++) o.set(k4[b >>> 2 * k & 3], (((i / (w / 4) | 0) * 4 + (k >> 2)) * w + i % (w / 4) * 4 + (k & 3)) * 4); } return o; };
  show(dxt(v.getUint32(16 + 16, true) + 0x80, 128, 64), 128, 64, 10, 10, 4);
  show(dxt(v.getUint32(16 + 20, true), 64, 64), 64, 64, 540, 10, 3.4);
  const at = v.getUint32(12, true) + 0x80, a = new Uint8ClampedArray(512 * 256 * 4); for (let i = 0; i < 512 * 256; i++) { const w = v.getUint16(at + i * 2, true); a.set([(w & 31) * 8.2, (w >> 5 & 63) * 4.05, (w >> 11) * 8.2, 255], i * 4); }
  show(a, 512, 256, 770, 10, 5, [0, 0, 22, 30]);
  return c.toDataURL().split(',')[1];
})()"""

if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
