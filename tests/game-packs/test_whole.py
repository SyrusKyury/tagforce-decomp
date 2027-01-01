"""The whole way of a booster pack and of a password, with the merged code: the patch of the editor, the files of the page, the cards and packs of the host,
the game's shop, its password machine and its collection. No game data: the disc is invented. (F434-W03-D)

page_check.py runs `play` on the .zip that the editor in Chromium really made."""
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
FOLDER = HERE / "whole"
sys.path.insert(0, str(ROOT / "tests/pointer"))
import run  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there
SUITE = json.loads((FOLDER / "suite.json").read_text(encoding="utf-8"))
SOURCES = [ROOT / s for s in SUITE["sources"]]
FREE = [int(n) for n in re.findall(r"\d+", (ROOT / "platform/pc/card_ids.h").read_text(encoding="utf-8").split("= {")[1])]
DISC_PASSWORD = 7          # of the card in row n of the invented disc: 7 n


def missing():
    return run.missing_tools() or (None if shutil.which("node") else "needs node")


def disc(folder):
    """An invented disc: every number has a card but those left free for the player's, name "Old", 1500/1000. Returns row -> number."""
    cards = [n for n in range(4007, 6958) if n not in set(FREE[:460])][:2479]
    assert len(cards) == 2479
    rows, name = len(cards) + 1, "Old\0"
    row = {n: i + 1 for i, n in enumerate(cards)}
    words = lambda values, kind="H": struct.pack(f"<{len(values)}{kind}", *values)  # noqa: E731
    files = {"CARD_Name_E.bin": name.encode("utf-16-le"), "CARD_Desc_E.bin": name.encode("utf-16-le"), "CARD_Indx_E.bin": words([0, 0] * rows + [8, 8], "I"),
             "CARD_Sort_E.bin": words(range(rows)), "CARD_Prop.bin": words([v for n in [0, *cards] for v in ((n | 150 << 13 | 100 << 22 | 1 << 31, 1 << 4 | 4 << 8 | 1 << 15) if n else (0, 0))], "I"),
             "CARD_Pass.bin": words([r * DISC_PASSWORD for r in range(rows)], "I"), "CARD_IntID.bin": words([row.get(n, 0) for n in range(4000, 6958)] + [0xFFFF] * 2),
             "CARD_Genre.bin": bytes(rows * 6)}
    for empty in ("CARD_Top_E.bin", "DLG_Indx_E.bin", "DLG_Text_E.bin", "CARD_SamePict_E.bin"):
        files[empty] = bytes(8)
    for file, data in files.items():
        (Path(folder) / file).write_bytes(data)
    return {r: n for n, r in row.items()}


def make(folder, files, slots=None):
    """cards.bin and packs.bin from the texts of a patch, by the code of the page."""
    done = subprocess.run(["node", str(FOLDER / "make.js"), str(folder)], input=json.dumps({"files": files, "slots": slots or {}}), capture_output=True, text=True, timeout=120)
    if done.returncode:
        raise AssertionError(done.stderr)
    return json.loads(done.stdout)


def play(program, folder, *orders):
    """The answers of the game, one list of words for each order that answers (all but W)."""
    (Path(folder) / "orders").write_bytes(("\n".join(orders) + "\n\0").encode())
    done = subprocess.run([str(program)], cwd=folder, capture_output=True, text=True, timeout=120)
    if done.returncode:
        raise AssertionError(done.stdout[-2000:] + done.stderr + f" (exit {done.returncode})")
    return [line.split()[1:] for line in done.stdout.splitlines() if line.startswith("=")]


def program(tmp, replaced=None):
    """Builds play.c with the code of the repository, or with a wrong version of it. Returns the program."""
    sources = run.mutate(replaced, SOURCES, Path(tmp)) if replaced else SOURCES
    error = run.build(SUITE, FOLDER, Path(tmp), "gnu99", sources)
    if error:
        raise AssertionError(error)
    return Path(tmp) / "test"


