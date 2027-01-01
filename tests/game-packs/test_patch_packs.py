"""From the .zip of the card editor to the shop of the game: card_patch.js, game_cards.js and platform/pc/packs.c one after the other. (E01 of F434)"""
import base64
import importlib.util
import json
import shutil
import struct
import subprocess
import sys
import unittest
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(ROOT / "duel/content/pack"))
import pack_schema  # noqa: E402

spec = importlib.util.spec_from_file_location("game_packs", HERE / "test_game_packs.py")
game = importlib.util.module_from_spec(spec)
spec.loader.exec_module(game)
NODE = shutil.which("node")
del spec

RARITY = '[[rarity]]\nname = "rare"\nweight = 14\n[[rarity]]\nname = "super-rare"\nweight = 4\n[[rarity]]\nname = "ultra-rare"\nweight = 2\n'
SKY = 'id = "me.sky"\nname = "Cielo ☆"\nprice = 150\nslots = 3\nmessage = "Fresche!"\nlook = 5\n' + RARITY + \
    "".join(f'[[game_card]]\nnumber = {n}\nrarity = "{r}"\n' for n, r in ((4010, "common"), (4012, "common"), (4100, "super-rare"), (4200, "ultra-rare")))

PLAIN = 'id = "me.sky"\nname = "Sky"\nprice = 150\nslots = 1\n[[rarity]]\nname = "common"\nweight = 1\n[[game_card]]\nnumber = 4010\nrarity = "common"\n'


def card(name, *packs, more=""):
    return f'id = "me.{name}"\nname = "{name.title()}"\ntype = "spell"\n{more}' + "".join(f'[[distribution]]\npack = "{p}"\nrarity = "{r}"\n' for p, r in packs)


def table(**kw):
    out = {"id": "me.x", "name": "X", "price": 100, "slots": 1, "rarity": [{"name": "common", "weight": 1}], "game_card": [{"number": 4010, "rarity": "common"}], **kw}
    return {k: v for k, v in out.items() if v is not None}


class PatchPackTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not NODE:
            if game.NEEDED:
                raise AssertionError("node is missing")
            raise unittest.SkipTest("NOT RUN: node is missing")
        game.GamePackTests.setUpClass.__func__(cls)            # builds the C program, or skips

    run_file = game.GamePackTests.run_file

    def patch(self, files, slots=None, more=()):
        out = Path(self.folder.name) / "made.bin"
        done = subprocess.run([NODE, str(HERE / "packs.js"), str(out)], input=json.dumps({"files": files, "slots": slots or {}, "more": more}), capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)
        return json.loads(done.stdout), out.read_bytes()

    def test_a_picture_of_its_own(self):
        def chunk(kind, data):
            return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
        png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 2, 4, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(bytes(7 * 4))) + chunk(b"IEND", b"")
        image = "base64:" + base64.b64encode(png).decode()
        files = {"packs/sky/pack.toml": PLAIN, "packs/sky/picture.png": image, "packs/other/pack.toml": PLAIN.replace("me.sky", "me.other")}
        said, data = self.patch(files)
        self.assertEqual((len(said["in"]), said["refused"]), (2, []))
        four = "- 128x64:0001:ffff 32x64:0002:ffff 128x256:0003:ffff 32x64:0004:ffff - "
        self.assertEqual(sorted(self.run_file(data, "pictures")[0].splitlines()), sorted([four, "- " * 6]))
        said, data = self.patch({"packs/sky/pack.toml": PLAIN, "packs/sky/picture.png": "no picture"})
        self.assertEqual(len(said["in"]), 1)
        self.assertIn("the pack works, its picture does not", said["refused"][0][1])
        self.assertEqual(self.run_file(data, "pictures")[0], "- " * 6 + "\n")

    def test_damaged_pictures(self):
        _, data = self.patch({"packs/sky/pack.toml": PLAIN, "packs/sky/picture.png": "x"}, more=())
        done = subprocess.run([NODE, str(HERE / "packs.js"), str(Path(self.folder.name) / "made.bin")], input=json.dumps({"files": {"packs/sky/pack.toml": PLAIN}, "slots": {}, "pictures": True}), capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)
        good = (Path(self.folder.name) / "made.bin").read_bytes()
        at = struct.unpack_from("<I", good, 12 + 12)[0]
        self.assertEqual((at % 16, len(good) - at), (0, 4 * 0x80 + 2 * (128 * 64 + 32 * 64 + 128 * 256 + 32 * 64)))
        self.assertEqual(self.run_file(good)[0].splitlines()[0], "1")
        wrong = [good[:-1], good[:at + 0x90]]
        for place in (0, 0x10, 0x14, 0x18, 0x20, 0x24, 0x28, 0x30, 0x34, 0x40, 0x44, 0x48, 0x4A, 0x4C, 0x58, 0x5C, 0x60, 0x70):
            for picture in (0, 0x80 + 128 * 64 * 2):
                bad = bytearray(good)
                bad[at + picture + place] ^= 0x11
                wrong.append(bytes(bad))
        for new in (at + 8, 0xFFFFFFF0, len(good) & ~15, 16):
            bad = bytearray(good)
            struct.pack_into("<I", bad, 12 + 12, new)
            wrong.append(bytes(bad))
        for n, bad in enumerate(wrong):
            out, err = self.run_file(bad)
            self.assertEqual((n, out.splitlines()[0]), (n, "0"))
            self.assertIn("wrong pictures", err)

    def test_a_pack_of_the_editor_is_sold_in_the_game(self):
        said, data = self.patch({"packs/sky/pack.toml": SKY, "volpe/card.toml": card("volpe", ("me.sky", "rare")), "drago/card.toml": card("drago", ("me.sky", "common"))},
                                {"me.volpe": 3, "me.drago": 7})
        self.assertEqual((said["in"], said["out"], said["notes"], said["refused"], said["odds"]), (["Cielo ☆"], [], [], [], [[0, 14, 4, 2, 0, 0, 0]]))
        out, err = self.run_file(data, own="3,7")
        text = "".join(f"{ord(c):04x}" for c in "Cielo ☆")
        self.assertEqual((out.splitlines()[0], err), ("1", ""))
        self.assertEqual(out.splitlines()[1].split()[:3] + out.splitlines()[1].split()[5:], ["150", "3", "4", text, "".join(f"{ord(c):04x}" for c in "Fresche!")])
        rows = [list(map(int, r.split())) for r in self.run_file(data, "open", "3000", own="3,7")[0].splitlines()]
        self.assertEqual({c for r in rows for c in r[:2]}, {4010, 4012, 4089})       # slot 7 is the card 4089 of the test program
        self.assertEqual({r[2] for r in rows}, {4049, 4100, 4200})
        self.assertAlmostEqual(sum(r[2] == 4049 for r in rows) / 30, 70, delta=4)

    def test_a_patch_can_have_only_packs(self):
        said, data = self.patch({"sky/pack.toml": SKY.replace("weight = 14", "weight = 14")}, {})
        self.assertEqual(said["out"], [["Cielo ☆", "it has odds for rare cards, but no such card"]])
        self.assertEqual(data, b"")
        self.assertEqual(self.patch({"pack.toml": 'id = "me.one"\nname = "One"\nprice = 0\nslots = 1\n[[rarity]]\nname = "common"\nweight = 1\n[[game_card]]\nnumber = 4010\nrarity = "common"\n'})[0]["in"], ["One"])

    def test_every_reason(self):
        many = [{"number": n, "rarity": "common"} for n in range(5000, 6900) if n % 10 != 9][:1000]            # those of the test program
        cases = ((table(price=65536), "65535"), (table(slots=11, game_card=many[:11]), "at most 10 cards"), (table(slots=2), "2 different cards and has 1"),
                 (table(rarity=[{"name": "rare", "weight": 1}]), "odds for rare"), (table(rarity=[{"name": "secret-rare", "weight": 1}]), "odds for secret-rare"),
                 (table(slots=2, rarity=[{"name": "rare", "weight": 1}], game_card=[{"number": 4010, "rarity": "rare"}, {"number": 4011, "rarity": "rare"}]), "a common card"),
                 (table(rarity=[{"name": "ghost-rare", "weight": 1}]), "odds for ghost-rare"))
        for pack, why in cases:
            self.assertEqual(pack_schema.validate_pack(pack), [], why)                   # a good pack.toml that this game cannot sell
            said, data = self.patch({"a/card.toml": card("a")}, {}, [pack])
            self.assertTrue(len(said["out"]) == 1 and why in said["out"][0][1] and data == b"", (why, said))
        for good in (table(price=65535), table(slots=10, game_card=many[:10]), table(game_card=many), table(name="N" * 64, message="è" * 120)):
            said, data = self.patch({"a/card.toml": card("a")}, {}, [good])
            self.assertEqual((said["out"], self.run_file(data)[0].split()[0]), ([], "1"))
        said, data = self.patch({"a/card.toml": card("a", ("me.x", "common"))}, {"me.a": 0}, [table(game_card=many)])
        self.assertIn("more than 1000", said["out"][0][1])
        said, data = self.patch({"a/card.toml": card("a")}, {}, [table(id=f"me.p{i}", name=f"P{i}") for i in range(49)])
        self.assertEqual((len(said["in"]), said["out"], self.run_file(data)[0].split()[0]), (48, [["P48", "the shop has room for 48"]], "48"))

    def test_cards_that_do_not_get_into_a_pack_are_named(self):
        files = {"p/pack.toml": SKY, "a/card.toml": card("a", ("me.sky", "secret-rare"), ("me.gone", "rare")), "b/card.toml": card("b", ("me.sky", "rare")),
                 "t/card.toml": card("t", ("me.sky", "common")).replace('type = "spell"\n', 'type = "monster"\nrace = "fiend"\nattribute = "dark"\nlevel = 1\natk = 0\ndef = 0\ntoken = true\n')}
        said, _ = self.patch(files, {"me.a": 0, "me.b": 1, "me.t": 2})
        self.assertEqual(said["in"], ["Cielo ☆"])
        self.assertEqual([n for n, _ in said["notes"]], ["A", "A", "T"])
        self.assertTrue("no odds for secret-rare" in said["notes"][0][1] and "me.gone" in said["notes"][1][1] and "Token" in said["notes"][2][1], said)
        said, _ = self.patch(files, {"me.a": 0})                                         # b does not enter the game: nothing rare is left
        self.assertEqual(said["out"], [["Cielo ☆", "it has odds for rare cards, but no such card"]])

    def test_wrong_pack_files_do_not_stop_the_others(self):
        said, data = self.patch({"a/pack.toml": "id = ", "b/pack.toml": SKY.replace("slots = 3", "slots = 0"), "c/pack.toml": SKY, "d/pack.toml": SKY, "v/card.toml": card("v", ("me.sky", "rare"))}, {"me.v": 5})
        self.assertEqual([r[0] for r in said["refused"]], ["a", "b", "d"])
        self.assertTrue("slots" in said["refused"][1][1] and "claimed by another pack" in said["refused"][2][1], said)
        self.assertEqual(self.run_file(data, own="5")[0].split()[0], "1")

    def test_large_odds_fit_into_the_file(self):
        rows = [{"name": "common", "weight": 10000}, {"name": "rare", "weight": 5000}, {"name": "ultra-rare", "weight": 1}]
        cards = [{"number": 4010, "rarity": "common"}, {"number": 4100, "rarity": "rare"}, {"number": 4200, "rarity": "ultra-rare"}]
        self.assertEqual(self.patch({"a/card.toml": card("a")}, {}, [table(rarity=rows, game_card=cards)])[0]["odds"], [[255, 128, 0, 1, 0, 0, 0]])

    def test_the_page_and_python_agree(self):
        base = table(message="m", look=3)
        packs = [base]
        for key, values in {"id": ("Sky", "me", 1, None, "a.b"), "name": ("", "N" * 64, "N" * 65, "🐉" * 64, None), "price": (-1, 0, 1000000, 1000001, 1.5, True, None), "slots": (0, 1, 20, 21, "5", None),
                            "message": ("m" * 120, "m" * 121, 1), "look": (0, 1, 48, 49, True), "schema": (1, 2), "color": (1,),
                            "rarity": ([], None, [{"name": "mythic", "weight": 1}], [{"name": "rare", "weight": 0}], [{"name": "rare", "weight": 10000}], [{"name": "rare", "weight": 10001}], ["rare"],
                                       [{"name": "rare", "weight": 1}, {"name": "rare", "weight": 1}], [{"name": "rare", "weight": 1, "x": 1}]),
                            "game_card": ([], 1, [1], [{"number": 4006, "rarity": "rare"}], [{"number": 4007, "rarity": "rare"}], [{"number": 6957, "rarity": "rare"}], [{"number": 6958, "rarity": "rare"}],
                                          [{"number": 4010}], [{"number": 4010, "rarity": "super"}], [{"number": 4010, "rarity": "rare"}] * 2)}.items():
            packs += [{k: v for k, v in {**base, key: value}.items() if v is not None} for value in values]
        done = subprocess.run([NODE, str(HERE / "packs.js"), "problems"], input=json.dumps(packs), capture_output=True, text=True, check=True)
        for pack, problems in zip(packs, json.loads(done.stdout)):
            self.assertEqual(len(problems), len(pack_schema.validate_pack(pack)), (pack, problems, pack_schema.validate_pack(pack)))


if __name__ == "__main__":
    unittest.main()
