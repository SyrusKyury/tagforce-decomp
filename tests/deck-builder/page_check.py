#!/usr/bin/env python3
"""The deck builder of the card editor in a headless Chromium, with invented pictures and texts (made_up.py).

usage: page_check.py [--native] [--shots DIR]      as duel/release/browser-solo/cards_check.py, which runs these checks too"""
import base64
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
    wait("document.querySelectorAll('#decks li').length === 1")
    page.expect("the deck is in the list and in the patch", "Chazz Princeton, part 1, 2, 3, 1 May to 30 June" in page.text("#decks") and "Ready" in page.text("#decks") and "1 deck of a character" in page.text("#patches"), page.text("#decks") + page.text("#patches"))
    page.load()
    (facts / "cardinfo.php").unlink()
    click("#decks [aria-label='Edit Fox deck']")
    wait("!document.getElementById('deck').hidden && document.getElementById('d-count-main').textContent === '45'")
    wait("document.getElementById('d-kinds').textContent.includes('monsters')")
    page.expect("the stars are remembered, and the list begins with all cards", ev("localStorage.getItem('tagforce.stars')") == '["own:deck.corvina"]' and ev("document.getElementById('d-starred').getAttribute('aria-pressed')") == "false")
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
    wait("document.querySelectorAll('#decks li').length === 2")
    page.expect("the same cards for another character", "Chumley Huffington" in page.text("#decks") and "Chazz Princeton" in page.text("#decks"), page.text("#decks"))
    for _ in range(2):
        click("#decks [aria-label^=Edit]")
        wait("!document.getElementById('deck').hidden")
        click("#d-delete")
        click("#d-delete")
        wait("document.getElementById('deck').hidden")
    wait("document.getElementById('decks-section').hidden")
    ev("[...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('fox')).querySelector('[aria-label^=Remove]').click()")
    wait("!document.getElementById('patches').textContent.includes('fox')")
    cdp.call("Emulation.clearDeviceMetricsOverride")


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
