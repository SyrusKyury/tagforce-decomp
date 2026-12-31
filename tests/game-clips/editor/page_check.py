#!/usr/bin/env python3
"""The videos in the card editor, in a headless Chromium: choosing, the first 5 seconds, preview, cancel, remove, saving and opening again, and
the saved patch read by the game's own code (platform/pc/clip.c). The browser itself records the videos of the test: one color for each second, a tone.
usage: page_check.py [--shots DIR] [--video FILE ...]      --video: files of yours to convert too, only here
exit 0 all checks pass, 1 a check failed, 2 NOT RUN (a tool is missing)"""
import argparse
import base64
import http.server
import json
import subprocess
import sys
import tempfile
import threading
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "duel/release/browser-solo"))
import build_demo  # noqa: E402
import cards_check  # noqa: E402
import cdp_check  # noqa: E402

# name -> a File. seconds; w x h; tone; noise: each picture is noise, the heaviest there is
RECORD = """window.record = async (name, seconds, w, h, tone, noise) => {
  const canvas = document.createElement('canvas'), c = canvas.getContext('2d'); canvas.width = w; canvas.height = h;
  const tracks = canvas.captureStream(30).getVideoTracks(), audio = tone ? new AudioContext() : null;
  if (tone) { const o = audio.createOscillator(), to = audio.createMediaStreamDestination(); o.frequency.value = 441; o.connect(to); o.start(); tracks.push(...to.stream.getAudioTracks()); }
  const parts = [], r = new MediaRecorder(new MediaStream(tracks), { mimeType: 'video/webm', videoBitsPerSecond: noise ? 200000000 : 4000000 }), over = new Promise((x) => { r.onstop = x; });
  r.ondataavailable = (e) => parts.push(e.data);
  const colors = ['#f00', '#0f0', '#00f', '#ff0', '#0ff', '#fff', '#f0f'], begin = performance.now();
  const paint = () => { const s = (performance.now() - begin) / 1000; c.fillStyle = colors[Math.floor(s) % 7]; c.fillRect(0, 0, w, h);
    if (noise) { const d = c.createImageData(w, h), x = new Uint32Array(d.data.buffer); for (let i = 0; i < x.length; i++) { x[i] = 0xff000000 | Math.random() * 0xffffff; } c.putImageData(d, 0, 0); } };
  paint(); r.start(100); const timer = setInterval(paint, 15);
  await new Promise((x) => setTimeout(x, seconds * 1000)); clearInterval(timer); r.stop(); await over; if (audio) { audio.close(); }
  (window.made = window.made || {})[name] = new File(parts, name + '.webm', { type: 'video/webm' });
}"""
# what a clip has: numbers, the color in the middle and at the left of picture i, the loudest sample and how often the wave crosses zero
LOOK = """window.look = async (bytes, at) => { const c = TFClip.read(bytes), out = { rate: c.rate, count: c.pictures.length, samples: c.sound.length, size: bytes.length, problem: TFPatch.clipProblem(bytes) };
  out.colors = await Promise.all(at.map(async (i) => { const image = await createImageBitmap(new Blob([c.pictures[i]])), canvas = document.createElement('canvas'); canvas.width = image.width; canvas.height = image.height;
    const x = canvas.getContext('2d'); x.drawImage(image, 0, 0); return [image.width, image.height, ...[240, 5].map((px) => Array.from(x.getImageData(px, 136, 1, 1).data.slice(0, 3)).map((v) => (v > 200 ? 'F' : v < 50 ? '0' : '?')).join(''))].join(' '); }));
  out.loud = c.sound.reduce((n, v) => Math.max(n, Math.abs(v)), 0); const half = c.sound.slice(11025, 33075); out.crossings = half.reduce((n, v, i) => n + (i && (v < 0) !== (half[i - 1] < 0) ? 1 : 0), 0); return out; }"""


def native_reader(tmp):
    """tests/game-clips/player/clip_test.c with the game's clip.c."""
    out = Path(tmp) / "clip_test"
    player = ROOT / "tests/game-clips/player"
    done = subprocess.run(["gcc", "-std=gnu11", "-O1", "-w", "-iquote", str(ROOT / "include"), "-iquote", str(ROOT / "platform/pc"), str(ROOT / "platform/pc/clip.c"), str(player / "clip_test.c"),
                           "-o", str(out), "-lm"], capture_output=True, text=True)
    return out if done.returncode == 0 else print(done.stderr[-1500:])


