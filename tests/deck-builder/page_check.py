#!/usr/bin/env python3
"""The deck builder of the card editor in a headless Chromium, with invented pictures and texts (made_up.py).

usage: page_check.py [--native] [--shots DIR]      as duel/release/browser-solo/cards_check.py, which runs these checks too"""
import base64
import gzip
import io
import json
import struct
import sys
import time
import zipfile
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parents[1] / "duel/release/browser-solo")]
import cards_check  # noqa: E402
import cdp_check  # noqa: E402
import made_up  # noqa: E402

CARD = 'schema = 1\nid = "deck.corvina"\nname = "Corvina"\ntype = "monster"\nabilities = ["effect"]\nattribute = "fire"\nrace = "beast"\nlevel = 4\natk = 1500\ndef = 1000\ndescription = "A fox."\n'


def builder(page, tmp):
    cdp, ev = page.cdp, page.cdp.eval
    wait = lambda condition: cdp_check.wait_for(cdp, condition)  # noqa: E731
    out = Path(tmp) / "builder"
    out.mkdir(exist_ok=True)

    def fill(i, value):
        ev(f"(() => {{ const e = document.getElementById('{i}'); e.value = {json.dumps(str(value))}; e.dispatchEvent(new Event('input', {{bubbles: true}})); e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")

    def search(typed):
        fill("d-search", typed)
        time.sleep(0.25)
        return page.text("#d-hits b").split("\n") if page.text("#d-hits b") else []

    def click(selector):
        ev(f"document.querySelector({json.dumps(selector)}).click()")

    def on(selector, kind, n=0):
        ev(f"document.querySelectorAll({json.dumps(selector)})[{n}].dispatchEvent(new MouseEvent('{kind}', {{bubbles: true, cancelable: true, detail: 1}}))")

    def give(selector, path):
        node = cdp.call("DOM.querySelector", nodeId=cdp.call("DOM.getDocument")["root"]["nodeId"], selector=selector)["nodeId"]
        cdp.call("DOM.setFileInputFiles", files=[str(path)], nodeId=node)

    def window():
        cdp.call("Emulation.setDeviceMetricsOverride", width=1440, height=900, deviceScaleFactor=1, mobile=False)

    def view(name, width=1440, height=900, scheme="light", phone=False):
        if not page.shots:
            return
        cdp.call("Emulation.setEmulatedMedia", features=[{"name": "prefers-color-scheme", "value": scheme}])
        cdp.call("Emulation.setDeviceMetricsOverride", width=width, height=height, deviceScaleFactor=2 if phone else 1, mobile=False)
        time.sleep(0.7)
        (Path(page.shots) / name).write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
        window()
        cdp.call("Emulation.setEmulatedMedia", features=[])

    count = lambda: (page.text("#d-count-main"), page.text("#d-count-extra"))  # noqa: E731
    hold = "(() => { const make = URL.createObjectURL; window.saved = []; URL.createObjectURL = (b) => { window.saved.push(b); return make.call(URL, b); }; HTMLAnchorElement.prototype.click = function () { window.savedAs = this.download; }; })()"

    # ---- the sites with the pictures and the texts: invented ones, never the real ones in a test. At first they cannot be reached.
    art, facts = Path(tmp) / "site/art", Path(tmp) / "site/facts"
    cdp.call("Page.addScriptToEvaluateOnNewDocument", source="window.TF_ART_URL = '/art/'; window.TF_FACTS_URL = '/facts/cardinfo.php'")
    at = lambda selector, x, y: json.loads(ev(f"JSON.stringify((() => {{ const c = document.querySelector({json.dumps(selector)}); return [...c.getContext('2d').getImageData({x} * c.width, {y} * c.height, 1, 1).data].slice(0, 3); }})())"))  # noqa: E731
    near = lambda a, b: all(abs(x - y) < 40 for x, y in zip(a, b))  # noqa: E731

    window()
    page.load()
    patch = out / "fox.zip"
    with zipfile.ZipFile(patch, "w") as z:
        z.writestr("corvina/card.toml", CARD)
    said = page.pick(patch)
    page.expect("the card of the tests is ready", "Ready" in page.text("#cards") and "Corvina" in page.text("#cards"), said + page.text("#cards"))

    # ---- no site: names only
    click("#new-deck")
    wait("!document.getElementById('deck').hidden && document.querySelectorAll('#d-hits li').length > 5")
    wait("!document.getElementById('d-no-facts').hidden")
    page.expect("it asks for no disc", "disc" not in ev("document.getElementById('deck').textContent").lower() and ".iso" not in ev("document.getElementById('deck').innerHTML"))
    page.expect("a card of mine and one of the game by name", search("corvina") == ["Corvina"] and search("mystical elf")[0] == "Mystical Elf", str(search("mystical elf")))
    page.expect("the characters of the game are there", ev("document.getElementById('d-character').options.length") == 125)
    click("#d-form button[type=submit]")
    page.expect("a deck needs a name", "Give the deck a name" in page.text("#d-error"), page.text("#d-error"))
    on("#d-hits .d-add", "click")
    on("#d-hits .d-hit", "dblclick")
    on("#d-hits .d-hit", "contextmenu")
    page.expect("+, two clicks and the right button add a copy each", count() == ("3", "0"), str(count()))
    on("#d-hits .d-hit", "contextmenu")
    page.expect("not a fourth", count() == ("3", "0") and "3 copies" in page.text("#d-said"), page.text("#d-said"))
    give("#d-file", make_file(out / "a.ydk", "#main\n24094653\n#extra\n!side\n"))
    wait("document.getElementById('d-said').textContent.includes('not here yet')")
    view("builder-names.png")

    # ---- pictures from the site, with names only
    dirty = lambda: click("#d-cancel") or click("#d-cancel")  # noqa: E731
    dirty()
    art.mkdir()
    (art / "manifest.json").write_text(json.dumps({"cards": {"4008": {"1": {"bestArt": "//none.invalid/x.png", "bestTCG": "en/8.png"}, "2": {"bestArt": "en/no.png"}}, "4007": {"1": {"bestArt": "/art/en/7.png"}},
                                                             "4011": {"1": {"bestArt": "en/lost.png"}}, "9999": {"1": {"bestArt": "en/no.png"}}}}), encoding="utf-8")
    (art / "en").mkdir()
    (art / "en/8.png").write_bytes(png(60, 86, (255, 0, 0)))
    (art / "en/7.png").write_bytes(png(60, 86, (0, 0, 255)))
    page.load()
    click("#new-deck")
    wait("!document.getElementById('deck').hidden && document.querySelectorAll('#d-hits li').length > 5")
    search("mystical elf")
    wait("!!document.querySelector('#d-hits .d-pic.drawn')")
    lost = "performance.getEntriesByType('resource').filter(e => e.name.includes('lost.png')).length"
    page.expect("without its text a card has its picture, whole", near(at("#d-hits .drawn canvas", .5, .02), (255, 0, 0)) and near(at("#d-hits .drawn canvas", .02, .98), (255, 0, 0)), str(at("#d-hits .drawn canvas", .5, .02)))
    for _ in range(3):
        on("#d-hits .d-add", "click")
    kept = "new Promise(r => { const q = indexedDB.open('tagforce-art', 1); q.onsuccess = () => { const g = q.result.transaction('index').objectStore('index').get('paths'); g.onsuccess = () => { q.result.close(); r(JSON.stringify(g.result.paths)); }; }; })"
    page.expect("only what the game can have is kept of the index", json.loads(ev(kept)) == {"4007": "/art/en/7.png", "4008": "en/8.png", "4011": "en/lost.png"}, ev(kept))
    search("ryu-kishin")
    wait(f"{lost} > 0")
    (art / "en/lost.png").write_bytes(png(60, 86, (0, 255, 0)))
    wait("!!document.querySelector('#d-hits [data-key=\"game:4011\"] .drawn')")
    page.expect("a picture that did not come is asked for again", near(at('#d-hits [data-key="game:4011"] canvas', .5, .6), (0, 255, 0)), "")
    search("mystical elf")
    (art / "manifest.json").unlink()

    # ---- the texts
    facts.mkdir()
    made_up.make(facts / "cardinfo.php")
    click("#d-again")
    wait("!document.getElementById('d-build').classList.contains('names')")
    page.expect("the deck stays, with what is known now", count() == ("3", "0") and "3 monsters" in page.text("#d-kinds") and ev("document.getElementById('d-no-facts').hidden"), page.text("#d-kinds"))
    search("blue-eyes white dragon")
    ev("document.querySelector('#d-hits .d-hit').dispatchEvent(new PointerEvent('pointerover', {bubbles: true, pointerType: 'mouse'}))")
    wait("document.querySelector('#d-front-face canvas') && document.querySelector('#d-front-face canvas').width === 432")
    wait("!!document.querySelector('#d-front-face canvas') && document.getElementById('d-front-name').textContent.startsWith('Blue')")
    page.expect("one of the game has the light of its rarity too, on its printed picture", ev("document.querySelectorAll('#d-front-face .light.r-ultra.printed > .light-foil').length") == 1 and ev("document.querySelectorAll('#d-hits .drawn > .light.r-ultra').length") >= 1)
    page.expect("the card in front is the printed one", near(at('#d-front-face canvas', .5, .02), (0, 0, 255)) and "text of today" in page.text("#d-front-today"), str(at('#d-front-face canvas', .5, .5)))
    page.expect("pointing at a card shows it", "ATK 3000   DEF 2500" in page.text("#d-front-stats") and "made up" in page.text("#d-front-text") and "Light Dragon, Level 8 · Normal" in page.text("#d-front-line"), page.text("#d-front"))
    wait("!!document.querySelector('#d-hits .d-pic.drawn')")

    # ---- the search
    search("")
    all_cards = page.text("#d-found")
    click("#d-chips [value=spell]")
    page.expect("only Spells", "Spell" in page.text("#d-hits li:nth-child(4) .muted") and page.text("#d-found") != all_cards, page.text("#d-found"))
    click("#d-chips [value=monster]")
    for i, v in (("d-f-attribute", "2"), ("d-f-level-min", "7"), ("d-f-atk-min", "1000")):
        fill(i, v)
    fill("d-sort", "atk")
    time.sleep(0.25)
    lines = ev("JSON.stringify([...document.querySelectorAll('#d-hits li')].map(l => [...l.querySelectorAll('.muted')].map(e => e.textContent)))")
    lines = json.loads(lines)
    attack = [int(line[1].split(" / ")[0]) for line in lines]
    page.expect("filters and order", len(lines) > 3 and all(line[0].startswith("Dark ") and int(line[0].split("Level ")[1]) >= 7 for line in lines) and attack == sorted(attack, reverse=True) and attack[-1] >= 1000 and "(3)" in page.text("#d-filters-count"), str(lines[:3]))
    click("#d-clear-filters")
    click("#d-chips [value=all]")
    found = search("draw a card")
    page.expect("the effects are searched, names first", len(search("draw card corvina")) == 0 and len(found) > 5 and search("dark magician")[0] == "Dark Magician" and search("a fox")[0] == "Corvina", str([search(x)[:2] for x in ("draw card corvina", "draw a card", "dark magician", "a fox")]))
    ev("document.getElementById('d-f-text').click()")
    page.expect("or only the names", len(search("made up for the tests")) == 0)
    ev("document.getElementById('d-f-text').click()")
    fill("d-sort", "name")
    search("")
    first = ev("document.querySelectorAll('#d-hits li').length")
    ev("(() => { const l = document.getElementById('d-hits'); l.scrollTop = l.scrollHeight; })()")
    wait(f"document.querySelectorAll('#d-hits li').length > {first}")

    # ---- stars
    search("polymerization")
    click("#d-hits .d-star")
    page.expect("a star, which adds no card", page.text("#d-hits .d-star")[0] == "★" and "has a star" in page.text("#d-said") and count()[0] == "3", page.text("#d-said") + str(count()))
    on("#d-hits .d-star", "dblclick")
    page.expect("nor do two clicks on it", count()[0] == "3", str(count()))
    search("corvina")
    on("#d-hits .d-hit", "click")
    click("#d-front .d-star")
    page.expect("the card in front has the same star as the list", page.text("#d-hits .d-star") == page.text("#d-front .d-star") == "★")
    search("")
    click("#d-starred")
    page.expect("only the cards with a star", page.text("#d-hits b").split("\n")[:3] == ["Corvina", "Polymerization"] and page.text("#d-found") == "2 cards", page.text("#d-hits b"))
    view("builder-stars.png")
    click("#d-chips [value=spell]")
    page.expect("together with a kind", page.text("#d-found") == "1 card", page.text("#d-found"))
    click("#d-hits .d-star")
    page.expect("it is still there to take back a slip", page.text("#d-hits .d-star") == "☆" and page.text("#d-found") == "1 card")
    click("#d-starred")
    click("#d-chips [value=all]")

    # ---- building
    search("polymerization")
    drag = """(from, to) => { const t = new DataTransfer(), send = (e, k) => e.dispatchEvent(new DragEvent(k, {bubbles: true, cancelable: true, dataTransfer: t}));
      const a = document.querySelector(from), b = document.querySelector(to); send(a, 'dragstart'); send(b, 'dragover'); send(b, 'drop'); send(document.body.contains(a) ? a : b, 'dragend'); }"""
    ev(f"({drag})('#d-hits li', '#d-table')")
    page.expect("dragging a card into the deck", count()[0] == "4", str(count()))
    ev(f"({drag})('#d-main .d-tile', '#d-hits')")
    page.expect("and out of it", count()[0] == "3", str(count()))
    click("#d-undo")
    page.expect("undo", count()[0] == "4", str(count()))
    click("#d-redo")
    page.expect("redo", count()[0] == "3", str(count()))
    on("#d-main .d-tile", "contextmenu")
    page.expect("the right button takes a copy out", count()[0] == "2", str(count()))
    fill("d-search", "corvina")
    ev("document.getElementById('d-search').dispatchEvent(new KeyboardEvent('keydown', {key: 'Enter', bubbles: true, cancelable: true}))")
    page.expect("Enter in the search adds the first one", count()[0] == "3", str(count()))
    search("")
    click("#d-chips [value=extra]")
    on("#d-hits .d-add", "click")
    page.expect("a Fusion Monster goes to the Extra Deck", count() == ("3", "1"), str(count()))
    click("#d-chips [value=all]")

    # ---- decks of other programs
    main = [n for n in range(4007, 4060) if str(n) in json.loads((made_up.SITE / "game_cards.json").read_text(encoding="utf-8"))]
    fusions = {int(line.split()[1]) for line in (made_up.SITE / "game_lists.txt").read_text(encoding="utf-8").splitlines() if line.startswith("fusion ")}
    word = lambda n: str(made_up.password(n))  # noqa: E731
    plain = [n for n in main if n not in fusions][:15]
    some = sorted(fusions)[:6]
    ydk = "#created by me\n#main\n" + "".join((word(n) + "\n") * 3 for n in plain) + "99999999\n#extra\n" + "".join(word(n) + "\n" for n in some) + "!side\n" + word(4837) + "\n"
    give("#d-file", make_file(out / "b.ydk", ydk))
    wait("document.getElementById('d-said').textContent.includes('from b.ydk')")
    page.expect("a .ydk gives its deck and names what is not there", count() == ("45", "6") and "51 cards from b.ydk. 1 not in the game, left out: 99999999" in page.text("#d-said") and "Ready" not in page.text("#d-state"), str(count()) + page.text("#d-said"))
    fill("d-character", 6)
    fill("d-name", "Fox deck")
    on("#d-main .d-tile", "click")
    wait("!document.getElementById('d-front-cover').hidden")
    chosen = page.text("#d-front-name")
    page.expect("the box has the best card until one is chosen", ev("document.getElementById('d-cover').value") == "" and page.text("#d-front-cover") == "Use as cover", page.text("#d-front-cover"))
    click("#d-front-cover")
    page.expect("the card in front goes on the box", page.text("#d-front-cover") == "Cover of the deck" and ev("(o => o.selectedOptions[0].textContent)(document.getElementById('d-cover'))") == chosen, chosen)
    page.expect("ready when somebody plays it", page.text("#d-state") == "Ready" and "Chazz Princeton · part 1, 2, 3 · 1 May to 31 December" in page.text("#d-who"), page.text("#d-why") + page.text("#d-who"))
    fill("d-to-month", "06")
    page.expect("a month has its days", ev("document.getElementById('d-to-day').options.length") == 30 and "Part 2 and 3" in page.text("#d-days"), page.text("#d-days"))
    ev(hold)
    click("#d-send")
    text = ev("window.saved[window.saved.length - 1].text()")
    page.expect("it is exported as it came", ev("window.savedAs") == "fox-deck.ydk" and sorted(w for w in text.split() if w.isdigit()) == sorted([word(n) for n in plain] * 3 + [word(n) for n in some]) and text.index("#extra") > text.index("#main"), text[:200])
    ev("document.getElementById('d-settings').open = false")
    click("#d-draw")
    page.expect("a hand of five", ev("document.getElementById('d-hand').open && document.querySelectorAll('#d-hand-cards .d-tile').length") == 5)
    view("builder-hand.png")
    click("#d-hand-close")
    page.expect("every card is in view", ev("(() => { const t = document.getElementById('d-table'); return t.scrollHeight <= t.clientHeight + 1; })()"), str(ev("[document.getElementById('d-table').scrollHeight, document.getElementById('d-table').clientHeight].join()")))
    ev("document.querySelector('#d-main .d-tile').focus()")
    ev("document.activeElement.dispatchEvent(new KeyboardEvent('keydown', {key: 'ArrowRight', bubbles: true, cancelable: true}))")
    page.expect("the arrows go through the deck", ev("[...document.querySelectorAll('#d-main .d-tile')].indexOf(document.activeElement)") == 1)
    ev("document.activeElement.dispatchEvent(new KeyboardEvent('keydown', {key: 'Delete', bubbles: true, cancelable: true}))")
    page.expect("Delete takes one out and stays there", count()[0] == "44" and ev("[...document.querySelectorAll('#d-main .d-tile')].indexOf(document.activeElement)") == 1, str(count()))
    search("corvina")
    on("#d-hits .d-add", "click")
    search("")
    view("builder.png")
    view("builder-dark.png", scheme="dark")
    view("builder-small.png", 1100, 720)
    ev("document.querySelector('.d-filters').open = true")
    view("builder-filters.png", scheme="dark")
    ev("document.querySelector('.d-filters').open = false; document.getElementById('d-settings').open = true")
    view("builder-settings.png")
    ev("document.getElementById('d-settings').open = false")
    click("#d-tab-table")
    view("builder-phone.png", 390, 844, phone=True)
    click("#d-tab-search")
    ev("document.querySelector('#d-front').classList.add('open')")
    view("builder-phone-search.png", 390, 844, phone=True)
    ev("document.querySelector('#d-front').classList.remove('open')")
    page.expect("nothing is wider than the page", ev("document.documentElement.scrollWidth <= innerWidth"))

    # ---- saved, opened again, copied
    click("#d-form button[type=submit]")
    wait("document.querySelectorAll('#decks article').length === 1")
    page.expect("the deck is in the list and in the patch", "Chazz Princeton, part 1, 2, 3, 1 May to 30 June" in page.text("#decks") and "Ready" in page.text("#decks") and "1 deck of a character" in page.text("#patches"), page.text("#decks") + page.text("#patches"))
    page.load()
    (facts / "cardinfo.php").unlink()
    click("#decks [aria-label='Edit Fox deck']")
    wait("!document.getElementById('deck').hidden && document.getElementById('d-count-main').textContent === '45'")
    wait("document.getElementById('d-kinds').textContent.includes('monsters')")
    page.expect("the stars are remembered, and the list begins with all cards", ev("localStorage.getItem('tagforce.stars')") == '["own:deck.corvina"]' and ev("document.getElementById('d-starred').getAttribute('aria-pressed')") == "false")
    page.expect("the card on the box is remembered", ev("(o => o.selectedOptions[0].textContent)(document.getElementById('d-cover'))") == chosen, chosen)
    page.expect("the texts are remembered", ev("document.getElementById('d-no-facts').hidden") and count() == ("45", "6"), page.text("#d-kinds"))
    wait("document.querySelectorAll('#d-main .d-pic.drawn').length === 45")
    click("#d-cancel")
    ev("[...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('fox')).querySelector('input').click()")
    wait("document.getElementById('decks').textContent.includes('Ready')")
    click("#decks [aria-label='Edit Fox deck']")
    wait("!!document.querySelector('#d-main .gone')")
    page.expect("a card of a patch that is off is still in the deck, marked", count()[0] == "45", str(count()))
    click("#d-cancel")
    ev("[...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('fox')).querySelector('input').click()")
    click("#decks [aria-label='Copy Fox deck']")
    wait("!document.getElementById('deck').hidden && document.getElementById('d-name').value === 'Copy of Fox deck'")
    fill("d-character", 4)
    click("#d-form button[type=submit]")
    wait("document.querySelectorAll('#decks article').length === 2")
    page.expect("the same cards for another character", "Chumley Huffington" in page.text("#decks") and "Chazz Princeton" in page.text("#decks"), page.text("#decks"))
    for _ in range(2):
        click("#decks [aria-label^=Edit]")
        wait("!document.getElementById('deck').hidden")
        click("#d-delete")
        click("#d-delete")
        wait("document.getElementById('deck').hidden")
    wait("document.querySelectorAll('#decks article').length === 0")
    ev("[...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('fox')).querySelector('[aria-label^=Remove]').click()")
    wait("!document.getElementById('patches').textContent.includes('fox')")
    cdp.call("Emulation.clearDeviceMetricsOverride")


