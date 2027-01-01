#!/usr/bin/env python3
"""Makes banlists in the card editor in a headless Chromium, as an author does. usage: editor_check.py [--native] [--shots DIR]      as duel/release/browser-solo/cards_check.py, which runs these checks too"""
import json
import struct
import sys
import time
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parents[1] / "duel/release/browser-solo"), str(HERE.parents[1] / "tests/deck-builder")]
import cards_check  # noqa: E402
import cdp_check  # noqa: E402

CARD = 'schema = 1\nid = "ban.corvina"\nname = "Corvina"\ntype = "monster"\nabilities = ["effect"]\nattribute = "fire"\nrace = "beast"\nlevel = 4\natk = 1500\ndef = 1000\ndescription = "A fox."\n'


def program():
    """A program with the list of a new game at the address of card_limit_table: 83 cards, three of them not forbidden."""
    at = 0x0887544C - 0x08804000
    table = b"".join(struct.pack("<HH", 4100 + i, {0: 1, 1: 2, 2: 2}.get(i, 0)) for i in range(83))
    head = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF", 0xFFA0, 8, 1, 0, 52, 0, 0, 52, 32, 1, 0, 0, 0) + struct.pack("<8I", 1, 0x100, 0, 0, at + 400, at + 400, 7, 16)
    return head + bytes(0x100 - len(head) + at) + table + bytes(400 - len(table))


