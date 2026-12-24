"""Videos in a patch: the reader of the page (card_patch.js), the file that the page writes (game_cards.js) and platform/pc/clip.c, which reads it.
No game data. (T01 in JavaScript, R08 and R10 of F458)"""
import base64
import json
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
PLAYER = HERE.parent / "player"
sys.path.insert(0, str(PLAYER))
import clips  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there
SHORT = clips.clip([clips.jpeg(v) for v in (30, 60, 90)], [3] * 40)
MONSTER = 'id = "me.{0}"\nname = "{0}"\ntype = "monster"\nrace = "beast"\nattribute = "wind"\nlevel = 4\natk = 1700\ndef = 1000\nabilities = ["effect"]\n'
SPELL = 'id = "me.{0}"\nname = "{0}"\ntype = "spell"\n'


def run(mode, value, *args):
    done = subprocess.run(["node", str(HERE / "run.js"), mode, *map(str, args)], input=json.dumps(value), capture_output=True, text=True, timeout=120)
    if done.returncode:
        raise AssertionError(done.stderr)
    return json.loads(done.stdout)


def packed(files):
    return {path: base64.b64encode(data.encode() if isinstance(data, str) else data).decode() for path, data in files.items()}


class PageClipTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which("gcc") or not shutil.which("node"):
            if NEEDED:
                raise AssertionError("gcc or node is missing")
            raise unittest.SkipTest("NOT RUN: gcc or node is missing")
        cls.folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.folder.cleanup)
        cls.at = Path(cls.folder.name)
        cls.rule, cls.summoned, cls.ignition = run("scripts", [{"timing": "always", "action": "direct_attack"}, {"timing": "normal_summon", "action": "draw", "n": 1}, {"timing": "ignition", "action": "draw", "n": 1}])
        subprocess.run(["gcc", "-std=gnu11", "-O1", "-w", "-iquote", str(ROOT / "include"), "-iquote", str(ROOT / "platform/pc"), str(ROOT / "platform/pc/clip.c"), str(PLAYER / "clip_test.c"),
                        "-o", str(cls.at / "clip")], check=True)

    def game(self, *args, file="clips.bin"):
        done = subprocess.run([str(self.at / "clip"), *map(str, args)], capture_output=True, text=True, timeout=120, env={"TAGFORCE_CLIPS": str(self.at / file)})
        self.assertEqual(done.returncode, 0, done.stderr)
        return done.stdout

    def open(self, files):
        return run("open", {"files": packed(files)})

    def test_the_page_and_the_game_say_the_same(self):
        chance = random.Random(458)
        tries = [SHORT, clips.clip([clips.jpeg(9)] * 75, rate=15), clips.clip([clips.jpeg(9)] * 76, rate=15), clips.clip([clips.jpeg(9)] * 151), clips.clip([clips.jpeg(9)], [1] * 110250),
                 clips.clip([clips.jpeg(9)], [1] * 110251), clips.clip([]), b"", *(SHORT[:n] for n in range(0, 40)), SHORT + b"\0"]
        tries += [SHORT[:i] + bytes([SHORT[i] ^ 1 << bit]) + SHORT[i + 1:] for i in range(34) for bit in range(8)]
        for _ in range(300):
            b = bytearray(SHORT)
            for _ in range(chance.randint(1, 4)):
                b[chance.randrange(40)] = chance.choice((0, 1, 0x7F, 0xFF, chance.randrange(256)))
            tries.append(bytes(b))
        (self.at / "list").write_bytes(b"".join(struct.pack("<I", len(t)) + t for t in tries))
        game = [line[0] == "1" for line in self.game("check", self.at / "list").splitlines()]
        self.assertEqual([why is None for why in run("check", [base64.b64encode(t).decode() for t in tries])], game)
        self.assertEqual((game[:8], len(game)), ([True, True, False, False, True, False, False, False], len(tries)))

    def test_which_card_can_have_which(self):
        every = {f"{n}.clip": SHORT for n in ("summon", "attack", "activate", "field", "effect-a", "effect-b")}
        for card, good in ((MONSTER, {"summon", "attack", "effect-a"}), (SPELL, {"activate", "effect-a"}), (SPELL + 'subtype = "field"\n', {"activate", "field", "effect-a"}), (SPELL.replace("spell", "trap"), {"activate", "effect-a"})):
            got = self.open({f"x/{p}": d for p, d in {"card.toml": card.format("x"), "effect-a.lua": self.ignition, **every}.items()})
            self.assertEqual((got["cards"], set(got["clips"]["me.x"])), (["me.x"], good))
            self.assertEqual({r[1].split(",")[1].split()[0] for r in got["refused"]}, set(every) - {f"{g}.clip" for g in good})

    def test_a_wrong_video_leaves_the_card(self):
        got = self.open({"x/card.toml": MONSTER.format("x"), "x/summon.clip": SHORT[:-1], "x/attack.clip": b"MP4", "x/attack.mp4": b"MP4", "loose.clip": SHORT})
        self.assertEqual((got["cards"], got["clips"]), (["me.x"], {}))
        self.assertEqual(sorted(got["refused"]), [["x", "the card works, attack.mp4 is not used: choose the video in the card editor, which converts it"],
                                                  ["x", "the card works, its video attack.clip does not: it is not a video made by the card editor"], ["x", "the card works, its video summon.clip does not: it is damaged"]])
        self.assertIn("x/summon.clip", got["files"])         # the editor keeps the file

    def test_the_file_for_the_game(self):
        two = clips.clip([clips.jpeg(200)] * 2)
        files = {"fox/card.toml": MONSTER.format("fox"), "fox/effect-a.lua": self.rule, "fox/effect-b.lua": self.summoned, "fox/effect-c.lua": self.ignition,
                 "fox/summon.clip": SHORT, "fox/effect-a.clip": SHORT, "fox/effect-c.clip": two, "gale/card.toml": SPELL.format("gale"), "gale/activate.clip": two, "owl/card.toml": MONSTER.format("owl")}
        said = run("build", {"files": packed(files), "slots": {"me.gale": 7}}, self.at)
        self.assertEqual(said["slots"], {"me.gale": 7, "me.fox": 0, "me.owl": 1})
        self.assertEqual(said["out"], [["fox", "effect-a.clip is not shown: nobody activates this effect, or it does not work in the game yet"]])
        # card, moment, effect: the rule is no effect of the game, so effect-c is its second one
        asked = [(5000, 0, 0), (5000, 1, 0), (5000, 4, 1), (5000, 4, 0), (5007, 2, 0), (5007, 4, 0), (5001, 0, 0)]
        numbers = [int(n) for n in self.game("find", *[x for a in asked for x in a]).split()]
        self.assertEqual([n >= 0 for n in numbers], [True, False, True, False, True, True, False])
        self.assertEqual([self.game("play", numbers[i]).split("| ")[1].split(",")[1] for i in (0, 2, 4)], [" 3 pictures", " 2 pictures", " 2 pictures"])

    def test_without_videos_nothing_changes(self):
        files = {"fox/card.toml": MONSTER.format("fox")}
        self.assertEqual((run("build", {"files": packed(files)}, self.at)["out"], (self.at / "clips.bin").read_bytes()), ([], b""))
        self.assertEqual(self.open(files)["files"], ["fox/card.toml"])

    def test_no_room(self):
        files = {"a/card.toml": MONSTER.format("a"), "a/summon.clip": SHORT, "a/attack.clip": SHORT}
        room = 16 + 16 + (len(SHORT) + 15 & ~15)
        said = run("build", {"files": packed(files), "most": room}, self.at)
        self.assertEqual(said["out"], [["a", "no room for summon.clip: the videos of all cards can have 0 MB together"]])
        self.assertEqual(len((self.at / "clips.bin").read_bytes()), room)


if __name__ == "__main__":
    unittest.main()
