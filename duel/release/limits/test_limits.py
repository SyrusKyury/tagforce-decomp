import re
import struct
import sys
import unittest
import zlib
from pathlib import Path

import limits

R = limits.REPO / "duel"
for sub in ("content/parse", "content/paths", "content/schema", "content/errors", "import/art"):
    sys.path.insert(0, str(R / sub))
import parse_card  # noqa: E402
import card_paths  # noqa: E402
import art  # noqa: E402


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def png(w, h):
    raw = b"\x00" + b"\x80\x40\xc0" * w
    return (art.PNG_SIGNATURE + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(b"".join(raw for _ in range(h)))) + chunk(b"IEND", b""))


class LimitsTests(unittest.TestCase):
    def test_the_committed_page_equals_the_generated_one(self):
        self.assertEqual((Path(limits.HERE) / "LIMITS.md").read_text(encoding="utf-8"), limits.render())

    def test_every_listed_constant_exists_with_a_number(self):
        for _area, file, name, _m in limits.LIMITS:
            self.assertRegex(limits.value_of(file, name), r"^-?\d+$", name)

    def test_a_missing_constant_is_an_error(self):
        with self.assertRaises(KeyError):
            limits.value_of("duel/content/scan/scan.py", "NO_SUCH_LIMIT")

    def test_every_gap_names_an_unknown_that_a_handoff_records(self):
        text = "\n".join(p.read_text(encoding="utf-8") for p in (limits.REPO / "docs" / "duel-engine" / "reports").glob("*/HANDOFF.md"))
        for uid, _t in limits.GAPS:
            self.assertIn(uid, text, uid)

    def test_a_card_file_at_the_limit_is_read_and_one_byte_more_is_refused(self):
        limit = int(limits.value_of("duel/content/parse/parse_card.py", "MAX_CARD_FILE_BYTES"))
        at = "# " + "x" * (limit - 3) + "\n"
        self.assertEqual(len(at.encode()), limit)
        _card, diags = parse_card.parse_card_text(at)
        self.assertFalse(any("larger than limit" in str(d) for d in diags))
        _card, diags = parse_card.parse_card_text(at + "#")
        self.assertTrue(any("larger than limit" in str(d) for d in diags))

    def test_a_path_at_the_depth_and_component_limits_is_accepted_and_beyond_is_refused(self):
        depth = int(limits.value_of("duel/content/paths/card_paths.py", "MAX_DEPTH"))
        comp = int(limits.value_of("duel/content/paths/card_paths.py", "MAX_COMPONENT_BYTES"))
        self.assertIsNone(card_paths.path_problem("/".join(["a"] * depth)))
        self.assertIsNotNone(card_paths.path_problem("/".join(["a"] * (depth + 1))))
        self.assertIsNone(card_paths.path_problem("a" * comp))
        self.assertIsNotNone(card_paths.path_problem("a" * (comp + 1)))

    def test_artwork_at_the_dimension_limit_is_read_and_beyond_is_refused(self):
        dim = int(limits.value_of("duel/import/art/art.py", "MAX_DIMENSION"))
        art.probe_image(png(dim, 1))
        with self.assertRaises(art.ArtError):
            art.probe_image(png(dim + 1, 1))

    def test_the_page_states_what_was_not_run_and_has_no_host_path(self):
        page = limits.render()
        self.assertIn("## Not run", page)
        self.assertIn("Sanitizers", page)
        self.assertNotRegex(page, r"/home/|[A-Za-z]:\\")


if __name__ == "__main__":
    unittest.main()