def banlists(page, tmp):
    import page_check as decks                               # tests/deck-builder: the invented disc
    cdp, ev = page.cdp, page.cdp.eval
    wait = lambda condition: cdp_check.wait_for(cdp, condition)  # noqa: E731

    def click(selector, n=0):
        ev(f"document.querySelectorAll({json.dumps(selector)})[{n}].click()")

    def named(label):
        ev(f"document.querySelector({json.dumps(f'#banlists [aria-label=' + json.dumps(label) + ']')}).click()")

    def add(typed, limit):
        click(f"#b-find [data-into='{limit}']")
        ev(f"(() => {{ const e = document.getElementById('b-search'); e.value = {json.dumps(typed)}; e.dispatchEvent(new Event('input')); }})()")
        time.sleep(0.25)
        click("#b-hits .d-add")

    def name(text):
        ev(f"(() => {{ const e = document.getElementById('b-name'); e.value = {json.dumps(text)}; e.dispatchEvent(new Event('input')); }})()")

    row = lambda k: page.text(f"#b-cards-{k} .d-tile .d-pic > span").split("\n")  # noqa: E731
    shelf = lambda: json.loads(ev("JSON.stringify(TFCards.get().banlists.map(x => [x.name, x.small]))"))  # noqa: E731
    shut = "document.getElementById('ban').hidden"
    cdp.call("Emulation.setDeviceMetricsOverride", width=1440, height=900, deviceScaleFactor=1, mobile=False)
    page.load()
    ev("TFDisc.drop()")
    page.load()
    patch = Path(tmp) / "corvina.zip"
    with zipfile.ZipFile(patch, "w") as z:
        z.writestr("corvina/card.toml", CARD)
    page.pick(patch)
    ev("TFCreator.go('banlists')")
    page.expect("the two lists of the game are there", shelf() == [["Default Settings", "Of the game. Add your disc to see its cards"], ["Second list of the game", "Of the game. 28 Forbidden, 53 Limited, 12 Semi-Limited"]], str(shelf()))
    named("Edit Default Settings")
    page.expect("the first one needs the disc, and says so", ev(shut) and "disc" in page.text("#message"), page.text("#message"))

    # ---- a new one
    click("#new-ban")
    wait("!" + shut + " && document.querySelectorAll('#b-hits li').length > 5")
    click("#b-form button[type=submit]")
    page.expect("a banlist needs a name", "Give the banlist a name" in page.text("#b-error"), page.text("#b-error"))
    add("corvina", 1)
    add("mystical elf", 0)
    add("pot of greed", 2)
    page.expect("a card goes where it was sent", [row(k) for k in ("forbidden", "limited", "semi")] == [["Mystical Elf"], ["Corvina"], ["Pot of Greed"]], str([row(k) for k in ("forbidden", "limited", "semi")]))
    add("pot of greed", 0)
    page.expect("not twice", page.text("#b-n-forbidden") == "1 card" and page.text("#b-n-semi") == "1 card" and ev("document.querySelector('#b-hits .d-add').disabled") and page.text("#b-hits li:first-child .d-n") == "2", page.text("#b-said"))
    click("#b-cards-semi .d-tile")
    click("#b-front [data-set='0']")
    page.expect("the card in front changes its limit", page.text("#b-n-forbidden") == "2 cards" and page.text("#b-n-semi") == "0 cards", page.text("#b-n-forbidden"))
    click("#b-undo")
    page.expect("undo", page.text("#b-n-semi") == "1 card")
    click("#b-cards-limited .d-tile")
    click("#b-front-cover")
    page.expect("its card on the cover", page.text("#b-what") == "Cover: Corvina" and page.text("#b-front-cover") == "Cover of the list", page.text("#b-what"))
    name("Casa")
    click("#b-form button[type=submit]")
    wait(shut)
    page.expect("it is on the shelf", shelf()[2:] == [["Casa", "1 Forbidden, 1 Limited, 1 Semi-Limited"]], str(shelf()))

    # ---- one of the game, changed
    named("Edit Second list of the game")
    wait("!" + shut)
    page.expect("with the cards of the game", [page.text("#b-n-" + k) for k in ("forbidden", "limited", "semi")] == ["28 cards", "53 cards", "12 cards"] and "takes the place" in page.text("#b-about"), page.text("#b-about"))
    page.shot("banlist.png", 1366, 860)
    ev("[...document.querySelectorAll('#b-cards-forbidden .d-tile')].find(e => e.title === 'Pot of Greed').dispatchEvent(new MouseEvent('dblclick', {bubbles: true}))")
    name("House rules")
    click("#b-form button[type=submit]")
    wait(shut)
    page.expect("it takes the place of the game's", [x[0] for x in shelf()] == ["Default Settings", "House rules", "Casa"] and "27 Forbidden" in shelf()[1][1], str(shelf()))
    page.load()
    page.expect("both are there after a reload", [x[0] for x in shelf()] == ["Default Settings", "House rules", "Casa"], str(shelf()))
    made = json.loads(ev("""(async () => { let blob; const make = URL.createObjectURL, go = HTMLAnchorElement.prototype.click; URL.createObjectURL = (b) => { blob = b; return make.call(URL, b); }; HTMLAnchorElement.prototype.click = () => {};
      TFCards.download(TFCards.get().patches.find(p => p.small.includes('banlist')).name); URL.createObjectURL = make; HTMLAnchorElement.prototype.click = go;
      const p = TFPatch.open(await TFPatch.unzip(new Uint8Array(await blob.arrayBuffer()))); return JSON.stringify([p.refused, p.banlists.map(x => [x.name, x.replaces || '', x.cover || 0, (x.card || []).length])]); })()"""))
    page.expect("the .zip has them", made == [[], [["Casa", "", "ban.corvina", 3], ["House rules", "second", 0, 92]]], str(made))
    named("Edit House rules")
    wait("!" + shut)
    click("#b-delete")
    click("#b-delete")
    wait(shut)
    page.expect("back to the list of the game", shelf()[1][0] == "Second list of the game" and len(shelf()) == 3, str(shelf()))

    # ---- the first list, from the author's disc
    game = Path(tmp) / "limits.zip"
    with zipfile.ZipFile(game, "w", zipfile.ZIP_DEFLATED) as z:
        for path, data in {**decks.small_disc(), "../SYSDIR/BOOT.BIN": program()}.items():
            z.writestr("PSP_GAME/SYSDIR/BOOT.BIN" if path.startswith("../") else "PSP_GAME/USRDIR/" + path, data)
    node = cdp.call("DOM.querySelector", nodeId=cdp.call("DOM.getDocument")["root"]["nodeId"], selector="#disc")["nodeId"]
    cdp.call("DOM.setFileInputFiles", files=[str(game)], nodeId=node)
    wait("TFCards.get().banlists[0].small.includes('Limited')")
    page.expect("with the disc the first list has its cards", shelf()[0] == ["Default Settings", "Of the game. 80 Forbidden, 1 Limited, 2 Semi-Limited"], str(shelf()[0]))
    named("Copy Default Settings")
    wait("!" + shut)
    page.expect("a copy of it is a list of its own", ev("document.getElementById('b-name').value") == "Copy of Default Settings" and page.text("#b-n-forbidden") == "80 cards" and "one more choice" in page.text("#b-about"), page.text("#b-about"))
    click("#b-cancel")
    click("#b-cancel")
    wait(shut)
    ev("(async () => { await TFDisc.drop(); for (const p of TFCards.get().patches) { await TFCards.remove(p.name); } TFCreator.go('cards'); })()")      # the next checks begin with an empty page
    page.expect("nothing is left", ev("TFCards.get().patches.length") == 0 and len(shelf()) == 2, str(shelf()))


if __name__ == "__main__":
    cards_check.scenario = cards_check.editor = cards_check.booster_packs = cards_check.deck_builder = lambda *_: None
    sys.exit(cdp_check.run(cards_check.main, sys.argv[1:]))
