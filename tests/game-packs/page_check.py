#!/usr/bin/env python3
"""Makes booster packs in the card editor in a headless Chromium, as an author does, and gives the .zip to the code of the game. (E02 of F434)

usage: page_check.py [--native] [--shots DIR]      as duel/release/browser-solo/cards_check.py, which runs these checks too"""
import json
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "duel/release/browser-solo"))
import cards_check  # noqa: E402
import cdp_check  # noqa: E402
sys.path.insert(0, str(HERE))
import test_whole as whole  # noqa: E402


def packs(page, tmp):
    ev, wait = page.cdp.eval, lambda condition: cdp_check.wait_for(page.cdp, condition)
    by_id = lambda i, what="value": ev(f"document.getElementById('{i}').{what}")  # noqa: E731

    def fill(i, value):
        ev(f"(() => {{ const e = document.getElementById('{i}'); e.value = {json.dumps(str(value))}; e.dispatchEvent(new Event('input', {{bubbles: true}})); }})()")

    def click(selector):
        ev(f"document.querySelector({json.dumps(selector)}).click()")

    def add(typed, n=0):
        found(typed)
        ev(f"document.querySelectorAll('#p-hits .d-add')[{n}].click()")

    def found(typed):
        fill("p-search", typed)
        time.sleep(0.25)
        return page.text("#p-hits b").split("\n")

    def rarity(name, value):
        ev(f"(() => {{ const e = [...document.querySelectorAll('#p-table .d-tile')].find(x => x.title === {json.dumps(name)}); e.click(); const on = document.querySelector('#p-front [aria-pressed=true]'); document.querySelector('#p-front [data-set={value}]').click(); on.click(); }})()")

    row = lambda k: page.text(f"#p-cards-{k} .d-pic > span").split("\n")  # noqa: E731
    drag = """(from, to) => { const t = new DataTransfer(), send = (e, k) => e.dispatchEvent(new DragEvent(k, {bubbles: true, cancelable: true, dataTransfer: t}));
      const a = document.querySelector(from), b = document.querySelector(to); send(a, 'dragstart'); send(b, 'dragover'); send(b, 'drop'); send(document.body.contains(a) ? a : b, 'dragend'); }"""

    why = lambda: page.text("#p-why")  # noqa: E731
    state = lambda: page.text("#p-state")  # noqa: E731
    save = "#p-form button[type=submit]"

    def archive(name, files):
        path = Path(tmp) / name
        with zipfile.ZipFile(path, "w") as z:
            for entry, data in files.items():
                z.writestr(entry, data)
        return path

    # no test asks the real sites for pictures and texts
    page.cdp.call("Page.addScriptToEvaluateOnNewDocument", source="window.TF_ART_URL = '/none/'; window.TF_FACTS_URL = '/none/cards'")
    page.cdp.call("Emulation.setDeviceMetricsOverride", width=1440, height=900, deviceScaleFactor=1, mobile=False)
    page.load()
    ev("(async () => { for (const b of [...document.querySelectorAll('#patches button')].filter(b => b.textContent === 'Remove')) { b.click(); await new Promise(r => setTimeout(r, 100)); } })()")
    monster = cards_check.monster
    page.pick(archive("volpi.zip", {"volpe/card.toml": monster("me.volpe", "Volpe", 1700) + b'rarity = "ultra"\n', "lupo/card.toml": monster("me.lupo", "Lupo", 900)}))
    page.pick(archive("orso.zip", {"card.toml": monster("me.orso", "Orso", 1200)}))
    page.expect("without a pack the page has no list of packs", ev("document.querySelectorAll('#packs article').length === 0"))

    # ---- a new pack
    click("#new-pack")
    page.expect("a new pack has the odds of the game", [by_id("p-odds-" + r) for r in ("rare", "super-rare", "ultra-rare", "common")] == ["14", "4", "2", "0"] and state() == "Not in the shop")
    click(save)
    page.expect("a pack needs a name", "Give the pack a name" in page.text("#p-error") and not ev("document.getElementById('pack').hidden"))
    fill("p-name", "Bosco ☆")
    page.expect("it says what is missing", "card" in why() and state() == "Not in the shop", why())
    add("blue-eyes white dragon")
    add("mystical elf")
    page.expect("a card of the game goes into the rarity it has there", row("ultra-rare") == ["Blue-Eyes White Dragon"] and row("common") == ["Mystical Elf"], str(row("ultra-rare")) + str(row("common")))
    rarity("Blue-Eyes White Dragon", "common")
    click("#p-own")
    page.expect("and all go back there at once", row("ultra-rare") == ["Blue-Eyes White Dragon"], str(row("ultra-rare")))
    for _ in range(5):
        click("#p-undo")
    page.expect("the pack is empty again", page.text("#p-count") == "" or "0" in page.text("#p-count") or row("ultra-rare") == row("common") == [], page.text("#p-count"))
    click("#p-find [data-into=ultra-rare]")
    add("volpe")
    light = "[...document.querySelectorAll('#p-table [data-rarity] .d-tile')].filter(e => e.title === 'Volpe').map(e => { const l = e.querySelector('.light'); return l ? l.className + ' ' + [...l.children].map(x => x.className).join() : 'none'; }).join()"
    wait("!!document.querySelector('#p-table .light')")
    page.expect("the rare cards of a pack shine as in the list", ev(light) == "light r-ultra light-name,light-foil", ev(light))
    page.expect("a card of mine goes into the row that was chosen", row("ultra-rare") == ["Volpe"] and page.text("#p-count") == "1 Ultra Rare", page.text("#p-count"))
    page.expect("a card that is in the pack says where and is not added again", page.text("#p-hits li .d-n") == "UR" and ev("document.querySelector('#p-hits .d-add').disabled"))
    click(".p-row[data-rarity=common] .p-title")
    fill("p-slots", 3)
    page.expect("too few cards", "at least 3 different cards" in why(), why())
    add("mystical elf")
    add("4010")
    page.expect("cards of the game by name and by number", "Mystical Elf" in page.text("#p-table") and "Baby Dragon" in page.text("#p-table") and state() == "Ready", page.text("#p-table") + why())
    page.expect("only rarities that the pack has are in the odds", "Ultra Rare 100%" in page.text("#p-best") and "other 2 are Common" in page.text("#p-best"), page.text("#p-best"))
    add("lupo")
    rarity("Lupo", "rare")
    page.expect("the odds follow the rarity", "Rare 88%, Ultra Rare 13%" in page.text("#p-best"), page.text("#p-best"))
    page.expect("and stands at each row", page.text("#p-chance-rare") == "in 88% of the packs" and "the other 2 cards of a pack" == page.text("#p-chance-common"), page.text("#p-chance-rare") + page.text("#p-chance-common"))
    ev(f"({drag})('#p-cards-rare .d-tile', '#p-cards-super-rare')")
    page.expect("dragging a card to another row", "Lupo" in row("super-rare") and page.text("#p-n-rare") == "0 cards", str(row("super-rare")))
    ev("document.querySelector('#p-cards-super-rare .d-tile').focus()")
    ev("document.activeElement.dispatchEvent(new KeyboardEvent('keydown', {key: '2', bubbles: true, cancelable: true}))")
    page.expect("or a number, and it stays in hand", "Lupo" in row("rare") and ev("document.activeElement.title") == "Lupo", ev("document.activeElement.title"))
    page.expect("the number puts it there in a second rarity", "Lupo" in row("super-rare") and page.text("#p-n-super-rare") == "1 card", str(row("super-rare")))
    ev("document.activeElement.dispatchEvent(new KeyboardEvent('keydown', {key: '3', bubbles: true, cancelable: true}))")
    page.expect("and the number of a row where it is takes it out of that one", page.text("#p-n-super-rare") == "0 cards" and "Lupo" in row("rare"), str(row("super-rare")))
    ev(f"({drag})('#p-cards-rare .d-tile', '#p-hits')")
    page.expect("dragging it away takes it out", page.text("#p-n-rare") == "0 cards")
    click("#p-undo")
    page.expect("undo brings it back", "Lupo" in row("rare"))
    drawn = json.loads(ev("""JSON.stringify((() => { const all = {}; for (let i = 0; i < 400; i++) { document.getElementById(i ? 'p-opened-again' : 'p-open').click();
      const c = [...document.querySelectorAll('#p-opened-cards .d-tile')].map(e => e.title), r = [...document.querySelectorAll('#p-opened-cards figcaption')].map(e => e.textContent);
      if (new Set(c).size !== 3) { return 'a card twice'; } all[r[2]] = (all[r[2]] || 0) + 1; } return all; })())"""))
    page.expect("a pack opens as in the shop: the best card last, by the odds, no card twice", set(drawn) == {"Rare", "Ultra Rare"} and 310 < drawn["Rare"] < 385, str(drawn))
    page.shot("pack-opened.png", 1440, 900)
    ev("document.getElementById('p-opened-skip').click()")
    page.expect("the animation can be skipped, and the page remembers it", not ev("document.querySelector('#p-opened .pk-stage') !== null") and ev("localStorage.getItem('tf-pack-skip')") == "1")
    ev("document.getElementById('p-opened-skip').click()")
    click("#p-opened-close")
    fill("p-odds-rare", 0)
    page.expect("the row says it too", page.text("#p-chance-rare") == "never comes out", page.text("#p-chance-rare"))
    page.expect("a card that would never come out is named", "Rare cards must be at least 1" in why(), why())
    fill("p-odds-rare", 6)
    fill("p-price", 70000)
    page.expect("a price that is too high", "65535" in why(), why())
    click(save)
    page.expect("is not saved", "Not saved. The price" in page.text("#p-error") and not ev("document.getElementById('pack').hidden"), page.text("#p-error"))
    fill("p-price", 120)
    fill("p-message", 'Odora di "resina"')
    fill("p-look", 17)
    choose = """(async (w, h) => { const c = Object.assign(document.createElement('canvas'), { width: w, height: h }), g = c.getContext('2d');
      const colors = ['#c02020', '#20a020', '#2040c0', '#d0b020']; colors.forEach((x, i) => { g.fillStyle = x; g.fillRect(0, i * h / 4, w, h / 4); });
      const t = new DataTransfer(); t.items.add(new File([await new Promise(r => c.toBlob(r, 'image/jpeg'))], 'mine.jpg', { type: 'image/jpeg' }));
      const e = document.getElementById('p-art'); e.files = t.files; e.dispatchEvent(new Event('change')); })"""
    pixel = lambda n, x, y: ev(f"[...document.querySelectorAll('#p-art-view canvas')[{n}].getContext('2d').getImageData({x}, {y}, 1, 1).data].slice(0, 3).join()")  # noqa: E731
    ev(choose + "(900, 600)")
    wait("document.querySelectorAll('#p-art-view canvas').length === 4 && document.getElementById('p-art-note').textContent")
    page.expect("a wide picture: its middle, and it says so", "twice as high as wide" in page.text("#p-art-note"))
    ev("document.querySelector('#p-art-view').replaceChildren()")
    ev(choose + "(300, 600)")
    wait("document.querySelectorAll('#p-art-view canvas').length === 4")
    sizes = ev("[...document.querySelectorAll('#p-art-view canvas')].map(c => c.width + 'x' + c.height).join()")
    page.expect("the pack, the box, its side and the icon", sizes == "128x256,128x64,32x64,20x40" and page.text("#p-art-note") == "", sizes + page.text("#p-art-note"))
    red, blue = [int(v) for v in pixel(0, 40, 40).split(",")], [int(v) for v in pixel(1, 64, 20).split(",")]
    page.expect("the pack is the whole picture, the box its lower part", red[0] > 150 and red[2] < 90 and blue[2] > 150 and blue[0] < 90, f"{red} {blue}")
    page.expect("the look of the game is not asked for then", ev("document.getElementById('p-look').closest('label').hidden"))
    page.shot("pack-settings.png", 1440, 900)
    ev("document.getElementById('p-settings').open = false")
    names = [n for i, n in enumerate(json.loads((ROOT / "duel/release/browser-solo/game_cards.json").read_text(encoding="utf-8")).values()) if i % 40 == 7][:44]
    before = page.text("#p-count")
    for k, some in (("super-rare", names[:6]), ("rare", names[6:18]), ("common", names[18:])):
        (Path(tmp) / f"{k}.txt").write_text("\n".join(some) + "\n1 Nobody knows this\n", encoding="utf-8")
        click(f"#p-find [data-into={k}]")
        node = page.cdp.call("DOM.querySelector", nodeId=page.cdp.call("DOM.getDocument")["root"]["nodeId"], selector="#p-file")["nodeId"]
        page.cdp.call("DOM.setFileInputFiles", files=[str(Path(tmp) / f"{k}.txt")], nodeId=node)
        wait(f"document.getElementById('p-said').textContent.includes('from {k}.txt')")
    page.expect("a list of names goes into the chosen row", page.text("#p-n-super-rare") == "6 cards" and "not in the game, left out: 1 Nobody knows this" in page.text("#p-said"), page.text("#p-n-super-rare") + page.text("#p-said"))
    page.shot("pack-editor.png", 1440, 900)
    page.shot("pack-editor-phone.png", 390, 844)
    for _ in range(3):
        click("#p-undo")
    page.expect("undo takes each list back", page.text("#p-count") == before, page.text("#p-count"))
    click(save)
    wait("document.getElementById('pack').hidden && document.getElementById('packs').textContent.includes('Bosco')")
    page.expect("the pack is in the list", "Bosco ☆120 DP, 3 cards in a pack, 4 different cards" in page.text("#packs") and "Ready" in page.text("#packs"), page.text("#packs"))
    page.shot("packs.png", 1280, 1000)

    # ---- after a reload, and cards of two patches
    page.load()
    page.expect("it is there after a reload", "Bosco ☆" in page.text("#packs"))
    click("#packs button")
    wait("document.querySelectorAll('#p-art-view canvas').length === 4")
    page.expect("with its picture", not ev("document.getElementById('p-art-remove').hidden"))
    page.expect("everything comes back", [by_id(i) for i in ("p-name", "p-price", "p-slots", "p-message", "p-look", "p-odds-rare", "p-odds-ultra-rare")] == ["Bosco ☆", "120", "3", 'Odora di "resina"', "17", "6", "2"]
                and page.text("#p-count") == "2 Common · 1 Rare · 1 Ultra Rare", page.text("#p-count"))
    click("#p-all")
    page.expect("all my cards at once", "Orso" in page.text("#p-table") and "3 Common" in page.text("#p-count"), page.text("#p-count"))
    page.expect("with the rarity of each", row("rare") == ["Lupo"] and "Orso" in row("common"), str(row("rare")))
    ev("document.querySelector('#p-cards-rare .d-tile').dispatchEvent(new MouseEvent('contextmenu', {bubbles: true, cancelable: true}))")
    click("#p-cancel")
    page.expect("leaving with changes asks first", "not saved" in page.text("#p-error") and not ev("document.getElementById('pack').hidden"))
    click(save)
    wait("document.getElementById('pack').hidden")

    page.cdp.call("Browser.setDownloadBehavior", behavior="allow", downloadPath=str(tmp))

    def download(*names):
        """The texts of the .zip files that the page gives for these patches."""
        files = {}
        for name in names:
            for old in Path(tmp).glob("*.zip"):
                old.unlink()
            ev(f"[...document.querySelectorAll('#patches button')].find(b => b.getAttribute('aria-label') === 'Download {name}').click()")
            for _ in range(100):
                ready = [f for f in Path(tmp).glob("*.zip") if f.stat().st_size and zipfile.is_zipfile(f)]
                if ready:
                    break
                time.sleep(0.1)
            page.expect(f"{name} is downloaded", len(ready) == 1)
            with zipfile.ZipFile(ready[0]) as z:
                files.update({f"{name}/{n}": z.read(n).decode() for n in z.namelist() if n.endswith(".toml")})
        return files

    files = download("volpi", "orso", "My cards")
    page.expect("the pack is in the patch of what is made here, the cards stay in theirs", sorted(files) == ["My cards/packs/bosco/pack.toml", "orso/orso/card.toml", "volpi/lupo/card.toml", "volpi/volpe/card.toml"], str(sorted(files)))
    page.expect("the card that was taken out has no pack", "distribution" not in files["volpi/lupo/card.toml"] and 'pack = "custom.bosco"' in files["volpi/volpe/card.toml"], files["volpi/lupo/card.toml"])
    if shutil.which("node"):
        made = subprocess.run(["node", str(HERE / "packs.js"), str(Path(tmp) / "packs.bin")], input=json.dumps({"files": files, "slots": {"me.volpe": 3, "me.orso": 5}}), capture_output=True, text=True)
        said = json.loads(made.stdout or "{}")
        page.expect("the page of the game takes it", said.get("in") == ["Bosco ☆"] and said["out"] == said["notes"] == said["refused"] == [] and (Path(tmp) / "packs.bin").stat().st_size > 44, made.stdout + made.stderr)

    # ---- the same files in the game: bought, opened, and a password typed (F434-W03-D)
    page.pick(archive("gufo.zip", {"gufo/card.toml": monster("me.gufo", "Gufo", 1400)}))
    wait("document.getElementById('cards').textContent.includes('Gufo')")
    ev("[...document.querySelectorAll('#cards button')].find(b => b.getAttribute('aria-label') === 'Edit Gufo').click()")
    wait("!document.getElementById('editor').hidden")
    ev("(() => { const e = document.getElementById('e-obtain'); e.value = 'found'; e.dispatchEvent(new Event('change', {bubbles: true})); })()")
    password = by_id("e-password")
    click("#editor button[type=submit]")
    wait("document.getElementById('editor').hidden")
    click("#new-pack")
    fill("p-name", "Notte")
    add("gufo")
    add("4010")
    add("4012")
    fill("p-slots", 3)
    click(save)
    wait("document.getElementById('pack').hidden")
    made = download("gufo", "My cards")
    why_not = whole.missing()
    if why_not:
        page.expect("the whole way needs its tools here: " + why_not, not whole.NEEDED)
        print("  NOT RUN the whole way into the game: " + why_not)
    else:
        page.expect("the editor's password has 8 digits", len(password) == 8 and password.isdigit(), password)
        wrong = whole.way_of_the_editor(made, "me.gufo", "Notte", password)
        page.expect("a pack and a password of the editor work in the game's shop and machine", wrong == "", wrong)
    ev("[...document.querySelectorAll('#packs button')].find(b => b.getAttribute('aria-label') === 'Edit Notte').click()")
    click("#p-delete")
    click("#p-delete")
    wait("document.querySelectorAll('#packs article').length === 1")

    # ---- what happens to a pack when its cards go, and deleting it
    ev("(() => { const b = [...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('volpi')).querySelector('input'); b.click(); })()")
    wait("!document.getElementById('cards').textContent.includes('Volpe')")
    page.expect("a pack without its ultra rare card says so", "ultra-rare" in page.text("#packs .not-ready"), page.text("#packs"))
    ev("(() => { const b = [...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('volpi')).querySelector('input'); b.click(); })()")
    wait("document.getElementById('cards').textContent.includes('Volpe')")
    page.expect("and is ready again with it", "Ready" in page.text("#packs"))
    click("#new-pack")
    fill("p-name", "Bosco ☆")
    add("4010")
    fill("p-slots", 1)
    click(save)
    wait("document.querySelectorAll('#packs article').length === 2")
    page.expect("two packs can have the same name", "Common" not in page.text("#packs .problem") and ev("document.querySelectorAll('#packs .not-ready').length") == 0, page.text("#packs"))
    ev("[...document.querySelectorAll('#packs button')][1].click()")
    page.expect("a pack of Common cards opens with the usual odds", by_id("p-odds-rare") == "14" and "Common 100%" in page.text("#p-best"), page.text("#p-best"))
    click("#p-delete")
    page.expect("deleting asks once more", "again" in page.text("#p-error"))
    click("#p-delete")
    wait("document.querySelectorAll('#packs article').length === 1")
    click("#packs button")
    click("#p-delete")
    click("#p-delete")
    wait("document.querySelectorAll('#packs article').length === 0")
    page.expect("the cards of a deleted pack are still there, and the empty patch is gone", "Volpe" in page.text("#cards") and "My cards" not in page.text("#patches"), page.text("#patches"))
    page.pick(archive("sola.zip", {"pack.toml": b'id = "me.sola"\nname = "Sola"\nprice = 1\nslots = 1\n[[rarity]]\nname = "common"\nweight = 1\n[[game_card]]\nnumber = 4007\nrarity = "common"\n'}))
    page.expect("a patch with only a pack is taken", "sola added: 1 booster pack." in page.text("#message") and "Sola" in page.text("#packs"), page.text("#message"))
    page.cdp.call("Emulation.clearDeviceMetricsOverride")


    # ---- the order of the cards is that of their names, not of their ids
    names = page.text("#cards h3").split("\n")
    page.expect("the cards are in the order of their names", names == sorted(names, key=str.lower) and len(names) > 2, str(names))


def main(argv):
    cards_check.scenario = lambda *_: None
    cards_check.editor = packs
    cards_check.booster_packs = cards_check.deck_builder = lambda *_: None
    return cards_check.main(argv)


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