def archive(files):
    """An EHP archive."""
    head, body, at = b"", b"", 16 + 8 * len(files)
    for name in files: at += len(name) + 1 + 4
    where = 16 + 8 * len(files)
    for name, data in files.items():
        head += struct.pack("<II", where, at + len(body))
        where += len(name) + 5
        body += data + bytes(-len(data) % 16)
    return b"EHP\x03" + struct.pack("<III", 0, 0, len(files)) + head + b"".join(n.encode() + b"\0" + struct.pack("<I", len(d)) for n, d in files.items()) + body


def small_bank():
    """The music of the game as far as disc.js reads it -> (the list of the sounds, psp_snddat.bin): 40 groups of one sound, each with a RIFF file of its own length; track 3 is group 17."""
    groups, body, at = 40, b"", []
    for i in range(groups):
        song = tune(i + 1)
        at.append((len(body), 16 + len(song)))
        body += bytes(12) + struct.pack("<I", len(song)) + song + bytes(-len(song) % 16)
    head = struct.pack("<IIHHHHHH4I4I", 0x53444853, 0, 0x21, 0, groups, 5, 0, 0, *[0] * 8) + bytes(8 * (groups + 5))
    return (b"SHDS" + bytes(12) + head + b"".join(struct.pack("<4I", 0, 0, size, 0) for _, size in at) + b"".join(struct.pack("<I", x) for x, _ in at) + struct.pack(f"<{groups}H", *range(groups)), body)


def tune(frames):
    """An ATRAC3+ file of silence: each frame says at once that it has no channels. It repeats from sample 1000 on."""
    block = 0x178
    chunk = lambda name, d: name + struct.pack("<I", len(d)) + d  # noqa: E731
    form = struct.pack("<HHIIHH", 0xFFFE, 2, 44100, 16021, block, 0) + struct.pack("<HHI", 34, 2048, 3) + bytes.fromhex("bfaa23e958cb7144a119fffa01e4ce62") + bytes(12)
    loop = struct.pack("<9I", 0, 0, 22676, 60, 0, 0, 0, 1, 24) + struct.pack("<6I", 0, 0, 1000, 2048 * frames - 1, 0, 0)
    body = b"WAVE" + chunk(b"fmt ", form) + chunk(b"fact", struct.pack("<3I", 2048 * frames, 0, 0)) + chunk(b"smpl", loop) + chunk(b"data", (b"\x60" + bytes(block - 1)) * (frames + 1))
    return b"RIFF" + struct.pack("<I", len(body)) + body


