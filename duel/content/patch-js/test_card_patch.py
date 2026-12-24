import io
import json
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zipfile
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
DUEL = HERE.parents[1]
FIXTURES = DUEL / "catalog" / "fixtures" / "cards"
sys.path.insert(0, str(DUEL / "content" / "compile"))
sys.path.insert(0, str(DUEL / "import" / "art"))
import art  # noqa: E402
import compile_catalog  # noqa: E402

NODE = shutil.which("node")


def chunk(kind, body):
    return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))


def png(width=3, height=2, extra=b""):
    rows = b"".join(b"\0" + b"\x20\x60\xa0" * width for _ in range(height))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + extra
            + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def jpeg(width=5, height=4):
    frame = b"\xff\xc0" + struct.pack(">HBHHB", 11, 8, height, width, 1) + b"\x01\x11\x00"
    return b"\xff\xd8" + frame + b"\xff\xda" + struct.pack(">HB", 8, 1) + b"\x01\x00\x00\x3f\x00" + b"\x12\xff\x00\x34" + b"\xff\xd9"


def toml(card_id, atk=1000, archetypes=()):
    return (f'id = "{card_id}"\nname = "Card {card_id}"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\n'
            f'atk = {atk}\ndef = 1000\narchetypes = [{", ".join(chr(34) + a + chr(34) for a in archetypes)}]\n').encode()


def pack(entries, method=zipfile.ZIP_DEFLATED):
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", method) as z:
        for name, data in entries.items():
            z.writestr(name, data)
    return out.getvalue()


