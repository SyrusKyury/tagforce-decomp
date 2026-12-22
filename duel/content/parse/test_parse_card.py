import tempfile
import unittest
from pathlib import Path

import parse_card as pc

SKY = (Path(__file__).parents[1] / "schema" / "fixtures" / "sky-dragon.toml").read_text(encoding="utf-8")


class ParseCardTests(unittest.TestCase):
    def test_parser_limits_quarantine_only_the_invalid_card(self):
        for value in ("[" * 2000 + "]" * 2000, "9" * 4500):
            card, errors = pc.parse_card_text("level = " + value)
            self.assertIsNone(card)
            self.assertEqual(errors[0]["code"], "CARD_SCHEMA")

    def test_valid_card_returns_the_table(self):
        card, diags = pc.parse_card_text(SKY)
        self.assertEqual(diags, [])
        self.assertEqual(card["id"], "lab.sky-dragon")

    def test_malformed_toml_names_the_line(self):
        card, diags = pc.parse_card_text('id = "lab.x"\nname = \n')
        self.assertIsNone(card)
        self.assertEqual((diags[0]["code"], diags[0]["location"]), ("CARD_SCHEMA", "line 2"))

    def test_invalid_field_names_file_line_and_field(self):
        card, diags = pc.parse_card_text(SKY.replace("level = 6", "level = 13"), file="my/card.toml")
        self.assertIsNone(card)
        d = diags[0]
        self.assertEqual((d["file"], d["definition"], d["location"]), ("my/card.toml", "lab.sky-dragon", "line 7"))
        self.assertIn("level", d["observed"])
        self.assertIn("level", d["fix"])

    def test_missing_required_field_has_no_line_but_still_a_diagnostic(self):
        card, diags = pc.parse_card_text(SKY.replace('name = "Sky Dragon"\n', ""))
        self.assertIsNone(card)
        d = [x for x in diags if "name" in x["observed"]][0]
        self.assertNotIn("location", d)

    def test_every_diagnostic_is_a_complete_inspector_record(self):
        _, diags = pc.parse_card_text(SKY.replace("level = 6", "level = 0").replace('type = "monster"', 'type = "gadget"'))
        self.assertGreaterEqual(len(diags), 2)
        for d in diags:
            self.assertTrue({"severity", "code", "definition", "file", "observed", "expected", "recovery", "fix"} <= set(d))

    def test_oversized_file_is_rejected_without_parsing(self):
        card, diags = pc.parse_card_text("# " + "x" * pc.MAX_CARD_FILE_BYTES)
        self.assertIsNone(card)
        self.assertEqual(diags[0]["observed"], "file larger than limit")

    def test_file_reader_handles_missing_and_non_utf8(self):
        with tempfile.TemporaryDirectory() as d:
            card, diags = pc.parse_card_file(Path(d) / "card.toml")
            self.assertIsNone(card)
            self.assertEqual(diags[0]["observed"], "FileNotFoundError")
            bad = Path(d) / "card.toml"
            bad.write_bytes(b"\xff\xfe\x00")
            card, diags = pc.parse_card_file(bad)
            self.assertEqual(diags[0]["observed"], "UnicodeDecodeError")
            good = Path(d) / "ok.toml"
            good.write_text(SKY, encoding="utf-8")
            self.assertIsNotNone(pc.parse_card_file(good)[0])

    def test_one_broken_card_does_not_stop_the_next(self):
        results = [pc.parse_card_text(t)[0] for t in ('id = ', SKY)]
        self.assertEqual([r is None for r in results], [True, False])

    def test_main(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "card.toml"
            p.write_text(SKY, encoding="utf-8")
            self.assertEqual(pc.main(["x", str(p)]), 0)
            p.write_text("id = ", encoding="utf-8")
            self.assertEqual(pc.main(["x", str(p)]), 1)
            self.assertEqual(pc.main(["x"]), 2)


if __name__ == "__main__":
    unittest.main()
