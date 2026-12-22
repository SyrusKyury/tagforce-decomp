import hashlib
import re
import shutil
import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

import art as a

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent / "content" / "scan"))
import scan  # noqa: E402

FIXTURE = HERE.parent.parent / "content" / "fixture-card" / "sky-dragon"


def chunk(kind, body):
    return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)


def png(w=2, h=3, extra=b""):
    raw = b"".join(b"\x00" + b"\x80\x40\xc0" * w for _ in range(h))
    return (a.PNG_SIGNATURE + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + extra +
            chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def jpeg():
    text = (HERE.parent.parent / "media" / "cues" / "test_vectors.inc").read_text(encoding="utf-8")
    m = re.search(r"JPEG_REAL\[\] = \{([0-9,]+)\}", text)
    return bytes(int(x) for x in m.group(1).split(","))


def make_card(folder, id_="original.4007"):
    folder.mkdir(parents=True)
    text = (FIXTURE / "card.toml").read_text(encoding="utf-8").replace("lab.sky-dragon", id_)
    (folder / "card.toml").write_text(text, encoding="utf-8")
    shutil.copy(FIXTURE / "effect-dragon-power.lua", folder / "effect-dragon-power.lua")


def snapshot(root):
    return {p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(root.rglob("*")) if p.is_file()}


class Crash(Exception):
    simulated_crash = True


class ArtTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.root = self.tmp / "cards"
        self.root.mkdir()
        self.card = self.root / "original-4007"
        make_card(self.card)
        make_card(self.root / "original-4008", "original.4008")

    def test_the_probe_reads_valid_images_and_their_dimensions(self):
        self.assertEqual(a.probe_image(png(2, 3)), ("png", 2, 3))
        fmt, w, h = a.probe_image(jpeg())
        self.assertEqual(fmt, "jpeg")
        self.assertGreaterEqual(w, 1)
        self.assertGreaterEqual(h, 1)

    def test_changing_the_art_keeps_the_logical_hash_and_the_neighbor_untouched(self):
        before = a.logical_hash(self.card)
        neighbor = snapshot(self.root / "original-4008")
        res = a.set_artwork(self.card, png())
        self.assertEqual(res, {"format": "png", "width": 2, "height": 3, "file": "artwork.png"})
        self.assertEqual(a.logical_hash(self.card), before)
        self.assertEqual(snapshot(self.root / "original-4008"), neighbor)
        self.assertEqual((self.card / "artwork.png").read_bytes(), png())
        a.set_artwork(self.card, jpeg())
        self.assertEqual(a.logical_hash(self.card), before)
        self.assertEqual([p.name for p in a.artwork_files(self.card)], ["artwork.jpg"])
        self.assertEqual([p.name for p in self.root.iterdir() if p.name.startswith(".")], [])

    def test_the_logical_hash_changes_with_rules_and_scripts_but_not_with_clips(self):
        before = a.logical_hash(self.card)
        (self.card / "summon.png").write_bytes(png())
        self.assertEqual(a.logical_hash(self.card), before)
        toml = self.card / "card.toml"
        toml.write_text(toml.read_text(encoding="utf-8").replace("atk = 1800", "atk = 1900"), encoding="utf-8")
        changed_rules = a.logical_hash(self.card)
        self.assertNotEqual(changed_rules, before)
        script = self.card / "effect-dragon-power.lua"
        script.write_bytes(script.read_bytes() + b"\n-- edited\n")
        self.assertNotEqual(a.logical_hash(self.card), changed_rules)

    def test_the_content_scan_still_finds_the_card_with_its_new_art(self):
        a.set_artwork(self.card, png())
        res = scan.discover(self.root)
        self.assertEqual([c["entry"]["id"] for c in res["cards"]], ["original.4007", "original.4008"])
        self.assertEqual(res["rejected"], [])

    def test_a_refused_image_changes_nothing(self):
        a.set_artwork(self.card, png(1, 1))
        before = snapshot(self.root)
        good = png()
        bad_crc = bytearray(good)
        bad_crc[-10] ^= 1
        animated = png(extra=chunk(b"acTL", struct.pack(">II", 1, 0)))
        cases = {
            "truncated": good[:-5],
            "bad crc": bytes(bad_crc),
            "empty": b"",
            "text": b"not an image at all",
            "gif": b"GIF89a" + b"\0" * 20,
            "webp": b"RIFF\x04\0\0\0WEBP",
            "animated png": animated,
            "after iend": good + b"x",
            "huge dimensions": png(9000, 1),
            "jpeg without scan": b"\xff\xd8\xff\xd9",
            "jpeg cut": jpeg()[:40],
            "too large": b"\xff\xd8" + b"\0" * (a.MAX_ART_BYTES + 1),
        }
        for name, data in cases.items():
            with self.subTest(name):
                with self.assertRaises(a.ArtError):
                    a.set_artwork(self.card, data)
                self.assertEqual(snapshot(self.root), before)
        with self.assertRaises(a.ArtError):
            a.set_artwork(self.card, "text")

    def test_a_non_card_folder_is_refused(self):
        empty = self.root / "empty"
        empty.mkdir()
        with self.assertRaises(a.ArtError):
            a.set_artwork(empty, png())
        self.assertEqual(list(empty.iterdir()), [])

    def test_a_crash_between_removing_the_old_art_and_placing_the_new_leaves_no_art_and_a_valid_card(self):
        a.set_artwork(self.card, png(1, 1))
        before = a.logical_hash(self.card)

        def crash(stage):
            if stage == "removed":
                raise Crash()
        with self.assertRaises(Crash):
            a.set_artwork(self.card, jpeg(), fault=crash)
        self.assertEqual(a.artwork_files(self.card), [])
        res = scan.discover(self.root)
        self.assertEqual([c["entry"]["id"] for c in res["cards"]], ["original.4007", "original.4008"])
        self.assertEqual(a.logical_hash(self.card), before)
        a.set_artwork(self.card, jpeg())                      # retrying finishes the change
        self.assertEqual([p.name for p in a.artwork_files(self.card)], ["artwork.jpg"])

    def test_two_artwork_files_reject_the_whole_card_in_the_scan_which_is_why_this_module_never_leaves_two(self):
        a.set_artwork(self.card, png(1, 1))
        (self.card / "artwork.jpg").write_bytes(jpeg())          # made by hand, not by set_artwork
        res = scan.discover(self.root)
        self.assertEqual([c["entry"]["id"] for c in res["cards"]], ["original.4008"])
        self.assertIn("more than one artwork", res["rejected"][0][1][0]["observed"])

    def test_a_crash_while_writing_leaves_the_old_art_and_a_temporary_file_outside_the_card(self):
        a.set_artwork(self.card, png(1, 1))
        old = (self.card / "artwork.png").read_bytes()

        def crash(stage):
            if stage == "written":
                raise Crash()
        with self.assertRaises(Crash):
            a.set_artwork(self.card, jpeg(), fault=crash)
        self.assertEqual((self.card / "artwork.png").read_bytes(), old)
        self.assertEqual([p.name for p in a.artwork_files(self.card)], ["artwork.png"])

    def test_an_ordinary_failure_cleans_its_temporary_file(self):
        def fail(stage):
            raise OSError("disk full")
        with self.assertRaises(OSError):
            a.set_artwork(self.card, png(), fault=fail)
        self.assertEqual([p.name for p in self.root.iterdir() if p.name.startswith(".")], [])
        self.assertEqual(a.artwork_files(self.card), [])

    def test_removing_the_art_leaves_the_card_and_its_hash(self):
        before = a.logical_hash(self.card)
        a.set_artwork(self.card, png())
        self.assertEqual(a.remove_artwork(self.card), ["artwork.png"])
        self.assertEqual(a.remove_artwork(self.card), [])
        self.assertEqual(a.logical_hash(self.card), before)
        self.assertEqual(scan.discover(self.root)["rejected"], [])


if __name__ == "__main__":
    unittest.main()
