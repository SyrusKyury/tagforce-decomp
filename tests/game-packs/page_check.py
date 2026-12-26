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
        fill("p-search", typed)
        ev(f"document.querySelectorAll('#p-search ~ [role=listbox] li, .combo:has(#p-search) [role=listbox] li')[{n}].click()")

    def rarity(name, value):
        ev(f"(() => {{ const e = [...document.querySelectorAll('#p-cards select')].find(x => x.ariaLabel === {json.dumps('Rarity of ' + name)} || x.getAttribute('aria-label') === {json.dumps('Rarity of ' + name)}); e.value = '{value}'; e.dispatchEvent(new Event('change')); }})()")

    why = lambda: page.text("#p-why")  # noqa: E731
    state = lambda: page.text("#p-state")  # noqa: E731
    save = "#p-form button[type=submit]"

    def archive(name, files):
        path = Path(tmp) / name
        with zipfile.ZipFile(path, "w") as z:
            for entry, data in files.items():
                z.writestr(entry, data)
        return path

    page.load()
    ev("(async () => { for (const b of [...document.querySelectorAll('#patches button')].filter(b => b.textContent === 'Remove')) { b.click(); await new Promise(r => setTimeout(r, 100)); } })()")
    monster = cards_check.monster
    page.pick(archive("volpi.zip", {"volpe/card.toml": monster("me.volpe", "Volpe", 1700) + b'rarity = "ultra"\n', "lupo/card.toml": monster("me.lupo", "Lupo", 900)}))
    page.pick(archive("orso.zip", {"card.toml": monster("me.orso", "Orso", 1200)}))
    page.expect("without a pack the page has no list of packs", ev("document.getElementById('packs-section').hidden"))

    # ---- a new pack
    click("#new-pack")
    page.expect("a new pack has the odds of the game", [by_id("p-odds-" + r) for r in ("rare", "super-rare", "ultra-rare", "common")] == ["14", "4", "2", "0"] and state() == "Not in the shop")
    click(save)
    page.expect("a pack needs a name", "Give the pack a name" in page.text("#p-error") and not ev("document.getElementById('pack').hidden"))
    fill("p-name", "Bosco ☆")
    page.expect("it says what is missing", "card" in why() and state() == "Not in the shop", why())
    add("volpe")
    page.expect("a card of mine is found first and keeps its rarity", "Volpe" in page.text("#p-cards") and "1 Ultra Rare" in page.text("#p-count"), page.text("#p-count"))
    page.expect("the field is empty for the next one", by_id("p-search") == "")
    fill("p-search", "volpe")
    page.expect("a card that is in the pack is not offered again", "Volpe" not in ev("[...document.querySelectorAll('.combo:has(#p-search) [role=option]')].map(e => e.textContent).join('|')"))
    fill("p-slots", 3)
    page.expect("too few cards", "at least 3 different cards" in why(), why())
    add("mystical elf")
    add("4010")
    page.expect("cards of the game by name and by number", "Mystical Elf" in page.text("#p-cards") and "Baby Dragon" in page.text("#p-cards") and state() == "Ready", page.text("#p-cards") + why())
    page.expect("only rarities that the pack has are in the odds", "Ultra Rare 100%" in page.text("#p-best") and "other 2 are Common" in page.text("#p-best"), page.text("#p-best"))
    add("lupo")
    rarity("Lupo", "rare")
    page.expect("the odds follow the rarity", "Rare 88%, Ultra Rare 13%" in page.text("#p-best"), page.text("#p-best"))
    fill("p-odds-rare", 0)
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
    page.shot("pack-editor.png", 1280, 1000)
    page.shot("pack-editor-phone.png", 390, 1400)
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
    page.expect("all my cards at once", "Orso" in page.text("#p-cards") and "3 Common" in page.text("#p-count"), page.text("#p-count"))
    ev("[...document.querySelectorAll('#p-cards button')].find(b => b.getAttribute('aria-label') === 'Take out Lupo').click()")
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
    click("#e-password-new")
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
    wait("document.querySelectorAll('#packs li').length === 1")

    # ---- what happens to a pack when its cards go, and deleting it
    ev("(() => { const b = [...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('volpi')).querySelector('input'); b.click(); })()")
    wait("!document.getElementById('cards').textContent.includes('Volpe')")
    page.expect("a pack without its ultra rare card says so", "Not in the shop" in page.text("#packs") and "ultra-rare" in page.text("#packs"), page.text("#packs"))
    ev("(() => { const b = [...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('volpi')).querySelector('input'); b.click(); })()")
    wait("document.getElementById('cards').textContent.includes('Volpe')")
    page.expect("and is ready again with it", "Ready" in page.text("#packs"))
    click("#new-pack")
    fill("p-name", "Bosco ☆")
    add("4010")
    fill("p-slots", 1)
    click(save)
    wait("document.querySelectorAll('#packs li').length === 2")
    page.expect("two packs can have the same name", "Common" not in page.text("#packs .problem") and page.text("#packs .badge") == "Ready\nReady", page.text("#packs"))
    ev("[...document.querySelectorAll('#packs button')][1].click()")
    page.expect("a pack of Common cards opens with the usual odds", by_id("p-odds-rare") == "14" and "Common 100%" in page.text("#p-best"), page.text("#p-best"))
    click("#p-delete")
    page.expect("deleting asks once more", "again" in page.text("#p-error"))
    click("#p-delete")
    wait("document.querySelectorAll('#packs li').length === 1")
    click("#packs button")
    click("#p-delete")
    click("#p-delete")
    wait("document.getElementById('packs-section').hidden")
    page.expect("the cards of a deleted pack are still there, and the empty patch is gone", "Volpe" in page.text("#cards") and "My cards" not in page.text("#patches"), page.text("#patches"))
    page.pick(archive("sola.zip", {"pack.toml": b'id = "me.sola"\nname = "Sola"\nprice = 1\nslots = 1\n[[rarity]]\nname = "common"\nweight = 1\n[[game_card]]\nnumber = 4007\nrarity = "common"\n'}))
    page.expect("a patch with only a pack is taken", "sola added: 1 booster pack." in page.text("#message") and "Sola" in page.text("#packs"), page.text("#message"))


    # ---- a deck of a character
    lists = Path(tmp) / "tagforce-lists.txt"
    lists.write_text("\ufeffcharacter 5 Ada\r\ncharacter 9 Bruno\r\nfusion 4020\r\n", encoding="utf-8")
    click("#new-deck")
    page.expect("without the lists the form asks for them", not ev("document.getElementById('d-lists-box').hidden") and "Load the lists" in page.text("#d-character"), page.text("#d-character"))
    ev(f"(async () => {{ const t = new DataTransfer(); t.items.add(new File([{json.dumps(lists.read_text(encoding='utf-8'))}], 'tagforce-lists.txt')); const e = document.getElementById('d-lists'); e.files = t.files; e.dispatchEvent(new Event('change')); }})()")
    wait("document.getElementById('d-character').options.length === 3")
    fill("d-character", 9)
    click("#d-form button[type=submit]")
    page.expect("a deck needs a name", "Give the deck a name" in page.text("#d-error"), page.text("#d-error"))
    fill("d-name", "Storm")
    for typed in ("Volpe", *map(str, range(4007, 4021))):
        fill("d-search", typed)
        ev("document.querySelector('.combo:has(#d-search) [role=listbox] li').click()")
    page.expect("the Fusion Monster is not in the Main Deck", "Main Deck 42 of 40 to 80 · Extra Deck 3" in page.text("#d-count") and page.text("#d-state") == "Ready", page.text("#d-count") + page.text("#d-why"))
    ev("(() => { const e = document.getElementById('d-to-month'); e.value = '06'; e.dispatchEvent(new Event('change')); })()")
    page.expect("a month has its days", ev("document.getElementById('d-to-day').options.length") == 30 and "Part 2 and 3" in page.text("#d-days"), page.text("#d-days"))
    page.shot("deck-editor.png", 1280, 1000)
    page.shot("deck-editor-phone.png", 390, 1400)
    click("#d-form button[type=submit]")
    wait("document.querySelectorAll('#decks li').length === 1")
    page.expect("the deck is in the list and in the patch", "Bruno, part 1, 2, 3, 1 May to 30 June" in page.text("#decks") and "Ready" in page.text("#decks") and "1 deck of a character" in page.text("#patches"), page.text("#decks") + page.text("#patches"))
    ev("(() => { const b = [...document.querySelectorAll('#patches li')].find(l => l.textContent.includes('volpi')).querySelector('input'); b.click(); })()")
    wait("document.getElementById('decks').textContent.includes('Not played')")
    page.expect("without the patch of its card it is too small", "39 cards" in page.text("#decks") and "1 of its cards is not in a patch that is on" in page.text("#decks"), page.text("#decks"))
    page.load()
    click("#decks button")
    page.expect("everything comes back", [by_id(i) for i in ("d-character", "d-name", "d-from-month", "d-from-day", "d-to-month", "d-to-day")] == ["9", "Storm", "05", "1", "06", "30"] and "Yours, but not in a patch" in page.text("#d-cards"), page.text("#d-cards"))
    click("#d-delete")
    click("#d-delete")
    wait("document.getElementById('decks-section').hidden")


def main(argv):
    cards_check.scenario = lambda *_: None
    cards_check.editor = packs
    cards_check.booster_packs = lambda *_: None
    return cards_check.main(argv)


if __name__ == "__main__":
    sys.exit(cdp_check.run(main, sys.argv[1:]))