def small_disc():
    """The files of a disc with an invented card database (the numbers and names of game_cards.json) and one picture: what disc.js reads."""
    names = {int(k): v for k, v in json.loads((made_up.SITE / "game_cards.json").read_text(encoding="utf-8")).items()}
    prop, ids, passwords, index, name_text, text = [bytes(8)], [0] * 2958, [0], [(0, 0)], bytearray(2), bytearray(2)
    for i, n in enumerate(sorted(names), 1):
        ids[n - 4000] = i
        prop.append(struct.pack("<II", n | (123 << 13) | (45 << 22), 1 | 1 << 4 | 4 << 8 | 11 << 15))      # an Effect Monster, LIGHT, Level 4, Beast, 1230 / 450
        passwords.append(10000000 + i)
        index.append((len(name_text), len(text)))
        name_text += (names[n] + "\0").encode("utf-16-le")
        text += (f"From the disc, {n}.\0").encode("utf-16-le")
    files = {"CARD_Prop.bin": b"".join(prop), "CARD_IntID.bin": struct.pack("<2958H", *ids), "CARD_Pass.bin": struct.pack(f"<{len(passwords)}I", *passwords),
             "CARD_Indx_E.bin": b"".join(struct.pack("<II", *x) for x in index), "CARD_Name_E.bin": bytes(name_text), "CARD_Desc_E.bin": bytes(text)}
    info = archive(files)
    slots = len(names) + 1
    red = struct.pack("<IHH", 0, 0xF800, 0) * 512
    art = b"CIP\x1a" + struct.pack("<IIIIIIII", 0, 0, 0, 0, 4007, 6957, 0x30, 2)
    art += bytes(0x800 - len(art)) + (bytes(0x80) + red[:4096 - 0x80]) * slots + red
    # two decks inside the program, and who plays them: character 2 the first one on 2 to 5 June of the first part and the other on the other days; in the second part the first one
    deck = lambda main, more: bytes(8) + struct.pack(f"<H{len(main)}H", len(main), *main) + struct.pack(f"<H{len(more)}H", len(more), *more) + bytes(2)  # noqa: E731
    said = ["", "Heroes", "Others"]
    at = [2 * sum(len(x) + 1 for x in said[:i]) for i in range(3)]
    names_of = struct.pack("<6I", 3, 12, 24, *at) + "".join(x + "\0" for x in said).encode("utf-16-le")
    program = b"\x7fELF EHP" + bytes(4001) + archive({"recipe_name_e.bin": names_of, "RCP001.ydc": deck([4007] * 3 + [4100] * 37, [4021]), "RCP002.ydc": deck([4007] * 41, [])}) + bytes(500)
    # the models of the students: 111 of 6 bytes, number 50 is made of the head 10 and a body of the second colour
    program += b"".join(struct.pack("<BBHBB", 0x29 + i, 4 if i < 6 else 0, 0xD2 if i == 9 else 0x3E8, 0, 0) for i in range(111))
    play = lambda *lines: b"".join(struct.pack("<8H", *x) for x in lines) + bytes(16)  # noqa: E731
    first = archive({"Scr001Deck.bin": play((2, 2, 2, 5, 0, 0, 0, 1), (0, 0, 0, 0, 0, 0, 0, 2)), "Scr002Deck.bin": play(), "Scr001GG.bin": struct.pack("<9H", 7, 1, 9, 0, 1, 3, 0, 0, 0)})
    people = {"gmodule/libfield.prx": small_module(), "field/sd/sd_03.gim": sheet((30, 0, 0)), "field/sd/heads.gim": sheet((0, 0, 30)), "field/sd/bodies.gim.gz": gzip.compress(sheet((9, 9, 9), (0, 30, 0)))}
    shelf, names = small_shop()
    return {**people, "gmodule/libshop.prx": shelf, "shop/all_e.ehp": names, "duelsys/cardinfo_eng.ehp": info, "card/cardh_e.cip": art, "field/bustup/bu_jdi.ehp.gz": gzip.compress(small_figure()),
            "field/map/bg_01_01.ehp": small_room(), "../SYSDIR/BOOT.BIN": program + small_bank()[0], "snd/psp_snddat.bin": small_bank()[1], "script/st01_t01_brain.ehp": first, "script/st02_t01_brain.ehp": archive({"Scr001Deck.bin": play((0, 0, 0, 0, 0, 1, 0, 1))})}