def scenario(page, tmp, videos):
    ev, wait = page.cdp.eval, lambda condition, seconds=60: cdp_check.wait_for(page.cdp, condition, seconds)
    row = lambda moment: f"document.querySelector('#e-clips [data-clip={json.dumps(moment)}]')"
    text = lambda moment: ev(f"({row(moment)} || {{ textContent: '(no row)' }}).textContent")
    press = lambda moment, word: ev(f"[...{row(moment)}.querySelectorAll('button')].find(b => b.textContent === {json.dumps(word)}).click()")
    rows = lambda: ev("[...document.querySelectorAll('#e-clips h4')].map(e => e.textContent).join('|')")
    click = lambda selector: ev(f"document.querySelector({json.dumps(selector)}).click()")

    def ask(code):
        got = ev(f"(async () => {{ try {{ return JSON.stringify(await ({code})); }} catch (e) {{ return String(e.stack || e); }} }})()")
        if not got.startswith("{"):
            raise SystemExit(f"FAILED: {code[:80]}: {got}")
        return json.loads(got)

    def fill(field, value):
        ev(f"(() => {{ const e = document.getElementById({json.dumps(field)}); e.value = {json.dumps(value)}; e.dispatchEvent(new Event('input', {{bubbles: true}})); e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")

    def give(moment, name):
        ev(f"(() => {{ const i = {row(moment)}.querySelector('input'), d = new DataTransfer(); d.items.add(made[{json.dumps(name)}]); i.files = d.files; i.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")

    def done(moment, seconds=120):
        wait(f"!{row(moment)}.textContent.includes('Converting')", seconds)

    page.load()
    ev(RECORD + "; " + LOOK + "; void 0")
    # a tone needs a click before it, as anywhere in a browser
    page.cdp.call("Runtime.evaluate", expression="made = {}; Promise.all([record('long', 6.4, 640, 360, true), record('short', 1.2, 400, 400, false)]).then(() => 1)", awaitPromise=True, userGesture=True)
    ev("record('noise', 5.2, 480, 272, false, true).then(() => 1)")
    ev("made.nothing = new File([new Uint8Array(5000).fill(7)], 'x.mp4', { type: 'video/mp4' }); void 0")

    # ---- the converter
    print("      recorded:", ev("Object.values(made).map((f) => f.name + ' ' + f.size).join(', ')"))
    clip = ask("TFClip.make(made.long).then((b) => look(b, [15, 45, 75, 135]))")
    page.expect("the first 5 seconds, 30 pictures each second", (clip["rate"], clip["count"], clip["problem"]) == (30, 150, None), clip)
    page.expect("each picture is that of its moment, 480x272", clip["colors"] == ["480 272 F00 F00", "480 272 0F0 0F0", "480 272 00F 00F", "480 272 0FF 0FF"], clip["colors"])
    page.expect("the sound of the video: 5 seconds, a tone of 441", clip["samples"] == 110250 and clip["loud"] > 5000 and 850 < clip["crossings"] < 910, clip)
    clip = ask("TFClip.make(made.short).then((b) => look(b, [10]))")
    page.expect("a short one keeps its length, has black bars and no sound", 30 <= clip["count"] <= 42 and clip["samples"] == 0 and clip["colors"] == ["480 272 F00 000"], clip)
    clip = ask("TFClip.make(made.long, { background: true }).then((b) => look(b, [7, 22]))")
    page.expect("a background: 15 pictures each second, no sound, no bars", (clip["rate"], clip["count"], clip["samples"]) == (15, 75, 0) and clip["colors"] == ["480 272 F00 F00", "480 272 0F0 0F0"], clip)
    clip = ask("TFClip.make(new File([Uint8Array.from(atob('%s'), (c) => c.charCodeAt(0))], 'a.png', { type: 'image/png' }), { background: true }).then((b) => look(b, [0]))" % base64.b64encode(cards_check.png(40, 90, (255, 0, 0), (255, 0, 0))).decode())
    page.expect("a still background", (clip["count"], clip["problem"], clip["colors"]) == (1, None, ["480 272 F00 F00"]), clip)
    clip = ask("TFClip.make(made.noise).then((b) => look(b, [0]))")
    page.expect("the heaviest video fits in 6 MB", clip["size"] <= 6 * 1024 * 1024 and clip["count"] == 150 and clip["problem"] is None, clip)
    print(f"      the noise has {clip['size'] / 1048576:.1f} MB")
    for path in videos:
        ev(f"made.yours = new File([Uint8Array.from(atob('{base64.b64encode(Path(path).read_bytes()).decode()}'), (c) => c.charCodeAt(0))], 'yours', {{ type: 'video/mp4' }}); void 0")
        print("      " + path, ev("(async () => { const t = performance.now(); try { return JSON.stringify(await TFClip.make(made.yours).then((b) => look(b, [0]))) + ' ' + Math.round(performance.now() - t) + ' ms'; } catch (e) { return e.message; } })()"))

    # ---- the form
    click("#new")
    fill("e-name", "Volpe")
    page.expect("a monster can have two", rows() == "When it is Summoned|When it attacks", rows())
    give("summon", "long")
    wait(f"{row('summon')}.querySelector('progress') && {row('summon')}.querySelector('progress').value > 0")
    click("#e-form button[type=submit]")
    page.expect("no saving in the middle", "still being converted" in page.text("#e-message"), page.text("#e-message"))
    done("summon")
    page.expect("it says how long it is, and that the rest is not used", "5.0 seconds, with sound" in text("summon") and "Only the first 5 seconds" in text("summon"), text("summon"))
    page.expect("and the warning goes away", page.text("#e-message") == "", page.text("#e-message"))
    give("attack", "nothing")
    done("attack")
    page.expect("a file that is no video is explained", "This browser cannot read this video." in text("attack") and "Remove" not in text("attack"), text("attack"))
    give("attack", "long")
    wait(f"{row('attack')}.querySelector('progress') && {row('attack')}.querySelector('progress').value > 0")
    press("attack", "Cancel")
    ev("new Promise((r) => setTimeout(r, 1500))")
    page.expect("cancelled: as before", "Converting" not in text("attack") and "Remove" not in text("attack") and "cannot" not in text("attack"), text("attack"))
    give("attack", "short")
    done("attack")
    press("attack", "Remove")
    page.expect("removed", "Remove" not in text("attack") and "seconds" not in text("attack"), text("attack"))

    middle = f"Array.from({row('summon')}.querySelector('canvas').getContext('2d').getImageData(240, 136, 1, 1).data.slice(0, 3)).map((v) => (v > 200 ? 'F' : '0')).join('')"
    wait(f"{middle} === 'F00'")
    ev(f"{row('summon')}.querySelector('.clip-view').click()")
    page.expect("the preview plays", wait(f"{middle} === '0F0'", 10))
    ev(f"{row('summon')}.querySelector('.clip-view').click()")
    page.expect("and stops at a second click", wait(f"{middle} === 'F00' && !{row('summon')}.querySelector('.playing')", 10))

    click("#e-add")
    page.expect("an effect can have its own", rows() == "When it is Summoned|When it attacks|Effect 1", rows())
    give("effect-e1", "short")
    done("effect-e1")
    page.shot("clips-editor.png")
    page.shot("clips-editor-phone.png", 390, 844)
    ev("[...document.querySelectorAll('#e-scripts button')].find(b => b.textContent === 'Remove').click()")
    click("#e-add")
    page.expect("a removed effect takes its video with it", "seconds" not in text("effect-e1") and "Choose a video" in text("effect-e1"), text("effect-e1"))
    give("effect-e1", "short")
    done("effect-e1")
    fill("e-type", "spell")
    page.expect("a Spell has other moments", rows().startswith("When it is activated") and "Summoned" not in rows(), rows())
    fill("e-type", "monster")
    page.expect("back to a monster its video is still there", "5.0 seconds" in text("summon"), text("summon"))
    fill("e-name", "Volpe Rossa")
    click("#e-form button[type=submit]")
    wait("document.getElementById('editor').hidden")

    # ---- the patch, as it is downloaded
    ev("(() => { const zip = TFPatch.zip; TFPatch.zip = (files) => (window.saved = zip(files)); [...document.querySelectorAll('#patches button')].find(b => b.textContent === 'Download').click(); TFPatch.zip = zip; })()")
    patch = Path(tmp) / "patch.zip"
    patch.write_bytes(base64.b64decode(ev("(() => { let s = ''; for (let i = 0; i < saved.length; i += 9000) { s += String.fromCharCode(...saved.subarray(i, i + 9000)); } return btoa(s); })()")))
    with zipfile.ZipFile(patch) as z:
        names = sorted(n.split("/")[-1] for n in z.namelist())
        page.expect("the videos are in the folder of the card", names == ["card.toml", "effect-e1.clip", "effect-e1.lua", "summon.clip"], names)
        reader = native_reader(tmp)
        for name in z.namelist():
            if name.endswith(".clip"):
                clip = Path(tmp) / "a.clip"
                data = z.read(name)
                clip.write_bytes(len(data).to_bytes(4, "little") + data)
                read = subprocess.run([str(reader), "check", str(clip)], capture_output=True, text=True)
                count = int.from_bytes(data[8:12], "little")
                page.expect(f"the game reads every picture of {name.split('/')[-1]}", read.returncode == 0 and read.stdout.split() == ["1"] * (count + 1), read.stdout + read.stderr)

    ev("[...document.querySelectorAll('#cards button')].find(b => /^Edit /.test(b.ariaLabel || '') || b.textContent === 'Edit').click()")
    page.expect("the card is opened again with its videos", "5.0 seconds, with sound" in text("summon") and "without sound" in text("effect-e1"), text("summon") + text("effect-e1"))
    click("#e-form button[type=submit]")
    wait("document.getElementById('editor').hidden")
    same = ev("(() => { const zip = TFPatch.zip, old = saved; TFPatch.zip = (files) => (window.saved = zip(files)); [...document.querySelectorAll('#patches button')].find(b => b.textContent === 'Download').click(); TFPatch.zip = zip; return old.length === saved.length && old.every((x, i) => x === saved[i]); })()")
    page.expect("saved again without a change it is the same patch", same)

    ev("[...document.querySelectorAll('#patches button')].find(b => b.textContent === 'Remove').click()")
    wait("document.querySelectorAll('#patches li').length === 0")
    page.pick(patch)
    ev("[...document.querySelectorAll('#cards button')].find(b => /^Edit /.test(b.ariaLabel || '') || b.textContent === 'Edit').click()")
    page.expect("the patch is imported again with its videos", "5.0 seconds, with sound" in text("summon"), text("summon"))


    # ---- a Field Spell with a background made elsewhere: the editor keeps it
    other = Path(tmp) / "field.zip"
    one = base64.b64decode(ev("(async () => { const b = await TFClip.make(new File([Uint8Array.from(atob('%s'), (c) => c.charCodeAt(0))], 'a.png', { type: 'image/png' }), { background: true }); let s = ''; b.forEach((x) => { s += String.fromCharCode(x); }); return btoa(s); })()" % base64.b64encode(cards_check.png(48, 27, (0, 255, 0), (0, 255, 0))).decode()))
    with zipfile.ZipFile(other, "w") as z:
        z.writestr("prato/card.toml", 'id = "me.prato"\nname = "Prato"\ntype = "spell"\nsubtype = "field"\n')
        z.writestr("prato/field.clip", one)
    page.load()
    page.pick(other)
    ev("[...document.querySelectorAll('#cards button')].find(b => /^Edit Prato/.test(b.ariaLabel || '')).click()")
    page.expect("a background made elsewhere is kept", "Background of the field" in rows() and "A picture" in text("field"), rows())


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--shots")
    parser.add_argument("--video", action="append", default=[])
    args = parser.parse_args(argv)
    chrome = cdp_check.find_chrome()
    if chrome is None:
        print("NOT RUN: Chromium (set CHROME) is missing")
        return 2
    if args.shots:
        Path(args.shots).mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        site, lib = Path(tmp) / "site", cards_check.native_library(tmp)
        if lib is None or native_reader(tmp) is None:
            print("NOT RUN: gcc is missing or does not build the engine")
            return 2
        site.mkdir()
        build_demo.copy_pages(site)
        (site / "solo.js").write_text(cards_check.SHIM, encoding="utf-8")
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), cards_check.handler(site, lib))
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with cdp_check.browser(chrome, tmp) as cdp:
                cdp.sock.settimeout(240)
                cdp.call("Page.enable")
                cdp.call("DOM.enable")
                page = cards_check.Page(cdp, f"http://127.0.0.1:{server.server_port}/cards.html", args.shots)
                scenario(page, tmp, args.video)
        finally:
            server.shutdown()
    print("FAILED: " + "; ".join(page.failures) if page.failures else "all checks passed")
    return 1 if page.failures else 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
