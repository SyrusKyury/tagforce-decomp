import hashlib
import shutil
import struct
import tempfile
import unittest
from pathlib import Path

import compile_catalog as cc

SKY = Path(__file__).resolve().parent.parent / "fixture-card" / "sky-dragon"
SPELL = 'id = "lab.%s"\nname = "Demo"\ntype = "spell"\n'


class CompileTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.addCleanup(self.tmp.cleanup)

    def add(self, folder, toml, **files):
        d = self.root / folder
        d.mkdir(parents=True)
        (d / "card.toml").write_text(toml, encoding="utf-8")
        for name, data in files.items():
            (d / (name.replace("_", "-") + ".lua")).write_bytes(data.encode())
        return d

    def test_layout_does_not_change_the_bytes(self):
        shutil.copytree(SKY, self.root / "b" / "any name")
        self.add("a", SPELL % "one", effect_x="return 1")
        first, n, refused = cc.compile_folder(self.root)
        self.assertEqual((n, refused), (2, []))
        (self.root / "a").rename(self.root / "zzz")
        self.assertEqual(cc.compile_folder(self.root)[0], first)
        self.assertEqual(hashlib.sha256(first[:-32]).digest(), first[-32:])
        magic, version, cards, archetypes, body = struct.unpack_from("<4sIIII", first)
        self.assertEqual((magic, version, cards, archetypes, body), (b"TFCC", 1, 2, 1, len(first) - 52))
        self.assertLess(first.index(b"lab.one"), first.index(b"lab.sky-dragon"))

    def test_a_bad_card_does_not_stop_the_others(self):
        self.add("good", SPELL % "good", effect_x="return 1")
        self.add("broken", "id = ")
        self.add("twin-1", SPELL % "twin")
        self.add("twin-2", SPELL % "twin")
        toon = (SKY / "card.toml").read_text().replace('["effect"]', '["effect", "gemini"]')
        self.add("gemini", toon)
        self.add("bytes", SPELL % "bytes").joinpath("effect-x.lua").write_bytes(b"\xff\xfe")
        data, n, refused = cc.compile_folder(self.root)
        self.assertEqual(n, 2)                 # a Gemini is a card like others here
        self.assertEqual({f for f, _ in refused}, {"broken", "twin-1", "twin-2", "bytes"})
        self.assertIn(b"lab.good", data)

    def test_only_rule_scripts_are_copied_with_unix_lines(self):
        d = self.add("a", SPELL % "one", effect_x="return\r\n1", ai="return AI {}")
        (d / "notes.txt").write_text("x")
        data = cc.compile_folder(self.root)[0]
        self.assertIn(b"effect-x.lua" + struct.pack("<I", 8) + b"return\n1", data)
        self.assertNotIn(b"AI {}", data)

    def test_limits(self):
        cards = [({"id": f"lab.c{i}", "name": "x", "type": "spell", "archetypes": [f"a{i}"]}, []) for i in range(33)]
        self.assertTrue(cc.encode(cards[:32]))
        with self.assertRaises(ValueError):
            cc.encode(cards)
        self.assertEqual(cc.compile_folder(self.root)[:2], (None, 0))

    def test_unknown_stat_and_summon_flags(self):
        card = {"id": "lab.x", "name": "x", "type": "monster", "race": "dragon", "attribute": "dark", "level": 8, "atk": "?",
                "def": 0, "abilities": ["effect"], "summon": {"normal": False, "special": "restricted"}}
        data = cc.encode_card(card, [], [])
        at = 4 + 5 + 4 + 1 + 4
        self.assertEqual(struct.unpack_from("<8Bii", data, at), (1, 0, 1, 2, 8, 1, 3, 0, -1, 0))
        card.update(abilities=["fusion"], summon={"special": "exclusive"})
        self.assertEqual(struct.unpack_from("<8Bii", cc.encode_card(card, [], []), at), (1, 0, 1, 2, 8, 2, 4, 0, -1, 0))


if __name__ == "__main__":
    unittest.main()