def sheet(*colours):
    """A GIM of 512 x 256 with a palette for each colour: every column of 51 pixels is a step lighter; the lower half has the first bit of blue too."""
    pixels = b"".join(bytes(x // 51 + 16 * (y >= 50) for x in range(512)) for y in range(256))
    palettes = [b"".join(struct.pack("<4B", *(min(255, c * (i % 16 + 1)) for c in colour), 255) for i in range(256)) for colour in colours]
    def block(number, form, w, h, bits, parts):
        listed = struct.pack(f"<{len(parts)}I", *(64 + sum(len(p) for p in parts[:i]) for i in range(len(parts))))
        body = struct.pack("<HHHHHHHHHH", 48, 0, form, 0, w, h, bits, 16, 1, 2) + bytes(4) + struct.pack("<II", 48, 64) + bytes(10) + struct.pack("<HHH", len(parts), 3, 1)
        body += listed + bytes(64 - 48 - len(listed)) + b"".join(parts)
        return struct.pack("<HHIII", number, 0, 16 + len(body), 0, 16) + body
    blocks = block(5, 3, 256, 1, 32, palettes) + block(4, 5, 512, 256, 8, [pixels])
    return b"MIG.00.1PSP\0" + bytes(4) + struct.pack("<HHIII", 2, 0, 16 + len(blocks), 16, 16) + struct.pack("<HHIII", 3, 0, 16 + len(blocks), 16, 16) + blocks


def small_shop():
    """libshop.prx as far as disc.js reads it: one segment, the 48 packs with their lists and, 1060 bytes behind them, the cards of a cycle; and the names of the packs, in the archive of the shop."""
    data, at = bytearray(0x3000), 0x900
    for i in range(48):
        rows = []
        for k, n in enumerate((6, 3, 2, i % 2)):
            rows.append((at + 0x40 if n else 0, n))
            data[at:at + 2 * n] = struct.pack(f"<{n}H", *range(4007 + 20 * k + i, 4007 + 20 * k + i + n))
            at += 2 * n
        at = at + 3 & ~3
        struct.pack_into("<BBHHHI", data, 0x200 + 12 * i, 2 | 5 << 2, 0, 0, 150 + i, 3, at + 0x40)
        data[at:at + 32] = b"".join(struct.pack("<II", *r) for r in rows)
        at += 32
    struct.pack_into("<4H", data, 0x200 + 0x424, 0, 14, 4, 2)
    head = bytearray(0x100)
    struct.pack_into("<I", head, 28, 0x34)
    struct.pack_into("<HH", head, 42, 32, 1)
    struct.pack_into("<8I", head, 0x34, 1, 0x100, 0x40, 0, len(data), len(data), 6, 16)
    texts, places = b"", []
    for i in range(48):
        for t in (f"Shelf {i + 1}", f"Words\nof {i + 1}", "Others"):
            places.append(len(texts))
            texts += t.encode("utf-16-le") + b"\0\0"
    return bytes(head + data), archive({"pack_str_e.bin": struct.pack("<I", 4 + 4 * len(places)) + struct.pack(f"<{len(places)}I", *places) + texts, **{f"pack_tex{i:02d}.gim": sheet((200, 2 * i, 0)) for i in range(3)}})


def small_module():
    """libfield.prx as far as disc.js reads it: one segment, the names of the files of the people and where each step lies in a sheet."""
    start, first = 0x08804000, 160
    m = bytearray(first + 0x39000)
    m[:4] = b"\x7fELF"
    struct.pack_into("<I", m, 28, 52); struct.pack_into("<HH", m, 42, 32, 1)
    struct.pack_into("<IIIII", m, 52, 1, first, 0, 0, len(m) - first)
    free = [0x0883D800 - 0x1000]
    def put(address, data): m[first + address - start:first + address - start + len(data)] = data
    def text(s): at = free[0]; put(at, s.encode() + b"\0"); free[0] += len(s) + 1 + 3 & ~3; return at - start  # noqa: E702
    put(0x0883B660, b"bu_jdi.ehp.gz\0")
    names = [text(f"sd_{i + 1:02}.gim") for i in range(60)]
    table = free[0]; put(table, struct.pack("<60I", *names)); free[0] += 240
    put(0x0883C5B4, struct.pack("<4I", 0, 60, text("field/sd"), table - start))
    for i, (key, name) in enumerate(((1, "heads.gim"), (2, "bodies.gim.gz"))):
        put(0x0883BEB8 + 40 * (i + 1), struct.pack("<3I", key, text("field/sd"), text(name)))
    put(0x08834B34, b"".join(struct.pack("<2i", 51 * (2 * pair + (step > 0)), 0) for pair in range(4) for step in range(7)))
    put(0x08834C14, b"".join(struct.pack("<2i", 51 * column, 0) for column in range(5) for step in range(7)))
    put(0x08834D30, bytes(105))
    return bytes(m)


def small_figure():
    """A big figure as the game keeps them: one green square of 64 x 64 at 100, 50 of the screen, that comes in the third frame."""
    head = 16 + 48
    movie = struct.pack("<8i", 30, 0, 2, 0, 0, 9600, 0, 5440)
    commands = struct.pack("<iHHHH", -1, 0, 0xFFFF, 0, 2) + struct.pack("<iHHHH", 0, 0, 1, 0, 20)
    # a shape: its place and scale, one mesh of four vertices, a track without keys; 1280 twips are 64 pixels
    mesh = struct.pack("<6I", 0xFFFFFF, 0xFF, 0x12000102, 0xFFFF0000, 0, 4 << 16 | 4)
    corners = b"".join(struct.pack("<hhhhh", u, v, u, v, 0) for u, v in ((0, 2047), (2047, 2047), (0, 0), (2047, 0)))
    track = struct.pack("<9f4H", 1, 0, 0, 1, 1500, 1000, 1, 1, 1, 0, 0, 0, 0)
    shape = struct.pack("<i3f5i", 0, 500, 0, 1280 / 2047, 48, len(mesh), 48 + len(mesh), len(corners), 48 + len(mesh) + len(corners)) + bytes(12)
    shape += mesh + corners + struct.pack("<i", 4) + track
    at = [head, head + len(movie), head + len(movie) + len(commands)]
    chars = at[2] + -at[2] % 16
    textures = chars + len(shape)
    ehf = b"EHF\x1a" + bytes(12) + struct.pack("<11i", at[0], 0, 0, 0, at[1], len(commands), chars, 0, textures, 16, 0) + bytes(4)
    ehf += movie + commands + bytes(chars - at[2]) + shape + b"body0001" + bytes(8)
    pixels = struct.pack("<I", 0xFF00FF00) * 64 * 64
    image = struct.pack("<HHIII", 4, 0, 16 + 64 + len(pixels), 0, 16) + struct.pack("<HHHHHHHHHHIIII", 48, 0, 3, 0, 64, 64, 32, 16, 8, 2, 0, 0, 64, 0) + bytes(64 - 36) + pixels
    gim = b"MIG.00.1PSP\0" + bytes(4) + struct.pack("<HHIII", 2, 0, 16 + len(image), 16, 16) + struct.pack("<HHIII", 3, 0, 16 + len(image), 16, 16) + image
    return archive({"body.ehf": ehf, "body0001.gim": gim})


def small_room():
    """A room of 6 x 4 cells: a red floor of two triangles, and one cell, 5 0, where nobody can stand."""
    corner = lambda x, z: struct.pack("<2f4B6h", 0, 0, 255, 0, 0, 255, 0, 32767, 0, x, 0, z)  # noqa: E731
    verts = b"".join(corner(x, z) for x, z in ((-24576, -16384), (-24576, 16384), (24576, -16384), (24576, 16384)))        # times 2 are 3 x 2 units
    head = 0x60
    draws = struct.pack("<3I", 4, 4, 0) + bytes(4)
    layer = lambda on: struct.pack("<IiII4B4bII", on, -1, 0, 0xFFFFFFFF, 7, 0, 255, 0, 0, 2, 3, 0, 0, 0)  # noqa: E731
    mats = struct.pack("<5If", 0, 0, 0, 0, 0, 0) + layer(3) + layer(0) * 3 + struct.pack("<i2H4B", -1, 1, 0, 0, 0, 0, 0)
    prims = struct.pack("<8Hi2H", *[0xFFFF] * 8, 0x15F, 1, 0)
    at = [head]
    for part in (draws, verts, mats, prims):
        at.append(at[-1] + len(part))
    matrix = struct.pack("<16f", 2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 1)
    model = struct.pack("<16I", 0x534D4754, at[0], at[1], at[2], 0, at[3], 0, 0, at[4], at[4], 1, 0, 1, 0, 0, 0) + bytes(head - 64) + draws + verts + mats + prims + matrix
    grid = b"".join(struct.pack("<3f", -1.5 + 0.5 * x, 0, -1 + 0.5 * z) for z in range(5) for x in range(7))
    ground = struct.pack("<6H2I", 35, 7, 5, 24, 6, 4, 20, 20 + len(grid)) + grid + bytes([1] * 5 + [0] + [1] * 18)
    return archive({"bg_01_01.tms": model, "bg_01_01.hmp": ground})


def small_iso(files):
    """An ISO 9660 image with these files under PSP_GAME/USRDIR."""
    sector = 2048
    record = lambda name, lba, size, folder: (lambda n: struct.pack("<BBIIII7sBBBHHB", 33 + len(n) + (1 - len(n) % 2), 0, lba, 0, size, 0, bytes(7), 2 if folder else 0, 0, 0, 1, 0, len(n)) + n + bytes(1 - len(n) % 2))(name.encode())  # noqa: E731
    pad = lambda b: b + bytes(-len(b) % sector)  # noqa: E731
    files = {("PSP_GAME/USRDIR/" + k).replace("USRDIR/../", ""): v for k, v in files.items()}
    folders = [""] + sorted({"/".join(k.split("/")[:i]) for k in files for i in range(1, k.count("/") + 1)}, key=lambda f: (f.count("/"), f))
    place = {f: 18 + i for i, f in enumerate(folders)}
    at, body = 18 + len(folders), b""
    for name, data in files.items():
        place[name] = at + len(body) // sector
        body += pad(data)
    volume = bytearray(sector)
    volume[:6] = b"\x01CD001"
    volume[156:156 + 34] = record("\0", 18, sector, True)
    out = bytes(16 * sector) + bytes(volume) + bytes(sector)
    for f in folders:
        inside = [x for x in place if x and "/".join(x.split("/")[:-1]) == f]
        out += pad(b"".join(record(x.split("/")[-1] + ("" if x in folders else ";1"), place[x], sector if x in folders else len(files[x]), x in folders) for x in inside))
    return out + body


def disc(page, tmp):
    """The author's own disc: texts, values and pictures of the game's cards in the builders."""
    cdp, ev = page.cdp, page.cdp.eval
    wait = lambda condition: cdp_check.wait_for(cdp, condition)  # noqa: E731

    def give(name, data):
        path = Path(tmp) / name
        path.write_bytes(data)
        node = cdp.call("DOM.querySelector", nodeId=cdp.call("DOM.getDocument")["root"]["nodeId"], selector="#disc")["nodeId"]
        cdp.call("DOM.setFileInputFiles", files=[str(path)], nodeId=node)

    def figure():
        return ev("(async () => { const g = TFView.bust(await TFDisc.bust('jdi')).getContext('2d'); return [[110, 60], [90, 60]].map((p) => String(g.getImageData(...p, 1, 1).data)).join('|'); })()")

    page.load()
    wait("document.getElementById('disc-said').textContent.startsWith('Optional')")
    give("other.iso", bytes(60000))
    wait("document.getElementById('disc-said').textContent.includes('not an .iso')")
    page.expect("another file is refused, with the reason", ev("document.getElementById('disc-drop').hidden"), page.text("#disc-said"))
    give("game.iso", small_iso(small_disc()))
    wait("document.getElementById('disc-said').textContent.startsWith('Your disc is used')")
    page.load()
    wait("document.getElementById('disc-said').textContent.startsWith('Your disc is used')")
    got = ev("(async () => { const f = await TFDisc.facts(), c = f.cards.get(4007), i = await TFDisc.image(4007), k = document.createElement('canvas').getContext('2d'); k.drawImage(i, 0, 0); return [f.cards.size > 2000, c.description, c.atk, c.def, String(c.head), f.byPassword.get(c.password), i.width, String(k.getImageData(40, 40, 1, 1).data)].join('|'); })()")
    page.expect("it is there after the page is loaded again, with texts, values and pictures", got == "true|From the disc, 4007.|1230|450|1,0,11,1,4,1,0,0|4007|78|255,0,0,255", got)
    got = ev("(async () => { const t = await TFDisc.track(3), none = await TFDisc.track(24); let why = ''; try { await TFTune.play(3); } catch (e) { why = e.message; } return [new TextDecoder().decode(t.slice(0, 4)), t.length, none, TFTune.number(), why].join('|'); })()")
    plays = ev("Boolean(TF_AT3)")                          # a site that is built has the decoder
    ev("TFTune.stop()")
    page.expect("the music of the game is kept and plays; without the decoder the page says so", got == f"RIFF|{len(tune(18))}||" + ("3|" if plays else "0|This copy of the editor cannot play the music of the game."), got)
    page.expect("a figure of the game is put together from its pieces", figure() == "0,255,0,255|0,0,0,0", figure())
    look = lambda who: ev(f"""(async () => {{ const s = await TFDisc.sprite({who}); if (!s) {{ return 'none'; }} const at = (d, step, x, y) => String(s(d, step).getContext('2d').getImageData(x, y, 1, 1).data.slice(0, 3));
      return [[1, undefined], [3, 0], [5, undefined], [7, undefined]].map(([d, step]) => at(d, step, 25, 40) + ';' + at(d, step, 25, 90)).join('|'); }})()""")  # noqa: E731
    page.expect("people of the map: one sheet for each, by where he looks and by his step", look(2) == "30,0,0;30,0,0|120,0,0;120,0,0|150,0,0;150,0,0|210,0,0;210,0,0", look(2))
    page.expect("and the students, a head and a body in their colours", look(50) == "0,0,30;0,30,0|0,0,60;0,60,0|0,0,60;0,60,0|0,0,30;0,30,0", look(50))
    page.expect("the player has none on this disc", look(0) == "none" and ev("TFDisc.people()"), look(0))
    ev("TFCreator.go('styles')")
    wait("document.querySelector('[aria-label=\"Edit Jaden Yuki\"] canvas:not([hidden])') !== null")
    page.expect("what the player can wear is seen", ev("String(document.querySelector('[aria-label=\"Edit Jaden Yuki\"] canvas').getContext('2d').getImageData(50, 100, 1, 1).data)") == "30,0,0,255" and ev("document.querySelectorAll('#styles article').length") == 53, "")
    ev("TFCreator.go('cards')")
    # ---- the decks of the game
    pick = lambda i, value: ev(f"(() => {{ const e = document.getElementById('{i}'); e.value = '{value}'; e.dispatchEvent(new Event('input', {{bubbles: true}})); e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")  # noqa: E731
    ev("document.getElementById('new-deck').click()")
    wait("!document.getElementById('deck').hidden")
    page.expect("no decks before he is chosen", ev("document.getElementById('d-real').hidden"), "")
    pick("d-character", 2)
    wait("document.querySelectorAll('#d-real-list li').length === 3")
    real = page.text("#d-real-list li")
    page.expect("the decks he has in the game, with their days", all(w in real for w in ("Heroes", "Part 1, 2 June to 5 June", "Others", "Part 1, the other days", "Part 2 and 3, the other days")), real)
    ev("document.querySelector('#d-real-list button').click()")
    page.expect("one of them is the beginning of a new deck", page.text("#d-count-main") + page.text("#d-count-extra") == "401" and ev("document.getElementById('d-name').value") == "Heroes" and ev("document.getElementById('d-from-day').value + document.getElementById('d-to-month').value") == "206"
                and ev("[1, 2, 3].map((p) => document.getElementById('d-part-' + p).checked).join()") == "true,false,false", page.text("#d-count-main") + page.text("#d-who"))
    page.shot("deck-real.png")
    pick("d-character", 3)
    wait("document.getElementById('d-real').hidden")
    page.load()
    wait("document.getElementById('disc-said').textContent.startsWith('Your disc is used')")
    page.expect("the deck builder leaves the disc where it is", ev("TFDisc.decks(2).then((d) => d.length)") == 3, "")
    ev("document.getElementById('disc-drop').click()")
    wait("document.getElementById('disc-said').textContent.startsWith('Optional')")
    packed = io.BytesIO()
    with zipfile.ZipFile(packed, "w", zipfile.ZIP_DEFLATED) as z:
        for name, data in small_disc().items():
            z.writestr(("workspace/USRDIR/" + name).replace("USRDIR/../", ""), data)
    give("project.pspstudio", packed.getvalue())
    wait("document.getElementById('disc-said').textContent.startsWith('Your disc is used')")
    page.expect("a .zip of the same files does as well", ev("TFDisc.facts().then((f) => f.cards.size > 2000)") and figure() == "0,255,0,255|0,0,0,0", page.text("#disc-said"))
    # ---- the booster packs of the game: what is in them, and one of them changed
    page.expect("the 48 packs of the shop", ev("TFDisc.packs().then((l) => l.length + l[1].name + l[1].message + l[1].price + l[1].slots + l[1].list.map((x) => x.length))") == "48Shelf 2Words of 215156,3,2,1", ev("TFDisc.packs().then((l) => JSON.stringify(l[1]))"))
    ev("TFCreator.go('packs'); document.getElementById('edit-pack').click()")
    wait("document.querySelectorAll('.g-pack').length === 48")
    wait("document.querySelector('.g-pack img') !== null")
    page.expect("with what they have", ev("document.querySelector('.g-pack').textContent") == "Shelf 1150 DP, 5 cards a pack6 Common, 3 Rare, 2 Super", ev("document.querySelector('.g-pack').textContent"))
    page.shot("pack-pick.png")
    ev("document.querySelectorAll('.g-pack')[1].click()")
    wait("!document.getElementById('pack').hidden && !document.querySelector('.g-pick')")
    page.expect("its form has all of it", ev("[document.getElementById('p-name').value, document.getElementById('p-price').value, document.getElementById('p-count').textContent, document.getElementById('p-state').textContent, document.getElementById('p-odds-rare').value].join()") == "Shelf 2,151,6 Common · 3 Rare · 2 Super Rare · 1 Ultra Rare,Ready,14", ev("document.getElementById('p-count').textContent + document.getElementById('p-why').textContent"))
    page.shot("pack-of-game.png")
    ev("(() => { const e = document.getElementById('p-name'); e.value = 'Mine now'; e.dispatchEvent(new Event('input', { bubbles: true })); document.getElementById('p-form').requestSubmit(); })()")
    wait("document.getElementById('pack').hidden")
    page.expect("it is among my packs", "Of the game, changed. 151 DP" in page.text("#packs"), page.text("#packs"))
    made = json.loads(ev("""JSON.stringify((() => { const b = GC.buildPacks(GC.shopPacks([{ ...TFPackEditor.ofGame({ number: 7, name: "A", price: 1, slots: 1, list: [[4007], [], [], []] }), id: "a.b" }], []).packs); return [b[12 + 19], b[12 + 41]]; })())"""))
    page.expect("the game is told whose place it takes", made == [6, 7], str(made))
    ev("document.getElementById('edit-pack').click()")
    wait("document.querySelectorAll('.g-pack').length === 48")
    page.expect("the list says which one is changed", ev("document.querySelectorAll('.g-pack')[1].textContent").endswith("Changed"), "")
    ev("document.querySelectorAll('.g-pack')[1].click()")
    wait("!document.getElementById('pack').hidden")
    page.expect("the changed one opens again", ev("document.getElementById('p-name').value") == "Mine now" and page.text("#p-delete") == "Undo the changes", page.text("#p-delete"))
    ev("document.getElementById('p-delete').click(); document.getElementById('p-delete').click()")
    wait("document.getElementById('pack').hidden && document.querySelectorAll('#packs article').length === 0")
    ev("document.getElementById('new-person').click()")
    wait("document.querySelectorAll('#w-stand-in option').length === 2")
    ev("""(() => { const s = document.getElementById('w-stand-in'); s.value = 'jdi'; s.onchange(); })()""")
    wait("String(document.getElementById('w-screen').getContext('2d').getImageData(300, 200, 1, 1).data) === '0,255,0,255'")
    page.expect("a .zip with the program has the decks too", ev("TFDisc.decks(2).then((d) => d.length)") == 3, "")
    # ---- where he is: an hour, its room, and he is put in it with the mouse
    here = "document.getElementById('w-map-view')"
    touch = lambda x, y: ev(f"(() => {{ const c = {here}, b = c.getBoundingClientRect(); c.setPointerCapture = () => {{}}; for (const t of ['pointerdown', 'pointerup']) c.dispatchEvent(new PointerEvent(t, {{ clientX: b.left + {x} * b.width / 960, clientY: b.top + {y} * b.height / 544, pointerId: 1 }})); }})()")  # noqa: E731
    spot = lambda: ev("(() => { const t = TFPersonEditor.toToml(TFPersonEditor.draft()); return ['room', 'x', 'z', 'dir'].map((k) => (new RegExp('^' + k + ' = (.+)$', 'm').exec(t.slice(t.indexOf('[[place]]'))) || [])[1]).join(); })()")  # noqa: E731
    ev("[...document.querySelectorAll('#w-tree button')].find((b) => b.textContent === 'Where he is').click(); document.getElementById('w-add').click()")
    page.expect("a new hour asks for its room", "Choose a room" in page.text("#w-map-none"), page.text("#w-map-none"))
    ev("(() => { const s = document.querySelector('#w-rows [aria-label=Room]'); s.value = '6'; s.onchange(); })()")
    wait(f"String({here}.getContext('2d').getImageData(400, 200, 1, 1).data) === '255,0,0,255'")
    page.expect("he is in the middle of the room", spot() == "6,3,2,1", spot())
    page.shot("room.png")
    touch(480 + 2 * 45, 272 + 2 * 26)                    # two cells to the lower right are two more in x
    page.expect("the cell that was clicked", spot() == "6,5,2,1", spot())
    ev("document.getElementById('w-map-turn').click()")
    page.expect("and turned once", spot() == "6,5,2,3", spot())
    ev(f"['ArrowUp', 'ArrowUp', 'ArrowUp', 'ArrowUp'].forEach((key) => {here}.dispatchEvent(new KeyboardEvent('keydown', {{ key }})))")
    page.expect("the arrow keys move him, never where nobody can stand", spot() == "6,5,1,3", spot())
    # ---- the templates: sizes, and the proportions of the figures of the disc
    sized = json.loads(ev("""(async () => { const out = [], keep = TFLooks.download; TFLooks.download = (c, name) => out.push([name, c.width, c.height]);
      for (const id of ['w-face-template', 'w-template', 'w-large-template', 'w-large-example']) { await document.getElementById(id).onclick(); } TFLooks.download = keep; return JSON.stringify(out); })()"""))
    page.expect("each picture has a template of the right size", [x[1:] for x in sized] == [[320, 320], [1428, 1344], [1024, 1024], [1024, 1024]], str(sized))
    page.expect("and he stands in for the character that is made", page.text("#w-stand-in option:checked") == "Jaden Yuki", page.text("#w-stand-in"))
    ev("document.getElementById('w-cancel').click(); document.getElementById('w-cancel').click()")
    # ---- a character of the game, changed
    # in one of the parts of the form, the open one or another
    seen = lambda i: ev(f"(() => {{ for (let e = document.getElementById('{i}'); e && e.id !== 'person'; e = e.parentElement) {{ if (e.hidden || (!e.classList.contains('off') && getComputedStyle(e).display === 'none')) {{ return false; }} }} return true; }})()")  # noqa: E731
    folders = "[...document.querySelectorAll('#w-tree button')].map(e => e.textContent)"
    ev("document.getElementById('change-person').click()")
    wait("document.querySelectorAll('.g-who').length > 100")
    wait("[...document.querySelectorAll('.g-who')].some((b) => b.textContent === 'Jaden Yuki')")
    page.shot("person-pick.png")
    ev("[...document.querySelectorAll('.g-who')].find((b) => b.textContent === 'Jaden Yuki').click()")
    wait("!document.getElementById('person').hidden && !document.querySelector('.g-pick')")
    page.expect("of one of the game only pictures and videos can be changed", ev("document.getElementById('w-name').disabled && document.getElementById('w-profile').disabled && ['says', 'times', 'dialogues'].every((k) => document.querySelector(`#person [data-folder=${k}]`).inert) && !document.querySelector('#person [data-folder=who]').inert && !document.querySelector('#person [data-folder=videos]').inert"), "")
    wait("document.getElementById('w-stand-in').value === 'jdi'")
    page.expect("the form has his name and what can be changed", ev("document.getElementById('w-name').value") == "Jaden Yuki" and seen("w-large") and seen("w-dialogues") and not (seen("w-rank") or seen("w-open") or seen("w-page") or seen("w-friend") or seen("w-ready")), "")
    page.expect("its parts are a tree, one open at a time", ev(folders) == ["Who he is", "Where he is", "What he says", "Table of dialogues", "Videos"] and ev("[...document.querySelectorAll('.w-build > .panel')].filter(e => e.getClientRects().length).length") == 1, str(ev(folders)))
    ev("document.querySelector('#w-tree [data-open=says]').click()")
    page.expect("the screen of the game is beside what he says", ev("[...document.querySelectorAll('.w-build > .panel')].filter(e => e.getClientRects().length).map(e => e.querySelector('h3').textContent).sort().join()") == "On the screen of the game,What he says")
    ev("document.querySelector('#w-tree [data-open=who]').click()")
    page.shot("person-change.png")
    ev("document.querySelector('#w-form button[type=submit]').click()")
    wait("document.getElementById('person').hidden")
    page.expect("he is in the list as one of the game", "of the game, changed, 0 decks of yours" in page.text("#people") and "Ready" in page.text("#people"), page.text("#people"))
    ev("document.querySelector('#people [aria-label=\"New deck of Jaden Yuki\"]').click()")
    wait("!document.getElementById('deck').hidden")
    page.expect("and his deck is that of the one of the game", ev("document.getElementById('d-character').value") == "2" and "Jaden Yuki, yours" not in page.text("#d-character"), ev("document.getElementById('d-character').value"))
    ev("document.getElementById('d-cancel').click()")
    ev("document.querySelector('#people [aria-label=\"Edit Jaden Yuki\"]').click()")
    wait("!document.getElementById('person').hidden")
    page.expect("the changes are there again", ev("document.getElementById('w-like').value") == "2" and seen("w-large") and not seen("w-rank") and page.text("#w-delete") == "Undo the changes", "")
    ev("document.getElementById('w-delete').click()")
    ev("document.getElementById('w-delete').click()")
    wait("document.getElementById('person').hidden && document.querySelectorAll('#people article').length === 0")
    page.expect("and can be undone", "as the game has him" in page.text("#message"), page.text("#message"))
    ev("document.getElementById('new-event').click()")
    wait("!document.getElementById('event').hidden")
    pick("v-room", 6)
    wait("String(document.getElementById('v-screen').getContext('2d').getImageData(480, 200, 1, 1).data) === '255,0,0,255'")
    page.expect("the room is behind the scene of an event", True, "")
    # somebody comes, there is music, and he goes: opened again he is seen where he came, and nothing is heard until the scene is played
    put = lambda i, value: ev(f"(() => {{ const e = document.querySelector({json.dumps(i)}); e.value = {json.dumps(value)}; e.dispatchEvent(new Event('input', {{bubbles: true}})); e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")  # noqa: E731
    put("#v-name", "A visit")
    step = "#v-scene > div > .v-steps > .v-step:last-child "
    for kind in ("music", "place", "gone"):
        put("#v-scene > div > .find > .v-add", kind)
        if kind != "music":
            put(step + "select", "2")
    page.expect("the visit is ready", page.text("#v-state") == "Ready", page.text("#v-why"))
    ev("window.heard = []; TFTune.play = async (n) => { window.heard.push(n); }; document.querySelector('#v-form button[type=submit]').click()")
    wait("document.getElementById('event').hidden")
    ev("document.querySelector('#events [aria-label=\"Edit A visit\"]').click()")
    wait("!document.getElementById('event').hidden && !document.getElementById('v-map-stage').hidden && document.getElementById('v-map-at').textContent.startsWith('After step')")
    page.expect("an event that is opened again shows its people on the map", "After step 2" in page.text("#v-map-at"), page.text("#v-map-at"))
    wait("document.getElementById('v-said').textContent === 'The scene is over.'")
    page.expect("its music is not heard yet", ev("window.heard.length") == 0, str(ev("window.heard")))
    ev("document.getElementById('v-play').click()")
    page.expect("but when the scene is played", ev("window.heard.join()") == "4", str(ev("window.heard")))
    ev("document.getElementById('v-play').click(); document.getElementById('v-cancel').click(); window.heard = []")
    ev("new Promise((r) => setTimeout(r, 800))")
    page.expect("and never after the form is closed", ev("document.getElementById('event').hidden && window.heard.length === 0 && TFTune.number() === 0"), str(ev("window.heard")))
    page.expect("the face of a figure is around its mouth", ev('''(() => { const c = document.createElement("canvas"); c.width = 480; c.height = 272; const g = c.getContext("2d"); g.fillStyle = "#0f0"; g.fillRect(200, 40, 60, 232); g.fillRect(330, 40, 90, 60); g.fillStyle = "#f00"; g.fillRect(222, 92, 16, 6);
      c.mouth = { x: 230, y: 95, w: 16 }; const f = TFView.face(c, 100).getContext("2d").getImageData(0, 0, 100, 100).data, red = []; for (let i = 0; i < 1e4; i++) { if (f[4 * i] > 200 && f[4 * i + 3] > 200) { red.push(i % 100); } } const m = (Math.min(...red) + Math.max(...red)) / 2; return m > 47 && m < 52; })()'''), "")
    # a picture over the screen, another room, and the map of the island at the end; how often it happens
    ev("document.querySelector('#events [aria-label=\"Edit A visit\"]').click()")
    wait("!document.getElementById('event').hidden")
    put("#v-happens", "must")
    page.expect("what each way means is said", "clock stands still" in page.text("#v-happens-help"), page.text("#v-happens-help"))
    put("#v-scene > div > .find > .v-add", "picture")
    ev('''(async () => { const c = document.createElement("canvas"); c.width = 300; c.height = 100; const g = c.getContext("2d"); g.fillStyle = "#00f"; g.fillRect(0, 0, 300, 100); const blob = await new Promise((r) => c.toBlob(r)), was = HTMLInputElement.prototype.click;
      HTMLInputElement.prototype.click = function () { if (this.type !== "file") { return was.call(this); } const d = new DataTransfer(); d.items.add(new File([blob], "Blue Sea.png")); this.files = d.files; HTMLInputElement.prototype.click = was; this.onchange(); }; })()''')
    ev("new Promise((r) => setTimeout(r, 200))")
    put(step + "select", "new")
    wait("document.querySelector('#v-short').textContent.includes('blue-sea.jpg')")
    put("#v-scene > div > .find > .v-add", "tell")
    put(step + "textarea", "The sea")
    put("#v-scene > div > .find > .v-add", "room")
    put(step + "select", "3")
    put("#v-scene > div > .find > .v-add", "place")
    put(step + "select", "3")
    put("#v-scene > div > .find > .v-add", "room")
    page.expect("after the map of the island comes nothing", "ends here" in page.text("#v-scene > div > .help") and page.text("#v-state") == "Ready", page.text("#v-why"))
    page.expect("the scene in short names them", "blue-sea.jpg" in page.text("#v-short") and "the map of the island" in page.text("#v-short"), page.text("#v-short"))
    ev("document.getElementById('v-play').click()")
    wait("[...document.querySelectorAll('#v-buttons button')].some((b) => b.textContent === 'Next')")
    wait("(() => { const d = document.getElementById('v-screen').getContext('2d').getImageData(480, 60, 1, 1).data; return d[2] > 200 && d[0] < 60; })()")
    page.expect("the picture is behind the words", True, "")
    ev("[...document.querySelectorAll('#v-buttons button')].find((b) => b.textContent === 'Next').click()")
    wait("document.getElementById('v-said').textContent === 'The scene is over.'")
    ev("document.querySelector('#v-form button[type=submit]').click()")
    wait("document.getElementById('event').hidden")
    ev("document.querySelector('#events [aria-label=\"Edit A visit\"]').click()")
    wait("!document.getElementById('event').hidden")
    page.expect("all of it is there again", page.text("#v-state") == "Ready" and ev("document.getElementById('v-happens').value") == "must" and "blue-sea.jpg" in page.text("#v-short"), page.text("#v-why"))
    ev("document.querySelectorAll('#v-short .v-row')[6].click()")
    ev("new Promise((r) => setTimeout(r, 400))")
    page.shot("event-room.png")
    ev("document.getElementById('v-delete').click(); document.getElementById('v-delete').click()")
    wait("document.getElementById('event').hidden")
    ev("document.getElementById('disc-drop').click()")
    wait("document.getElementById('disc-said').textContent.startsWith('Optional')")
    page.expect("and forgotten", ev("TFDisc.facts().then((f) => f === null)"), "")


def event(page, tmp):
    """An event of the story (duel/release/browser-solo/event_editor.js): a scene with a question and a duel, played in the form, saved, opened again."""
    cdp, ev = page.cdp, page.cdp.eval
    wait = lambda condition: cdp_check.wait_for(cdp, condition)  # noqa: E731
    fill = lambda i, value: ev(f"(() => {{ const e = document.querySelector({json.dumps(i)}); e.value = {json.dumps(value)}; e.dispatchEvent(new Event('input', {{bubbles: true}})); e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")  # noqa: E731
    click = lambda selector: ev(f"document.querySelector({json.dumps(selector)}).click()")  # noqa: E731
    press = lambda word: ev(f"[...document.querySelectorAll('#v-buttons button')].find((b) => b.textContent === {json.dumps(word)}).click()")  # noqa: E731
    page.load()
    click("#new-event")
    wait("!document.getElementById('event').hidden")
    click("#v-form button[type=submit]")
    page.expect("an event needs a name", "Give the event a name" in page.text("#v-error"), page.text("#v-error"))
    fill("#v-name", "First meeting")
    fill("#v-from-month", "06"); fill("#v-from-day", "15"); fill("#v-to-month", "06"); fill("#v-to-day", "20")
    fill("#v-scene > div > .find > .v-add", "say")
    fill("#v-scene .v-step select", "2")
    fill("#v-scene .v-step textarea", "Hey, {player}!")
    fill("#v-scene > div > .find > .v-add", "ask")
    fill("#v-scene .v-step:last-child .v-in:nth-of-type(2) .v-add", "duel")
    page.expect("a new step begins with the one who spoke", ev("document.querySelector('#v-scene .v-step .v-step select').value") == "2", "")
    fill("#v-scene .v-step .v-step .v-in .v-add", "card")
    fill("#v-scene .v-step .v-step .v-step input:not(.find-in)", "No such card")
    page.expect("a wrong name is no card", "choose the card" in page.text("#v-why"), page.text("#v-why"))
    name = ev("(() => { const o = [...document.querySelectorAll('#v-cards option')].find((x) => /\\(4\\d{3}\\)$/.test(x.value)); return o.value; })()")
    fill("#v-scene .v-step .v-step .v-step input:not(.find-in)", name)
    page.expect("now it is ready", page.text("#v-state") == "Ready", page.text("#v-why"))
    click("#v-play")
    wait("document.querySelectorAll('#v-buttons button').length === 2")
    press("Next")
    page.expect("the question waits for an answer", "answers" in page.text("#v-said") and "Yes" in page.text("#v-buttons"), page.text("#v-said"))
    press("Yes")
    page.expect("and leads to the duel", "Duel against Jaden Yuki" in page.text("#v-said"), page.text("#v-said"))
    press("Won")
    page.expect("which gives its card", "1 × " in page.text("#v-said"), page.text("#v-said"))
    press("Next")
    page.expect("and ends", "over" in page.text("#v-said"), page.text("#v-said"))
    page.shot("event.png")
    if page.shots:
        cdp.call("Emulation.setDeviceMetricsOverride", width=390, height=844, deviceScaleFactor=2, mobile=True)
        page.expect("no sideways scrolling on a phone", ev("document.documentElement.scrollWidth <= 390"), str(ev("document.documentElement.scrollWidth")))
        cdp.call("Emulation.clearDeviceMetricsOverride")
    click("#v-form button[type=submit]")
    wait("document.getElementById('event').hidden")
    page.expect("it is in the list", "15 June to 20 June" in page.text("#events .when") and "By itself" in page.text("#events") and "Ready" in page.text("#events"), page.text("#events"))
    click("#new-event")
    wait("!document.getElementById('event').hidden")
    fill("#v-name", "Second meeting"); fill("#v-start", "talk"); fill("#v-who", "2"); fill("#v-needs .v-add", "event"); fill("#v-needs [aria-label='Which event']", "custom.first-meeting"); fill("#v-needs [aria-label='What happened']", "won")
    fill("#v-scene > div > .find > .v-add", "tell"); fill("#v-scene textarea", "Again")
    fill("#v-from-month", "06"); fill("#v-from-day", "25"); fill("#v-to-month", "07")
    click("#v-form button[type=submit]")
    wait("document.getElementById('event').hidden")
    page.expect("the second one names the first", "When the player talks to Jaden Yuki, after First meeting" in page.text("#events"), page.text("#events") + page.text("#v-error"))
    click("#events [aria-label='Edit First meeting']")
    wait("!document.getElementById('event').hidden")
    page.expect("the scene is there again, one step inside the other", ev("document.querySelectorAll('#v-scene .v-step').length") == 4 and ev("document.querySelector('#v-scene .v-step .v-step .v-step input').value") == name and ev("document.getElementById('v-from-day').value") == "15", "")
    ev("(() => { const e = { step: [{ kind: 'ask', answers: ['A', 'B'], goes: ['x', 'y'] }, { block: 'x', kind: 'duel', who: 2, won: 'z', lost: 'w', draw: 'w' }, { block: 'z', kind: 'tell', say: 'Z' }, { block: 'w', kind: 'tell', say: 'W' }] }, t = TFEventEditor.tree(e); window.round = JSON.stringify(t) === JSON.stringify(TFEventEditor.tree({ step: TFEventEditor.flat(t) })) && t[0].inside[0][0].draw === null; })()")
    page.expect("written and read, a scene is the same", ev("window.round"), "")
    last = "#v-scene > div > .v-steps > .v-step:last-child "
    fill("#v-scene > div > .find > .v-add", "if")
    page.expect("a condition of a step is asked for", "add a condition" in page.text("#v-why"), page.text("#v-why"))
    fill(last + ".v-conditions .v-add", "money"); fill(last + ".v-condition input:not(.find-in)", "500")
    fill(last + ".v-in .v-add", "tell"); fill(last + ".v-in textarea", "Rich")
    page.expect("with one it is ready", page.text("#v-state") == "Ready", page.text("#v-why"))
    # music: one of the game, then a file of the author, kept in the patch
    fill("#v-scene > div > .find > .v-add", "music")
    ev(f"document.querySelector({json.dumps(last + '.v-listen')}).click()")
    wait("document.getElementById('v-error').textContent !== ''")
    page.expect("a track of the game has a button to listen, which says what is missing", "music of the game" in page.text("#v-error") and "Listen" in page.text(last + ".v-listen"), page.text("#v-error"))
    page.expect("the music of the game says where it plays", "forest" in ev(f"document.querySelector({json.dumps(last + 'select')}).selectedOptions[0].textContent"), "")
    ev("(() => { const was = HTMLInputElement.prototype.click; HTMLInputElement.prototype.click = function () { if (this.type !== 'file') { return was.call(this); } const d = new DataTransfer(); d.items.add(new File([new Uint8Array([1, 2, 3])], 'My Battle!.mp3')); this.files = d.files; HTMLInputElement.prototype.click = was; this.onchange(); }; })()")
    fill(last + "select", "new")
    wait("document.querySelector('#v-short').textContent.includes('my-battle.mp3')")
    page.expect("a file of the author is its music", page.text("#v-state") == "Ready", page.text("#v-why"))
    click("#v-form button[type=submit]")
    wait("document.getElementById('event').hidden")
    click("#events [aria-label='Edit First meeting']")
    wait("!document.getElementById('event').hidden")
    page.expect("and is there again", "my-battle.mp3" in page.text("#v-short") and page.text("#v-state") == "Ready", page.text("#v-short") + page.text("#v-why"))
    ev("[...document.querySelectorAll('#v-scene > div > .v-steps > .v-step:last-child > .v-head button')].pop().click()")
    # a step between two others, and the scene in short
    short = lambda: ev("[...document.querySelectorAll('#v-short > ul > li > .v-row b')].map(b => b.textContent).join()")  # noqa: E731
    before = short()
    page.expect("the scene in short has a row for each step", ev("document.querySelectorAll('#v-short .v-row').length === document.querySelectorAll('#v-scene .v-step').length") and before.endswith("Only if"), before)
    click("#v-scene > div > .v-steps > .v-between:nth-last-child(2) > .v-plus")
    wait("document.querySelector('#v-scene .v-between .find-in') !== null")
    page.expect("its list is open at once", ev("!document.querySelector('#v-scene .v-between .combo-list').hidden"), "")
    fill("#v-scene > div > .v-steps > .v-between .v-add", "money")
    page.expect("the plus puts a step between two others", short() == before[:-len("Only if")] + "DP,Only if", short())
    drag = """((from, to, late) => { const d = new DataTransfer(), a = document.querySelectorAll('#v-short > ul > li > .v-row'), f = a[a.length + from], t = a[a.length + to], r = t.getBoundingClientRect(), at = { bubbles: true, cancelable: true, dataTransfer: d, clientX: r.left + 9, clientY: late ? r.bottom - 2 : r.top + 2 };
      f.dispatchEvent(new DragEvent('dragstart', at)); t.dispatchEvent(new DragEvent('dragover', at)); t.dispatchEvent(new DragEvent('drop', at)); f.dispatchEvent(new DragEvent('dragend', at)); })"""
    ev(drag + "(-2, -1, true)")
    page.expect("a row is dragged to the end", short() == before + ",DP", short())
    ev(drag + "(-1, -2, false)")
    page.expect("and back", short() == before[:-len("Only if")] + "DP,Only if", short())
    ev("(() => { const d = new DataTransfer(), a = document.querySelectorAll('#v-short > ul > li > .v-row'), f = a[a.length - 2], t = a[a.length - 1].parentElement.querySelector('.v-empty'), at = { bubbles: true, cancelable: true, dataTransfer: d }; f.dispatchEvent(new DragEvent('dragstart', at)); t.dispatchEvent(new DragEvent('dragover', at)); t.dispatchEvent(new DragEvent('drop', at)); })()")
    page.expect("and into an empty answer", short() == before and ev("[...document.querySelectorAll('#v-short > ul > li:last-child .v-sub .v-row b')].map(b => b.textContent).join()") == "Narrator,DP", short())
    page.shot("event-short.png")
    # a Tag Duel that has to be won
    fill("#v-scene > div > .find > .v-add", "duel")
    ev(f"document.querySelector({json.dumps(last + '.v-duel input')}).click()")
    page.expect("a Tag Duel asks for the second opponent", "second opponent" in page.text("#v-why") or "choose who" in page.text("#v-why"), page.text("#v-why"))
    fill(last + "select[aria-label='Against']", "2"); fill(last + "select[aria-label='And']", "3")
    ev(f"document.querySelectorAll({json.dumps(last + '.v-duel input')})[1].click()")
    fill(last + "select[aria-label='Together with']", "3")
    page.expect("nobody is there twice", "three different" in page.text("#v-why"), page.text("#v-why"))
    fill(last + "select[aria-label='Together with']", "4")
    page.expect("then it is ready", page.text("#v-state") == "Ready" and "until he wins" in page.text("#v-short"), page.text("#v-why"))
    page.shot("event-tag.png")
    ev("window.round = JSON.stringify(TFEventEditor.flat(TFEventEditor.tree({ step: [{ kind: 'duel', who: 2, second: 3, second_deck: 9, partner: 4, again: true, lost: 'a' }, { block: 'a', kind: 'tell', say: 'A' }] })))")
    page.expect("written and read it is the same", ev("window.round") == '[{"kind":"duel","who":2,"second":3,"second_deck":9,"partner":4,"again":true,"lost":"lost-1"},{"block":"lost-1","kind":"tell","say":"A"}]', str(ev("window.round")))
    ev("[...document.querySelectorAll('#v-scene > div > .v-steps > .v-step:last-child > .v-head button')].pop().click()")
    fill("#v-scene > div > .find > .v-add", "style")
    page.expect("a present to wear is asked for", "something the player can wear" in page.text("#v-why"), page.text("#v-why"))
    fill(last + "select[aria-label='Something to wear']", "game.head-3")
    page.expect("and written", page.text("#v-state") == "Ready" and ev("TFPatch.eventProblems({ id: 'a.b', name: 'A', start: 'auto', from: '06-01', to: '06-01', step: [{ kind: 'style', style: 'game.head-3', wear: true }] }).length") == 0, page.text("#v-why"))
    ev("(() => { const e = { condition: [{ step: 'a', is: 'known', who: 2 }, { is: 'money', most: 5 }], step: [{ kind: 'if', when: 'a', no: 'b' }, { block: 'b', kind: 'tell', say: 'B' }] }, t = TFEventEditor.tree(e), c = [], f = TFEventEditor.flat(t, c); window.round = JSON.stringify([f, c]); })()")
    page.expect("its conditions are written beside the steps", ev("window.round") == '[[{"kind":"if","when":"if-1","no":"no-2"},{"block":"no-2","kind":"tell","say":"B"}],[{"step":"if-1","is":"known","who":2}]]', str(ev("window.round")))
    click("#v-delete"); click("#v-delete")
    wait("document.getElementById('event').hidden")
    page.expect("one that follows a deleted one says so", "comes after is not" in page.text("#events"), page.text("#events"))
    click("#events [aria-label='Edit Second meeting']")
    wait("!document.getElementById('event').hidden")
    click("#v-delete"); click("#v-delete")
    wait("document.querySelectorAll('#events article').length === 0")


def styles(page):
    """What the player can wear (duel/release/browser-solo/style_editor.js): a condition of the game is changed, and the game's own comes back."""
    ev = page.cdp.eval
    wait = lambda condition: cdp_check.wait_for(page.cdp, condition)  # noqa: E731
    fill = lambda i, value: ev(f"(() => {{ const e = document.querySelector({json.dumps(i)}); e.value = {json.dumps(value)}; e.dispatchEvent(new Event('input', {{bubbles: true}})); e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")  # noqa: E731
    small = lambda: ev("document.querySelector('[aria-label=\"Edit Ra Yellow\"]').closest('article').querySelector('p').textContent")  # noqa: E731
    page.load()
    ev("TFCreator.go('styles')")
    # an outfit of the author: a picture, a name, and it is among the others
    give = """((id, w, h) => { const c = document.createElement("canvas"); c.width = w; c.height = h; const g = c.getContext("2d"); g.fillStyle = "#0f0"; g.fillRect(0, 0, w, h / 2); g.fillStyle = "#f00"; g.fillRect(0, h / 2, w, h / 2); return new Promise((r) => c.toBlob(r)).then((b) => { const d = new DataTransfer(), e = document.getElementById(id); d.items.add(new File([b], "Cape.png", { type: "image/png" })); e.files = d.files; e.dispatchEvent(new Event("change", { bubbles: true })); }); })"""
    ev("document.getElementById('new-style').click()")
    wait("!document.getElementById('style').hidden")
    fill("#y-name", "Cape")
    page.expect("an outfit needs its picture", "Choose the picture" in page.text("#y-why"), page.text("#y-why"))
    ev(give + "('y-file', 714, 336)")
    wait("document.getElementById('y-state').textContent === 'Ready'")
    wait("String(document.getElementById('y-view').getContext('2d').getImageData(80, 300, 1, 1).data) === '0,255,0,255'")
    page.expect("with two rows the other ways he looks are in a mirror", ev("[0, 1, 2, 3].map((i) => document.getElementById('y-view').getContext('2d').getImageData(80 + 110 * i, 300, 1, 1).data[0]).join()") == "0,255,255,0", "")
    page.shot("style-own.png")
    ev("document.getElementById('y-form').requestSubmit()")
    wait("document.getElementById('style').hidden || document.getElementById('y-error').textContent")
    page.expect("it is in the list", ev("document.querySelector('[aria-label=\"Edit Cape\"]').closest('article').textContent").endswith("Yours"), page.text("#y-error"))
    page.expect("the template has a figure for each step", ev("(() => { const c = TFLooks.template(), g = c.getContext('2d'); return c.width === 1428 && c.height === 1344 && [0, 1, 2, 3].every((r) => [0, 3, 6].every((k) => g.getImageData(204 * k + 102, 336 * r + 250, 1, 1).data[3] === 255)); })()"), "")
    ev("document.querySelector('[aria-label=\"Edit Cape\"]').click()")
    wait("!document.getElementById('style').hidden")
    ev("document.getElementById('y-reset').click()")
    wait("document.getElementById('style').hidden")
    page.expect("and can be deleted", ev("document.querySelector('[aria-label=\"Edit Cape\"]') === null"), "")
    # a piece: hair, in four cells
    ev("document.getElementById('new-style').click()")
    wait("!document.getElementById('style').hidden")
    fill("#y-what", "hair")
    page.expect("hair has its own size and template", page.text("#y-size").startswith("204 × 84") and ev("(() => { const c = TFLooks.template('hair'); return c.width === 816 && c.height === 336; })()"), page.text("#y-size"))
    fill("#y-name", "Mohawk")
    ev(give + "('y-file', 816, 336)")
    wait("document.getElementById('y-state').textContent === 'Ready'")
    wait("String(document.getElementById('y-view').getContext('2d').getImageData(80, 300, 1, 1).data) === '0,255,0,255'")
    page.shot("style-hair.png")
    ev("document.getElementById('y-form').requestSubmit()")
    wait("document.getElementById('style').hidden || document.getElementById('y-error').textContent")
    page.expect("it is among the hair", ev("[...document.querySelectorAll('#styles h3')].map((e) => e.textContent).join()") == "Whole outfits,Heads,Clothes,Hair" and ev("TFPatch.zip && [...document.querySelectorAll('[aria-label=\"Edit Mohawk\"]')].length") == 1, page.text("#y-error"))
    page.expect("one cell for each way he looks, or a whole sheet", ev("""[[204, 84, 'head'], [102, 84, 'hair'], [51, 84, 'head'], [357, 336, 'head'], [357, 168, 'clothes'], [357, 336, 'full']].map(([width, height, kind]) => TFLooks.piece(Object.assign(document.createElement('canvas'), { width, height }), kind).still).join()""") == "true,true,true,false,false,false")
    ev("document.querySelector('[aria-label=\"Edit Mohawk\"]').click()")
    wait("!document.getElementById('style').hidden")
    page.expect("its kind stays", ev("document.getElementById('y-what-row').hidden") and page.text("#y-reset") == "Delete hair", page.text("#y-reset"))
    ev("document.getElementById('y-reset').click()")
    wait("document.getElementById('style').hidden")
    page.expect("the styles of the game are there", small() == "10 duels won against Ra Yellow", small())
    ev("document.querySelector('[aria-label=\"Edit Ra Yellow\"]').click()")
    wait("!document.getElementById('style').hidden")
    fill("#y-needs input[type=number]", "3")
    fill("#y-needs .v-add", "event")
    page.expect("a condition is asked for", "choose the event" in page.text("#y-why"), page.text("#y-why"))
    ev("document.querySelectorAll('#y-needs .v-head button')[1].click()")
    page.expect("the words of the PDA follow", ev("document.getElementById('y-hint').value") == "3 duels won against Ra Yellow", ev("document.getElementById('y-hint').value"))
    page.shot("style.png")
    ev("document.getElementById('y-form').requestSubmit()")
    wait("document.getElementById('style').hidden || document.getElementById('y-error').textContent")
    page.expect("it is kept", small() == "3 duels won against Ra Yellow" and "1 style" in page.text("#patches"), small() + page.text("#patches") + page.text("#y-error"))
    ev("document.querySelector('[aria-label=\"Edit Ra Yellow\"]').click()")
    wait("!document.getElementById('style').hidden")
    ev("document.getElementById('y-reset').click()")
    wait("document.getElementById('style').hidden")
    page.expect("and can be as the game has it", small() == "10 duels won against Ra Yellow", small())
    # the card shop: a price, some days on which it is lower, and what she says
    small = lambda: ev("document.querySelector('[aria-label=\"Edit Boy 2\"]').closest('article').querySelector('p').textContent")  # noqa: E731
    page.expect("the heads are sold", small() == "1000 DP" and "From the start" in ev("document.querySelector('[aria-label=\"Edit Girl 1\"]').closest('article').textContent"), small())
    ev("document.querySelector('[aria-label=\"Edit Boy 2\"]').click()")
    wait("!document.getElementById('style').hidden")
    page.expect("its form has the price and no conditions", ev("[document.getElementById('y-way').value, document.getElementById('y-price').value, getComputedStyle(document.getElementById('y-locked')).display, getComputedStyle(document.getElementById('y-days')).display].join()") == "sold,1000,none,none", "")
    ev("document.getElementById('y-sale').click()")
    fill("#y-less", "1500")
    page.expect("a sale is cheaper", "less than price" in page.text("#y-why"), page.text("#y-why"))
    fill("#y-less", "400")
    fill("#y-dates select[aria-label='From, month']", "11")
    page.shot("style-shop.png")
    ev("document.getElementById('y-form').requestSubmit()")
    wait("document.getElementById('style').hidden || document.getElementById('y-error').textContent")
    page.expect("the sale is kept", small() == "1000 DP, 400 on some days", small() + page.text("#y-error"))
    ev("document.querySelector('#shop-words summary').click()")
    ev("(() => { const e = document.querySelector('#shop-words [name=poor]'); Object.getOwnPropertyDescriptor(HTMLTextAreaElement.prototype, 'value').set.call(e, 'Come back with more!'); e.dispatchEvent(new Event('input', {bubbles: true})); })()")
    ev("document.querySelector('#shop-words form').requestSubmit()")
    wait("document.querySelector('#shop-words summary').textContent.includes('changed')")
    page.expect("what she says is kept", ev("document.querySelector('#shop-words [name=poor]').value") == "Come back with more!" and small() == "1000 DP, 400 on some days", "")
    page.shot("shop-words.png")
    page.load()
    ev("TFCreator.go('styles')")
    page.expect("both are still there when the page comes again", small() == "1000 DP, 400 on some days" and ev("document.querySelector('#shop-words [name=poor]').value") == "Come back with more!", small())


def person(page, tmp):
    """A character of the author (duel/release/browser-solo/person_editor.js), his deck, and the name of the patch."""
    cdp, ev = page.cdp, page.cdp.eval
    wait = lambda condition: cdp_check.wait_for(cdp, condition)  # noqa: E731
    fill = lambda i, value: ev(f"(() => {{ const e = document.querySelector({json.dumps(i)}); e.value = {json.dumps(value)}; e.dispatchEvent(new Event('input', {{bubbles: true}})); e.dispatchEvent(new Event('change', {{bubbles: true}})); }})()")  # noqa: E731
    click = lambda selector: ev(f"document.querySelector({json.dumps(selector)}).click()")  # noqa: E731
    text = lambda: ev("(() => { const zip = TFPatch.zip; let t = ''; TFPatch.zip = (files) => { t = files.map((f) => f.path + '\\n' + (/toml$/.test(f.path) ? new TextDecoder().decode(f.bytes) : '')).join('\\n'); return zip(files); }; const a = HTMLAnchorElement.prototype.click; HTMLAnchorElement.prototype.click = function () { window.called = this.download; }; document.querySelector('#patches [aria-label^=\"Download Storm\"]').click(); TFPatch.zip = zip; HTMLAnchorElement.prototype.click = a; return t; })()")  # noqa: E731
    page.load()
    click("#new-person")
    wait("!document.getElementById('person').hidden")
    click("#w-form button[type=submit]")
    page.expect("a character needs a name", "Give the character a name" in page.text("#w-error"), page.text("#w-error"))
    fill("#w-name", "Kai Storm")
    names = page.text("#w-like option")
    page.expect("only students and teachers of page 3 are offered", "Jaden" not in names and names.count("\n") > 40, names[:200])
    fill("#w-like", "50")
    fill("#w-rank", "other")
    face = Path(tmp) / "face.png"
    face.write_bytes(png(30, 60, (200, 30, 30)))
    node = cdp.call("DOM.querySelector", nodeId=cdp.call("DOM.getDocument")["root"]["nodeId"], selector="#w-file")["nodeId"]
    cdp.call("DOM.setFileInputFiles", files=[str(face)], nodeId=node)
    wait("document.getElementById('w-face').getContext('2d').getImageData(80, 80, 1, 1).data[3] === 255")
    for _ in range(3):
        click("#w-add")
    page.expect("each new line is later", ev("[...document.querySelectorAll('#w-rows li')].map(l => l.querySelector('select').value).join()") == "08:00,10:00,12:00", "")
    fill("#w-rows li:nth-child(1) [aria-label=Room]", "9")
    click("#w-rows li:nth-child(1) input:not(.find-in)")
    fill("#w-rows li:nth-child(2) [aria-label=Room]", "9")
    fill("#w-rows li:nth-child(2) [aria-label=Days]", "sunday")
    lent = "[...document.querySelectorAll('#w-lent tr')].map((r) => r.lastChild.textContent).join('|')"
    page.expect("the form says what is his and what is lent", ev(lent).startswith("Yours|The figure of Gillian|The model and the voice of Gillian|"), ev(lent))
    fill("#w-rows li:nth-child(1) textarea", "Hello\nNice weather, {player}!")
    page.expect("each line that is pasted is a phrase", ev("[...document.querySelectorAll('#w-rows li:nth-child(1) textarea')].map((e) => e.value).join('|')") == "Hello|Nice weather, {player}!", "")
    # how he becomes the partner
    click("#w-tree [data-open=team]")
    for way in ("card", "question", "duel"):
        fill("#w-way-add", way)
    click("#w-form button[type=submit]")
    page.expect("a way without its card is named", 'Partner, "Give him a card": choose the card' in page.text("#w-error"), page.text("#w-error"))
    fill("#w-ways [aria-label=Card]", ev("TF_GAME_CARDS[0][1]"))
    fill("#w-ways .w-wide input", "What beats a Kuriboh?")
    for i, answer in ((1, "Nothing"), (2, "Everything")):
        fill(f"#w-ways [aria-label='Answer {i}']", answer)
    fill("#w-join", "one")
    fill("#w-team .w-phrases:last-child input:not(.find-in)", "We are a team!")
    page.shot("person-partner.png")
    fill("#w-says > :nth-child(6) textarea", "x" * 201)
    click("#w-form button[type=submit]")
    page.expect("a phrase that is too long is named", "201 characters" in page.text("#w-error"), page.text("#w-error"))
    fill("#w-says > :nth-child(6) textarea", "Let's duel")
    fill("#w-says > :nth-child(2) textarea", "Short one\n" + "WHAT A MARVELLOUS MORNING " * 7)
    wait("document.getElementById('w-screen-said').textContent.startsWith('Page 1 of 2')")
    click("#w-screen-next")
    wait("document.getElementById('w-screen-said').textContent.startsWith('Page 2 of 2')")
    page.expect("a long phrase has two pages in the game's window", ev("document.getElementById('w-screen-next').disabled"), page.text("#w-screen-said"))
    click("#w-says > :nth-child(2) .w-one:nth-child(2) > button")
    fill("#w-says > :nth-child(2) textarea", "")
    click("#w-ready")
    page.expect("ready phrases go only where nothing is written", ev("[...document.querySelectorAll('#w-says textarea')].every(t => t.value.trim())") and ev("document.querySelector('#w-says > :nth-child(6) textarea').value") == "Let's duel"
                and ev("document.querySelector('#w-rows li:nth-child(1) textarea').value").startswith("Hello")
                and "I'm Kai Storm" in ev("document.querySelector('#w-says > :nth-child(1) textarea').value"), "")
    click("#w-ready")
    page.expect("and once", page.text("#w-ready-said") == "Nothing is empty.", page.text("#w-ready-said"))
    fill("#w-from-month", "06")
    fill("#w-from-day", "15")
    click("#w-part-3")
    page.shot("person.png")
    if page.shots:
        cdp.call("Emulation.setDeviceMetricsOverride", width=390, height=844, deviceScaleFactor=2, mobile=True)
        page.expect("no sideways scrolling on a phone", ev("document.documentElement.scrollWidth <= 390"), str(ev("document.documentElement.scrollWidth")))
        (Path(page.shots) / "person-phone.png").write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
        cdp.call("Emulation.clearDeviceMetricsOverride")
    click("#w-form button[type=submit]")
    wait("document.getElementById('person').hidden && document.querySelectorAll('#people article').length > 0")
    page.expect("he is in the list, and needs a deck", "Kai Storm" in page.text("#people") and "Needs a deck" in page.text("#people") and "2 places" in page.text("#people"), page.text("#people"))
    sys.path.insert(0, str(HERE.parents[1] / "tests/game-clips/player"))
    import clips
    video, film = clips.clip([clips.jpeg(60), clips.jpeg(200)], [5] * 40), Path(tmp) / "film.zip"
    with zipfile.ZipFile(film, "w") as z:
        z.writestr("ada/character.toml", 'id = "me.ada"\nname = "Ada"\npage = 3\nrank = "red"\nlike = 50\n')
        z.writestr("ada/scene-win.clip", video)
        z.writestr("ada/scene-jump.clip", video)
        z.writestr("ada/scene-lose.clip", video[:-1])
    said = page.pick(film)
    page.expect("a character comes with her videos, and the wrong ones are named", "1 character" in said and "no scene has this name" in page.text("#patches") and "scene-lose.clip does not" in page.text("#patches"), said + page.text("#patches"))
    click("#people [aria-label='Edit Ada']")
    wait("!document.getElementById('person').hidden")
    scenes = "[...document.querySelectorAll('#w-scenes li')].filter(l => l.textContent.includes('MB')).map(l => l.dataset.clip).join()"
    wait(f"{scenes} === 'win'")
    page.expect("the form shows it in its scene", ev(scenes) == "win" and ev("document.querySelectorAll('#w-scenes li').length") == 9, ev(scenes))
    page.shot("person-films.png")
    fill("#w-name", "Ada B")
    click("#w-form button[type=submit]")
    wait("document.getElementById('person').hidden")
    click("#people [aria-label='Edit Ada B']")
    wait("!document.getElementById('person').hidden")
    wait(f"{scenes} === 'win'")
    page.expect("it is still there after saving", ev(scenes) == "win", ev(scenes))
    click("#w-scenes [data-clip=win] button.ghost")
    click("#w-form button[type=submit]")
    wait("document.getElementById('person').hidden")
    click("#people [aria-label='Edit Ada B']")
    page.expect("removed", ev(scenes) == "", ev(scenes))
    # ---- page 1: figure, text, sandwiches, table of dialogues
    hidden = lambda i: ev(f"getComputedStyle(document.getElementById('{i}')).display === 'none'")  # noqa: E731
    folders = "[...document.querySelectorAll('#w-tree button')].map(e => e.textContent)"
    page.expect("page 3 has no figure and no friendship", hidden("w-large") and hidden("w-friend") and hidden("w-dialogues"), "")
    fill("#w-page", "2")
    page.expect("page 2 has a figure", not hidden("w-large") and hidden("w-friend"), "")
    fill("#w-page", "1")
    page.expect("page 1 has all", not hidden("w-large") and ev(folders) == ["Who he is", "Partner", "Where he is", "What he says", "Table of dialogues", "Sandwiches", "Videos"], str(ev(folders)))
    # his walking figure and an expression of his own
    give = """((e, w, h, colour) => { const c = document.createElement("canvas"); c.width = w; c.height = h; const g = c.getContext("2d"); g.fillStyle = colour; g.fillRect(0, 0, w, h); return new Promise((r) => c.toBlob(r)).then((b) => { const d = new DataTransfer(); d.items.add(new File([b], "a.png", { type: "image/png" })); e.files = d.files; e.dispatchEvent(new Event("change", { bubbles: true })); }); })"""
    ev(give + "(document.getElementById('w-sheet-file'), 357, 336, '#00f')")
    wait("String(document.getElementById('w-sheet').getContext('2d').getImageData(50, 100, 1, 1).data) === '0,0,255,255'")
    ev(give + "(document.querySelector('#w-faces [aria-label=\"Picture: Angry\"]'), 256, 256, '#f00')")
    wait("String(document.getElementById('w-face-3').getContext('2d').getImageData(80, 80, 1, 1).data) === '255,0,0,255'")
    node = cdp.call("DOM.querySelector", nodeId=cdp.call("DOM.getDocument")["root"]["nodeId"], selector="#w-large-file")["nodeId"]
    cdp.call("DOM.setFileInputFiles", files=[str(face)], nodeId=node)
    wait("document.getElementById('w-figure').getContext('2d').getImageData(84, 100, 1, 1).data[3] === 255")
    fill("#w-profile", "She duels at dawn.")
    group = lambda name: ev(f"[...document.querySelectorAll('#w-taste .w-group')].find(g => g.querySelector('b').textContent === {json.dumps(name)}).querySelector('.w-chips').textContent")  # noqa: E731
    page.expect("49 sandwiches, all liked", ev("document.querySelectorAll('#w-taste .w-chip').length") == 49 and group("Loves") == "", group("Loves"))
    ev("[...document.querySelectorAll('#w-taste .w-chip')].find(b => b.textContent === 'Steak').click()")
    click("#w-taste [aria-label='Put Steak in: Loves']")
    page.expect("a sandwich goes to its group", group("Loves") == "Steak" and "Steak" not in group("Likes"), group("Loves"))
    rows = "Friendship\tPlace\tPeriod\tMoment\tPhrase\n1-3\t\t\t\tDo I know you?\n4-8\tred room 103\tPart 1\ttalk\t\"Sit with\nme!\"\n9-10\t\tJune\tYou beat him\tMy \"\"best\"\" friend\n4\tMoon\t\t\tHi\nx\t\t\t\tHi\n"
    fill("#w-paste", rows)
    click("#w-take")
    page.expect("rows of a spreadsheet come in, and the wrong ones are named", "3 phrases added. 2 left out. Row 5" in page.text("#w-table-said") and "Moon" in page.text("#w-table-said"), page.text("#w-table-said"))
    fill("#w-by-level", "5")
    page.expect("the filter shows those of a friendship", ev("[...document.querySelectorAll('#w-lines .w-phrase input')].map(i => i.value).join()") == "Sit with me!", "")
    fill("#w-by-level", "")
    fill("#w-lines select[aria-label='What the player wears']", "game.ra-yellow")
    page.expect("an expression without a picture says so", ev("[...document.querySelector('#w-lines .w-mood').options].slice(0, 3).map((o) => o.textContent).join()") == "Normal face,Happy (no picture),Angry", "")
    fill("#w-lines .w-mood", "3")
    wait("(() => { const d = document.getElementById('w-screen').getContext('2d').getImageData(480, 200, 1, 1).data; return d[0] > 240 && d[1] < 10; })()")
    page.expect("the phrase is seen with its expression", True, "")
    click("#w-tree [data-open=says]")
    page.shot("person-says.png")
    click("#w-tree [data-open=who]")
    click("#w-ready")
    page.shot("person-friend.png")
    if page.shots:
        cdp.call("Emulation.setDeviceMetricsOverride", width=390, height=844, deviceScaleFactor=2, mobile=True)
        page.expect("page 1 does not scroll sideways on a phone", ev("document.documentElement.scrollWidth <= 390"), ev("[...document.querySelectorAll('#person *')].filter(e => e.getBoundingClientRect().right > 392 && !e.closest('.w-scroll')).slice(0, 8).map(e => e.tagName + '.' + e.className + '#' + e.id).join()"))
        cdp.call("Emulation.clearDeviceMetricsOverride")
    click("#w-form button[type=submit]")
    wait("document.getElementById('person').hidden || document.getElementById('w-error').textContent")
    page.expect("saved", ev("document.getElementById('person').hidden"), page.text("#w-error"))
    click("#new-event")
    wait("!document.getElementById('event').hidden")
    fill("#v-room", "9")
    fill("#v-scene > div > .find > .v-add", "say")
    fill("#v-scene .v-step select", "me.ada")
    page.expect("a phrase can have her own expression", ev("[...document.querySelectorAll('#v-scene .v-step [aria-label=Expression] option')].map((o) => o.textContent).join()") == "Normal face,Angry", "")
    fill("#v-scene .v-step [aria-label=Expression]", "3")
    fill("#v-scene .v-step textarea", "Grr")
    click("#v-play")
    wait("(() => { const d = document.getElementById('v-screen').getContext('2d').getImageData(480, 200, 1, 1).data; return d[0] > 200 && d[2] < 60; })()")
    page.expect("and is seen with it in the scene", True, "")
    fill("#v-scene > div > .find > .v-add", "place")
    fill("#v-scene .v-step:last-child select", "me.ada")
    wait("(() => { const c = document.getElementById('v-map-view'), d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data; let n = 0; for (let i = 0; i < d.length; i += 4) { n += d[i] === 0 && d[i + 1] === 0 && d[i + 2] === 255; } return n > 2000; })()")
    page.expect("on the map she has her own walking figure", True, "")
    page.shot("event-own-looks.png")
    click("#v-cancel"); click("#v-cancel")
    wait("document.getElementById('event').hidden")
    click("#people [aria-label='Edit Ada B']")
    wait("!document.getElementById('person').hidden")
    wait("document.getElementById('w-figure').getContext('2d').getImageData(84, 100, 1, 1).data[3] === 255")
    values = ev("[...document.querySelectorAll('#w-lines tr')].map(r => [...r.querySelectorAll('select, .w-phrase input')].map(e => e.value).join('|')).join('\\n')")
    page.expect("all of it is still there", ev("document.getElementById('w-page').value") == "1" and ev("document.getElementById('w-profile').value") == "She duels at dawn." and group("Loves") == "Steak"
                and values == '1|3|||talk||game.ra-yellow|3|Do I know you?\n4|8|9|p1|talk|||0|Sit with me!\n9|9||m1|beaten|||0|My ""best"" friend', values)
    click("#w-cancel")
    ev("[...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('film')).querySelector('[aria-label^=Remove]').click()")
    wait("!document.getElementById('patches').textContent.includes('film')")
    click("#people [aria-label='New deck of Kai Storm']")
    wait("!document.getElementById('deck').hidden")
    page.expect("the deck is for him", ev("document.getElementById('d-character').value") == "custom.kai-storm" and ev("document.getElementById('d-name').value") == "Kai Storm's deck", "")
    click("#d-form button[type=submit]")
    wait("document.getElementById('deck').hidden")
    page.expect("the list of decks has his name", "Kai Storm" in page.text("#decks") and "1 deck" in page.text("#people"), page.text("#decks"))
    # ---- the name of the .zip
    click("#patches [aria-label='Rename My cards']")
    ev("document.querySelector('.rename input').value = 'Storm / season'; document.querySelector('.rename').requestSubmit()")
    wait("document.getElementById('patches').textContent.includes('Storm _ season')")
    made = text()
    page.expect("the .zip has the new name", ev("window.called") == "Storm _ season.zip", ev("window.called"))
    page.expect("character, portrait and deck are all in it", all(x in made for x in ("characters/kai-storm/character.toml", "characters/kai-storm/portrait.png", "decks/kai-storm-s-deck/deck.toml", 'character = "custom.kai-storm"', 'rank = "other"', 'days = "sunday"', "walk = 2", "[team]", 'join = "one"', 'yes = "We are a team!"', 'kind = "card"', 'answers = ["Nothing", "Everything"]', "right = 1", 'kind = "duel"', 'say = ["Hello", "Nice weather, {player}!"]', 'challenge = ["Let\'s duel"]', 'name = "Red room 103"', 'from = "06-15"', 'to = "12-31"', "parts = [1, 2]")), made)
    page.load()
    page.expect("all is there after a reload", "Kai Storm" in page.text("#people") and "Storm _ season" in page.text("#patches") and "My cards" not in page.text("#patches"), page.text("#patches"))
    click("#people [aria-label='Edit Kai Storm']")
    wait("!document.getElementById('person').hidden && document.getElementById('w-face').getContext('2d').getImageData(80, 80, 1, 1).data[3] === 255")
    page.expect("with his ways to become the partner", ev("[...document.querySelectorAll('#w-ways b')].map((b) => b.textContent).join()") == "Give him a card,Answer his question,Beat him in a duel" and ev("document.getElementById('w-join').value") == "one", "")
    page.expect("he opens as he was saved", ev("[...document.querySelectorAll('#w-rows [aria-label=Room]')].map(s => s.value).join('|')") == "9|9|" and ev("document.querySelector('#w-rows input:not(.find-in)').checked && document.getElementById('w-from-day').value === '15' && !document.getElementById('w-part-3').checked"), "")
    fill("#w-name", "Kai")
    click("#w-form button[type=submit]")
    wait("document.getElementById('person').hidden")
    page.expect("another name, the same character: his deck stays, in the renamed patch", "1 deck" in page.text("#people") and "Kai, part" in page.text("#decks") and "My cards" not in page.text("#patches"), page.text("#people") + page.text("#decks"))
    click("#people [aria-label='Edit Kai']")
    wait("!document.getElementById('person').hidden")
    click("#w-delete")
    click("#w-delete")
    wait("document.getElementById('person').hidden && document.querySelectorAll('#people article').length === 0")
    page.expect("the deck of a deleted character says so", "Its character is not in a patch that is on" in page.text("#decks"), page.text("#decks"))
    ev("document.querySelector('#patches [aria-label^=\"Remove Storm\"]').click(); localStorage.removeItem('tf.card-patch')")
    wait("!document.getElementById('patches').textContent.includes('Storm')")
    page.load()


def png(w, h, color):
    chunk = lambda kind, d: struct.pack(">I", len(d)) + kind + d + struct.pack(">I", zlib.crc32(kind + d))  # noqa: E731
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress((b"\0" + bytes(color) * w) * h)) + chunk(b"IEND", b"")


def make_file(path, text):
    path.write_text(text, encoding="utf-8")
    return path


def main(argv):
    cards_check.scenario = cards_check.editor = cards_check.booster_packs = lambda *_: None
    return cards_check.main(argv)


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