@unittest.skipIf(NODE is None, "node is not installed")
class CardPatchTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.tmp = Path(tmp.name)
        self.n = 0

    def file(self, data, suffix=".zip"):
        self.n += 1
        p = self.tmp / f"p{self.n}{suffix}"
        p.write_bytes(data)
        return p

    def run_js(self, *sources):
        out = self.tmp / "out.tfcards"
        out.unlink(missing_ok=True)
        r = subprocess.run([NODE, str(HERE / "cli.js"), str(out), *map(str, sources)], capture_output=True, text=True, encoding="utf-8")
        self.assertIn(r.returncode, (0, 1), r.stderr)
        self.assertEqual(r.stderr, "")
        return json.loads(r.stdout), out.read_bytes() if out.exists() else None

    def error(self, *sources):
        result, data = self.run_js(*sources)
        self.assertIsNone(data)
        return result["error"]

    def test_a_folder_a_zip_and_a_compiled_file_give_the_bytes_of_the_python_compiler(self):
        want, count, _ = compile_catalog.compile_folder(FIXTURES)
        entries = {f"my cards/{p.relative_to(FIXTURES).as_posix()}": p.read_bytes() for p in FIXTURES.rglob("*") if p.is_file()}
        for source in (FIXTURES, self.file(pack(entries)), self.file(pack(entries, zipfile.ZIP_STORED)), self.file(want, ".tfcards")):
            result, data = self.run_js(source)
            self.assertEqual((result["count"], result["refused"], data), (count, [[]], want))

    def test_a_later_patch_replaces_the_card_with_the_same_id_and_adds_the_others(self):
        one = self.file(pack({"a/card.toml": toml("me.a", 1000, ["sky"]), "b/card.toml": toml("me.b", 1100, ["zoo", "abc"])}))
        two = self.file(pack({"x/card.toml": toml("me.b", 2200, ["new"]), "c/card.toml": toml("me.c")}))
        result, data = self.run_js(one, two)
        self.assertEqual((result["count"], result["replaced"]), (3, ["me.b"]))
        both = self.tmp / "both"
        for name, body in {"a": toml("me.a", 1000, ["sky"]), "b": toml("me.b", 2200, ["new"]), "c": toml("me.c")}.items():
            (both / name).mkdir(parents=True)
            (both / name / "card.toml").write_bytes(body)
        self.assertEqual(data, compile_catalog.compile_folder(both)[0])      # archetype bits are renumbered as if written together
        self.assertNotEqual(self.run_js(two, one)[1], data)

    def test_too_many_archetypes_together_are_refused_with_the_number(self):
        halves = [self.file(pack({f"{i}/card.toml": toml(f"me.{side}{i}", 1000, [f"{side}{i}-{k}" for k in range(10)]) for i in range(2)}))
                  for side in "ab"]
        self.run_js(halves[0])
        self.assertIn("40 archetypes", self.error(*halves))

    def test_the_picture_travels_with_its_card(self):
        entries = {"a/card.toml": toml("me.a"), "a/artwork.png": png(3, 2), "b/card.toml": toml("me.b"), "b/artwork.jpg": jpeg(5, 4)}
        result, _ = self.run_js(self.file(pack(entries)))
        self.assertEqual(result["art"], [{"me.a": ["image/png", 3, 2, len(png(3, 2))], "me.b": ["image/jpeg", 5, 4, len(jpeg())]}])
        alone, _ = self.run_js(self.file(pack({"card.toml": toml("me.a"), "artwork.png": png()})))      # the card folder itself
        self.assertEqual((alone["count"], list(alone["art"][0])), (1, ["me.a"]))

    def test_original_effect_names_the_game_card_whose_effect_a_card_uses(self):
        ok, _ = self.run_js(self.file(pack({"a/card.toml": toml("me.a"), "a/original-effect.txt": b" 4078\n", "b/card.toml": toml("me.b")})))
        self.assertEqual((ok["count"], ok["like"], ok["refused"]), (2, [{"me.a": 4078}], [[]]))
        for word in (b"3999", b"6957", b"12", b"abcd", b"", b"4078 4079", b"40780"):
            bad, _ = self.run_js(self.file(pack({"a/card.toml": toml("me.a"), "a/original-effect.txt": word})))
            self.assertEqual((bad["count"], bad["like"]), (1, [{}]), word)
            self.assertEqual([r[1] for r in bad["refused"][0]], ["original-effect.txt must hold one card number from 4000 to 6956"], word)
        alone, _ = self.run_js(self.file(pack({"card.toml": toml("me.a"), "original-effect.txt": b"6956"})))   # the card folder itself
        self.assertEqual(alone["like"], [{"me.a": 6956}])
        lost, _ = self.run_js(self.file(pack({"a/card.toml": toml("me.a"), "z/original-effect.txt": b"4078"})))  # belongs to no card
        self.assertEqual(lost["like"], [{}])

    def test_a_wrong_picture_is_reported_and_the_card_stays(self):
        for name, data, word in (("artwork.png", png()[:-3], "too early"), ("artwork.gif", b"GIF89a", "GIF"), ("photo.png", png(), "artwork.png"),
                                 ("artwork.PNG", png(), "lower case")):
            result, _ = self.run_js(self.file(pack({"a/card.toml": toml("me.a"), "a/" + name: data})))
            self.assertEqual((result["count"], result["art"]), (1, [{}]), name)
            self.assertEqual(len(result["refused"][0]), 1, name)
            self.assertIn(word, result["refused"][0][0][1])
        entries = {"a/card.toml": toml("me.a"), "a/artwork.png": png(), "a/artwork.jpg": jpeg(), "b/card.toml": toml("me.b")}
        result, _ = self.run_js(self.file(pack(entries)))
        self.assertEqual((result["count"], result["refused"]), (2, [[]]))   # C04: two artworks drop the art, both cards stay

    def test_a_packed_folder_is_a_normal_zip_and_reads_back(self):
        folder = self.tmp / "carte"
        (folder / "città").mkdir(parents=True)
        (folder / "città" / "card.toml").write_bytes(toml("me.a"))
        (folder / "città" / "artwork.png").write_bytes(png())
        out = self.tmp / "packed.zip"
        subprocess.run([NODE, str(HERE / "cli.js"), "--zip", str(out), str(folder)], check=True)
        with zipfile.ZipFile(out) as z:
            self.assertIsNone(z.testzip())
            self.assertEqual({n: z.read(n) for n in z.namelist()}, {"città/card.toml": toml("me.a"), "città/artwork.png": png()})
        self.assertEqual(self.run_js(out)[1], self.run_js(folder)[1])

    def test_a_script_with_a_name_the_engine_ignores_is_reported(self):
        for name in ("effect-1.lua", "Effect-a.lua", "script.lua"):
            result, _ = self.run_js(self.file(pack({"a/card.toml": toml("me.a"), "a/" + name: b"return 1"})))
            self.assertIn(name + " is not used", result["refused"][0][0][1])
        result, _ = self.run_js(self.file(pack({"a/card.toml": toml("me.a"), "a/ai.lua": b"return 1", "a/effect-a.lua": b"return 1"})))
        self.assertEqual(result["refused"], [[]])

    def test_the_picture_rules_are_the_ones_of_the_python_tool(self):
        flipped = bytearray(png())
        flipped[45] ^= 1
        samples = [png(), png(8192, 1), png(8193, 1), png(1, 8193), bytes(flipped), png()[:-1], png() + b"x", png(extra=chunk(b"acTL", b"\0" * 8)),
                   png(extra=chunk(b"IHDR", b"\0" * 13)), png()[:8], b"\x89PNG", b"RIFF0000WEBP", b"text", jpeg(), jpeg()[:-2], jpeg(0, 4), jpeg(8193, 4),
                   jpeg().replace(b"\xff\xc0", b"\xff\xc3"), jpeg().replace(b"\xff\xc0", b"\xff\xcc"), jpeg()[:9],
                   jpeg().replace(b"\xff\xda", b"\xff\xfe"), b"\xff\xd8\xff\xd9"]
        for data in samples:
            try:
                fmt, width, height = art.probe_image(data)
                want = {"me.a": ["image/" + fmt, width, height, len(data)]}
            except art.ArtError:
                want = {}
            result, _ = self.run_js(self.file(pack({"a/card.toml": toml("me.a"), "a/artwork.png": data})))
            self.assertEqual(result["art"], [want], data[:60])

    def test_a_broken_card_does_not_stop_the_others(self):
        result, _ = self.run_js(self.file(pack({"a/card.toml": toml("me.a"), "b/card.toml": b"id = [", "b/artwork.png": png()})))
        self.assertEqual((result["count"], [r[0] for r in result["refused"][0]], result["art"]), (1, ["b"], [{}]))

    def test_only_the_files_of_a_card_are_kept(self):
        entries = {"a/card.toml": toml("me.a"), "a/notes.txt": b"x", "a/summon.mp4": b"x", "a/artwork.png": png(), "README.md": b"x",
                   "__MACOSX/a/._card.toml": b"x", "a/.DS_Store": b"x"}
        result, _ = self.run_js(self.file(pack(entries)))
        self.assertEqual((result["files"], result["refused"]), ([["a/artwork.png", "a/card.toml"]], [[["a", "the card works, summon.mp4 is not used: choose the video in the card editor, which converts it"]]]))

    def test_damaged_and_unsafe_archives_are_refused(self):
        good = pack({"a/card.toml": toml("me.a")})
        self.assertIn("not a zip", self.error(self.file(b"PK nonsense")))
        self.assertIn("not a zip", self.error(self.file(b"")))
        self.assertIn("unsafe path", self.error(self.file(pack({"../card.toml": toml("me.a")}))))
        self.assertIn("unsafe path", self.error(self.file(pack({"/a/card.toml": toml("me.a")}))))
        self.assertIn("no card.toml", self.error(self.file(pack({"readme.txt": b"x"}))))
        self.assertIn("no card to play", self.error(self.file(pack({"a/card.toml": b"id = ["}))))
        for i in range(len(good)):                                    # one changed byte: an error in words, or a card that still reads
            data = bytearray(good)
            data[i] ^= 0xFF
            result, _ = self.run_js(self.file(bytes(data))) if i % 7 == 0 else ({}, None)
            self.assertTrue(i % 7 or "error" in result or result["count"] == 1, i)
        for cut in range(0, len(good), 23):
            self.error(self.file(good[:cut]))

    def test_an_entry_that_unpacks_to_more_than_it_says_is_stopped(self):
        data = bytearray(pack({"a/card.toml": toml("me.a"), "a/effect-x.lua": b" " * 400000}))
        at = data.rindex(b"PK\x01\x02")
        data[at + 24:at + 28] = struct.pack("<I", 100)
        self.assertIn("larger than the archive says", self.error(self.file(bytes(data))))
        data[at + 24:at + 28] = struct.pack("<I", 9 * 1024 * 1024)
        self.assertIn("larger than", self.error(self.file(bytes(data))))

    def test_a_damaged_compiled_file_is_refused(self):
        good, _, _ = compile_catalog.compile_folder(FIXTURES)
        for data in (good[:-1], good[:40], b"TFCC", good[:100] + b"\x55" + good[101:], b"XXXX" + good[4:], good[:4] + b"\x02" + good[5:]):
            self.error(self.file(data, ".tfcards"))
        self.assertIn("alone", self.error(self.file(pack({"x.tfcards": good, "a/card.toml": toml("me.a")}))))


if __name__ == "__main__":
    unittest.main()