FOX = '''id = "me.fox"
name = "Fox"
type = "monster"
race = "beast"
attribute = "wind"
level = 4
atk = 1700
def = 1000
abilities = ["normal"]
password = "00012345"
obtain = "found"
copies = 2
'''
OWL = FOX.replace("fox", "owl").replace("Fox", "Owl").replace('password = "00012345"\n', "").replace("copies = 2\n", "")
OWNED = FOX.replace("fox", "old").replace("Fox", "Old").replace("00012345", "00000070").replace('obtain = "found"\n', "").replace("copies = 2\n", "")
IN_PACK = '[[distribution]]\npack = "me.sky"\nrarity = "{}"\n'
SKY = '''id = "me.sky"
name = "Sky"
price = 150
slots = 3
message = "Fresh!"
look = 5
[[rarity]]
name = "rare"
weight = 1
[[game_card]]
number = 4017
rarity = "common"
[[game_card]]
number = 4018
rarity = "common"
'''
PATCH = {"fox/card.toml": FOX + IN_PACK.format("rare"), "owl/card.toml": OWL, "old/card.toml": OWNED, "packs/sky/pack.toml": SKY}

# a wrong version of one part that only the whole way shows: each breaks what one module expects of another
WRONG = [
    {"name": "own cards of a pack are numbers of the disc", "file": "platform/pc/packs.c", "replace": "        id = host_card_number(card - OWN_CARD);", "with": "        id = card - OWN_CARD + FIRST_ID;", "seen": "(4007, 48, 2)"},
    {"name": "bought cards stay in the shop", "file": "src/libshop/shop_gfx.c", "replace": "            inv_adjust_count(id, 1);", "with": "            ;", "seen": "[['0', '0'], ['0', '0'], ['0', '0']] !="},
    {"name": "the machine gives nothing", "file": "src/libpassword/states.c", "replace": "            inv_set_bit0(pw.card_id);", "with": "            ;", "seen": "], ['2', '0'], ['0'], ['0', '0']] !="},
    {"name": "a card that has to be found is owned", "file": "src/BOOT/inv.c", "replace": "host_card_found(id)", "with": "0", "seen": "['3', '0'], ['3', '0'], ['3', '0'], ['0', '0']] !="},
]


def way(test, program, folder):
    """From the patch to the collection, saving, taking the patch away and putting it back."""
    said = make(folder, PATCH)
    test.assertEqual((said["in"], said["out"]), (["Sky"], []))
    row = disc(folder)
    fox, owl, old = (int(a[0]) for a in play(program, folder, *(f"S{said['slots']['me.' + n]}" for n in ("fox", "owl", "old"))))
    test.assertEqual(play(program, folder, "K0", f"C{fox}", f"C{owl}", f"C{old}", "C4017"), [["1", "0"], ["0", "0"], ["0", "0"], ["3", "0"], ["0", "0"]])

    # two packs of the player and one of the game: 3 + 3 + 5 cards, the fox in each of the player's
    answers = play(program, folder, "B48", "B48", "B7", "B49", "K0", "O", f"C{fox}", "C4017", "C4018", "W")
    test.assertEqual(answers[:5], [["1"], ["1"], ["1"], ["0"], ["1", "500"]])
    bought = [tuple(map(int, c.split(":"))) for c in answers[5]]
    test.assertEqual(sorted(c for c in bought if c[1] == 48), [(fox, 48, 2), (4017, 48, 2), (4018, 48, 2)])
    test.assertEqual(sum(c[2] for c in bought if c[1] == 7), 5)
    test.assertEqual(answers[6:], [["2", "0"], ["2", "0"], ["2", "0"]])

    # what the recipe shows as owned: as many copies as there are, of a card of the player too, and each card counts for itself
    test.assertEqual(play(program, folder, f"D{old}", f"D{fox}", f"D{owl}"), [["1110", "11"], ["1100", "11"], ["0000", "11"]])
    # rented cards: 50 fit in the save, 3 as the game keeps them; more are refused
    test.assertEqual(play(program, folder, "N50", "N3", "N4", "N1", "N51"), [["50", "50", "1"], ["3", "3", "1"], ["4", "4", "1"], ["1", "1", "1"], ["1", "1", "1"]])

    # all cards at once: three of each, of the disc and of the player; asked again nothing changes
    test.assertEqual(play(program, folder, "U0", f"C{fox}", f"C{owl}", f"C{old}", "C4017", f"C{row[2479]}", "U0"), [[str(2479 + 3)], ["3", "0"], ["3", "0"], ["3", "0"], ["3", "0"], ["3", "0"], ["0"]])

    # the skins: all of them now; the worn one is in the save, and one the player does not have cannot be worn
    before = (Path(folder) / "save.bin").read_bytes()
    test.assertEqual(play(program, folder, "X4017", "U0", "X4017", "W"), [["0", "0", "0", "0", "0", "0"], [str(2479 + 3)], ["63", "0", "6", "5", "4", "5"]])
    test.assertEqual(play(program, folder, "X4017"), [["63", "5", "6", "5", "4", "5"]])
    (Path(folder) / "save.bin").write_bytes(before)

    # the password: up to as many as a deck can have, which are 2 and are there already; the owl has none
    test.assertEqual(play(program, folder, f"C{fox}", "P12345", f"C{fox}", "P99999999", f"C{owl}"), [["2", "0"], [str(fox)], ["2", "1"], ["0"], ["0", "0"]])
    (Path(folder) / "save.bin").rename(Path(folder) / "kept.bin")
    test.assertEqual(play(program, folder, "P12345", f"C{fox}", "P12345", f"C{fox}", "P12345", f"C{fox}", "W"), [[str(fox)], ["1", "1"], [str(fox)], ["2", "1"], [str(fox)], ["2", "1"]])
    test.assertEqual(play(program, folder, "P70", "P7", f"C{row[10]}"), [[str(row[10])], [str(row[1])], ["0", "1"]])        # 70 is of a card of the disc, which only becomes rentable

    # without the patch the save is good and the shop is the game's; with it again, in the slots the page remembers, the copies are there
    (Path(folder) / "kept.bin").rename(Path(folder) / "save.bin")
    (Path(folder) / "cards.bin").unlink()
    (Path(folder) / "packs.bin").unlink()
    test.assertEqual(play(program, folder, "K0", "B48", "B7", "P12345", f"C{fox}", "C4017", "W"), [["0", "0"], ["0"], ["1"], ["0"], ["0", "0"], ["2", "0"]])
    again = make(folder, {**PATCH, "ant/card.toml": OWL.replace("owl", "ant").replace("Owl", "Ant")}, said["slots"])
    test.assertEqual({k: again["slots"][k] for k in said["slots"]}, said["slots"])
    test.assertEqual(play(program, folder, f"S{said['slots']['me.fox']}", "K0", f"C{fox}", f"C{old}"), [[str(fox)], ["1", "0"], ["2", "0"], ["3", "0"]])


