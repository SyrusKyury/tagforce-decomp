"""platform/pc/packs.c on synthetic pack files, with the address and undefined behavior sanitizers. No game data. (K01 to K07 of F434)"""
import collections
import os
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there
COMMON, RARE, SUPER, ULTRA = [4010, 4011, 4012, 4013, 4014, 4015], [4100, 4101], [4200], [4300]


def pack(name="Sky", message="Hello", price=150, size=5, look=3, cards=(COMMON, RARE, SUPER, ULTRA), odds=(0, 14, 4, 2), picture=0, instead=0):
    return {"name": name, "message": message, "price": price, "size": size, "look": look, "cards": cards, "odds": odds, "picture": picture, "instead": instead}


def build(packs, version=2, count=None):
    """The file as platform/pc/packs.c describes it. cards and odds: the rarities from Common on; those that are not given have nothing."""
    records, body, at = b"", b"", 12 + 44 * len(packs)
    for p in packs:
        offsets = []
        for block in (p["name"].encode("utf-16-le") + b"\0\0", p["message"].encode("utf-16-le") + b"\0\0", b"".join(struct.pack("<H", c) for r in p["cards"] for c in r)):
            offsets.append(at + len(body))
            body += block
        records += struct.pack("<4IHBB7H7BB2x", *offsets, p["picture"], p["price"], p["size"], p["look"], *(len(r) for r in [*p["cards"], [], [], []][:7]), *[*p["odds"], 0, 0, 0][:7], p["instead"])
    return b"TFPK" + struct.pack("<II", version, len(packs) if count is None else count) + records + body


class GamePackTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which("gcc"):
            if NEEDED:
                raise AssertionError("gcc is missing")
            raise unittest.SkipTest("NOT RUN: gcc is missing")
        cls.folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.folder.cleanup)
        cls.program, cls.file = Path(cls.folder.name) / "packs", Path(cls.folder.name) / "packs.bin"
        subprocess.run(["gcc", "-std=gnu11", "-g", "-O1", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-fno-builtin-malloc",
                        "-iquote", str(ROOT / "include"), str(ROOT / "platform/pc/packs.c"), str(HERE / "packs_test.c"), "-o", str(cls.program)], check=True)

    def run_file(self, data, *args, own=""):
        self.file.write_bytes(data)
        done = subprocess.run([str(self.program), *args], capture_output=True, text=True, timeout=60, env={"TAGFORCE_PACKS": str(self.file), "OWN": own, "PATH": os.environ["PATH"], "ASAN_OPTIONS": "detect_leaks=0"})
        self.assertEqual(done.returncode, 0, done.stdout[-500:] + done.stderr[-3000:])
        return done.stdout, done.stderr

    def sold(self, *packs, own=""):
        out, err = self.run_file(build(packs), own=own)
        return int(out.split()[0]), err

    def test_k01_values_and_texts(self):
        p = pack(name="Cielo ☆ è", message="", price=65535, size=10, look=47)
        out, err = self.run_file(build([p]))
        # 10 cards: 4010 4012 4014 4100 4200 4300 are even
        self.assertEqual(out.splitlines()[1], "65535 10 47 60 0 " + "".join(f"{ord(c):04x}" for c in p["name"]) + " ")
        self.assertEqual(err, "")
        many = [pack(name="N" * 40, message="m" * 120, price=i, look=i) for i in range(48)]
        lines = self.run_file(build(many))[0].splitlines()
        self.assertEqual([lines[0], lines[1].split()[0], lines[48].split()[:3]], ["48", "0", ["47", "5", "47"]])

    def test_k01_without_a_file_nothing_is_said(self):
        self.assertEqual(self.run_file(b""), ("0\n", ""))
        done = subprocess.run([str(self.program)], capture_output=True, text=True, env={"ASAN_OPTIONS": "detect_leaks=0"})
        self.assertEqual((done.returncode, done.stdout, done.stderr), (0, "0\n", ""))

    def test_k02_damaged_files(self):
        good = build([pack(), pack(name="Second", cards=([4020, 0x8003], [4110], [], []), odds=(0, 1, 0, 0), size=2)])
        self.assertEqual(self.run_file(good, own="3")[0].split()[0], "2")
        for data, why in ((b"text", "not a pack file"), (b"XXXX" + good[4:], "not a pack file"), (build([pack()], version=3), "another version"),
                          (build([pack()], count=49), "number of packs"), (build([pack()], count=2)[:60], "number of packs"), (good + bytes(8 << 20), "too large")):
            out, err = self.run_file(data)
            self.assertEqual((out, why in err, err.count("\n")), ("0\n", True, 1), err)
        for n in range(1, len(good)):
            sold = int(self.run_file(good[:n], own="3")[0].split()[0])
            self.assertLessEqual(sold, 1, n)                       # the last bytes are cards of the second pack
            if n >= len(good) - 6:
                self.assertEqual(sold, 1, n)                       # and the first one is whole
        for at in range(12 + 64):                                  # every byte of the head and of the records
            for value in (0, 1, 0x7f, 0xff):
                self.run_file(good[:at] + bytes([value]) + good[at + 1:], own="3")
        for off in (len(good), len(good) - 1, 0xfffffff0, 0x80000000, 11):
            for field in (0, 4, 8):
                self.assertEqual(self.run_file(good[:12 + field] + struct.pack("<I", off) + good[16 + field:], own="3")[0].split()[0], "1", (off, field))

    def test_k03_cards_that_are_not_there(self):
        mixed = pack(cards=([4010, 4011, 0x8003], [0x8007, 4100], [], []), odds=(0, 1, 0, 0), size=3)
        self.assertEqual(self.sold(mixed, own="3,7")[0], 1)
        self.assertEqual(self.sold(mixed)[0], 1)                       # three cards are left
        self.assertNotIn("4049", self.run_file(build([mixed]), "open", "50")[0])
        self.assertIn("4049", self.run_file(build([mixed]), "open", "50", own="3")[0])
        only = pack(name="Mine", cards=([0x8003], [], [], []), odds=(1, 0, 0, 0), size=1)
        n, err = self.sold(only, pack())
        self.assertEqual((n, err), (1, "packs: Mine (1): a rarity with odds and no card that is there, not in the shop\n"))
        self.assertEqual(self.run_file(build([only]), "again", "3")[0], "0 1 0\n")
        self.assertEqual(self.run_file(build([only]), "again", "3")[1].count("\n"), 1)       # said once
        self.assertEqual(self.sold(pack(cards=([4010, 4019], [], [], []), odds=(1, 0, 0, 0), size=2))[0], 0)       # 4019 is not on this disc

    def test_k04_every_rule_just_passes_and_just_fails(self):
        c = lambda n: list(range(5000, 5000 + 2 * n, 2))
        many = [i for i in range(5000, 6900) if i % 10 != 9]
        for name, good, bad in (
                ("name", {"name": "N" * 40}, {"name": "N" * 41}), ("no name", {"name": "N"}, {"name": ""}), ("message", {"message": "m" * 120}, {"message": "m" * 121}),
                ("size", {"size": 10}, {"size": 11}), ("size 0", {"size": 1}, {"size": 0}), ("look", {"look": 47}, {"look": 48}), ("picture", {}, {"picture": 12}),
                ("different cards", {"cards": (c(3), [], [], []), "odds": (1, 0, 0, 0), "size": 3}, {"cards": (c(2), [], [], []), "odds": (1, 0, 0, 0), "size": 3}),
                ("Common", {"cards": ([], c(3), [], []), "odds": (0, 1, 0, 0), "size": 1}, {"cards": ([], c(3), [], []), "odds": (0, 1, 0, 0), "size": 2}),
                ("odds without cards", {"cards": (COMMON, RARE, [], ULTRA), "odds": (0, 1, 0, 1)}, {"cards": (COMMON, RARE, [], ULTRA), "odds": (0, 1, 1, 1)}),
                ("no odds", {"odds": (0, 0, 0, 1)}, {"odds": (0, 0, 0, 0)}), ("twice", {"cards": (COMMON, [4010], SUPER, ULTRA)}, {"cards": ([*COMMON, 4010], RARE, SUPER, ULTRA)}),
                ("Token", {}, {"cards": (COMMON, [4500], SUPER, ULTRA)}), ("first number", {"cards": ([4007, *COMMON], RARE, SUPER, ULTRA)}, {"cards": ([4006, *COMMON], RARE, SUPER, ULTRA)}),
                ("last number", {"cards": ([6957, *COMMON], RARE, SUPER, ULTRA)}, {"cards": ([6958, *COMMON], RARE, SUPER, ULTRA)}),
                ("slot", {"cards": ([0x8000 + 1599, *COMMON], RARE, SUPER, ULTRA)}, {"cards": ([0x8000 + 1600, *COMMON], RARE, SUPER, ULTRA)}),
                ("list", {"cards": (many[:1000], [], [], []), "odds": (1, 0, 0, 0)}, {"cards": (many[:1001], [], [], []), "odds": (1, 0, 0, 0)})):
            self.assertEqual((self.sold(pack(**good)), self.sold(pack(**bad), pack())[0]), ((1, ""), 1), name)

    def test_k05_completion(self):
        for cards, percent in (([4011, 4013], 0), ([4010, 4012], 100), ([4010, 4011, 4013], 33)):
            line = self.run_file(build([pack(cards=(cards, [], [], []), odds=(1, 0, 0, 0), size=1)]))[0].splitlines()[1]
            self.assertEqual(line.split()[3:5], [str(percent), "0"])

    def test_k06_odds_and_no_card_twice(self):
        rows = [list(map(int, line.split())) for line in self.run_file(build([pack()]), "open", "100000")[0].splitlines()]
        self.assertEqual({len(set(r)) for r in rows}, {5})
        self.assertTrue(all(set(r[:4]) <= set(COMMON) for r in rows))
        last = collections.Counter(r[4] // 100 for r in rows)
        for hundred, share in ((41, 70), (42, 20), (43, 10)):
            self.assertAlmostEqual(last[hundred] / 1000, share, delta=1)
        first = collections.Counter(c for r in rows for c in r[:4])
        self.assertTrue(all(abs(first[c] / 4000 - 100 / 6) < 1 for c in COMMON), first)
        own = [list(map(int, line.split())) for line in self.run_file(build([pack(odds=(1, 1, 0, 0))]), "open", "2000")[0].splitlines()]
        self.assertTrue(all(len(set(r)) == 5 for r in own))            # also when the best one is Common

    def test_k08_the_rarities_after_ultra(self):
        cards = (COMMON, RARE, SUPER, ULTRA, [5100, 5101], [5200], [5300])
        rows = [list(map(int, line.split())) for line in self.run_file(build([pack(cards=cards, odds=(0, 0, 0, 1, 1, 2, 4))]), "open", "40000")[0].splitlines()]
        last = collections.Counter(r[4] // 100 for r in rows)
        for hundred, share in ((43, 12.5), (51, 12.5), (52, 25), (53, 50)):
            self.assertAlmostEqual(last[hundred] / 400, share, delta=1.2)
        self.assertTrue(all(len(set(r)) == 5 and set(r[:4]) <= set(COMMON) for r in rows))
        self.assertEqual(self.sold(pack(cards=cards, odds=(0, 0, 0, 0, 0, 0, 1))), (1, ""))
        self.assertEqual(self.sold(pack(cards=(*cards[:6], []), odds=(0, 0, 0, 0, 0, 0, 1)))[0], 0)

    def test_k09_a_card_in_several_rarities(self):
        cards = ([4010, 4011], [4010, 4100], [], [4010], [], [], [4010])
        lines = self.run_file(build([pack(cards=cards, odds=(0, 2, 0, 1, 0, 0, 1), size=3)]), "skins", "4000")[0].splitlines()
        self.assertEqual(lines[0], str(2 * 100 // 6))                  # the Common ones of six
        rows = [[tuple(map(int, c.split(":"))) for c in line.split()] for line in lines[1:]]
        for row in rows:
            self.assertEqual(len({c for c, _ in row}), 3)              # never the same card twice, not even in two rarities
            self.assertTrue(all(c in cards[k] for c, k in row), row)
        self.assertEqual({r[2] for r in rows}, {(4010, 1), (4100, 1), (4010, 3), (4010, 6)})
        self.assertTrue(any(k > 0 for r in rows for _, k in r[:2]))    # with one Common left a card of the others is taken
        self.assertEqual(self.sold(pack(cards=cards, odds=(0, 2, 0, 1, 0, 0, 1), size=5))[0], 0)       # six, but three different ones

    def test_k10_in_the_place_of_one_of_the_game(self):
        mine, rares = [pack(name=f"Mine {i}") for i in range(48)], pack(name="No commons", cards=([], RARE, SUPER, ULTRA), size=4, instead=48)
        out, err = self.run_file(build([pack(name="Old", instead=3), *mine, pack(name="New", instead=3), rares, pack(name="Nowhere", instead=49)]), "instead")
        self.assertEqual((out.splitlines(), "Nowhere" in err), (["48 Mine 0", "2 New", "47 No commons"], True), err)      # those of the player are all there, and the last change counts
        self.assertEqual(self.run_file(build([pack(name="No commons", cards=([], RARE, SUPER, ULTRA), size=4)]), "instead")[0].splitlines(), ["0 -"])

    def test_k07_the_smallest_packs_end(self):
        for p in (pack(cards=([4010], [], [], []), odds=(1, 0, 0, 0), size=1), pack(cards=([4010, 4011], [], [], []), odds=(1, 0, 0, 0), size=2),
                  pack(cards=([4010], RARE, SUPER, ULTRA), size=5), pack(cards=(COMMON, RARE, SUPER, ULTRA), size=10)):
            everything = {c for r in p["cards"] for c in r}
            for line in self.run_file(build([p]), "open", "300")[0].splitlines():
                got = list(map(int, line.split()))
                self.assertEqual((len(got), len(set(got))), (p["size"], p["size"]))
                if len(everything) == p["size"]:
                    self.assertEqual(set(got), everything)


if __name__ == "__main__":
    unittest.main()