def way_of_the_editor(files, card, pack, password):
    """The texts of the .zip files of the editor: buys the pack until the card is there, then types its password. What went wrong, or ""."""
    with tempfile.TemporaryDirectory() as tmp, tempfile.TemporaryDirectory() as folder:
        said = make(folder, files)
        if pack not in said["in"]:
            return json.dumps(said)
        disc(folder)
        built = program(tmp)
        number = play(built, folder, f"S{said['slots'][card]}")[0][0]
        kind = 48 + said["in"].index(pack)
        before, *_, bought, after = play(built, folder, f"C{number}", *[f"B{kind}"] * 6, "O", f"C{number}", "W")
        if before[0] != "0" or not any(c.startswith(f"{number}:{kind}:") for c in bought) or int(after[0]) < 1:
            return f"pack: {before} {bought} {after}"
        (Path(folder) / "save.bin").unlink()
        typed = play(built, folder, f"P{int(password)}", f"C{number}")
        return "" if typed == [[number], ["1", "1"]] else f"password: {typed}"


class WholeWayTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if missing():
            if NEEDED:
                raise AssertionError(missing())
            raise unittest.SkipTest("NOT RUN: " + missing())

    def test_from_the_patch_to_the_collection(self):
        with tempfile.TemporaryDirectory() as tmp, tempfile.TemporaryDirectory() as folder:
            way(self, program(tmp), folder)

    def test_wrong_versions_of_one_part_are_seen(self):
        for wrong in WRONG:
            with self.subTest(wrong["name"]), tempfile.TemporaryDirectory() as tmp, tempfile.TemporaryDirectory() as folder:
                built = program(tmp, wrong)
                with self.assertRaises(AssertionError) as seen:
                    way(unittest.TestCase(), built, folder)
                self.assertIn("Lists differ", str(seen.exception))        # a wrong answer, not a program that stops
                self.assertIn(wrong["seen"], str(seen.exception))


if __name__ == "__main__":
    unittest.main()
