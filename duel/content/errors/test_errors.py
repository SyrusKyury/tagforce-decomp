import re
import unittest
from pathlib import Path

import diagnostic as dg

SPEC = Path(__file__).parents[3] / "docs" / "duel-engine" / "TF1-Duel-Engine-Specification.md"


def args(**kw):
    base = dict(definition="lab.sky-dragon", file="card.toml", observed="level = 13", expected="1..12", fix="Use a level from 1 to 12")
    base.update(kw)
    return base


class ErrorCatalogTests(unittest.TestCase):
    def test_catalog_lists_exactly_the_codes_of_the_specification_table(self):
        text = SPEC.read_text(encoding="utf-8")
        table = text.split("## 8. Reliability and content isolation")[1].split("The inspector must show")[0]
        spec_codes = set(re.findall(r"^\| ([A-Z_]+) \|", table, re.M))
        spec_codes.discard("Code")
        self.assertEqual(set(dg.CATALOG["codes"]), spec_codes)

    def test_every_entry_is_complete(self):
        for code, e in dg.CATALOG["codes"].items():
            self.assertIn(e["severity"], dg.CATALOG["severities"], code)
            self.assertTrue(e["trigger"] and e["recovery"], code)
            self.assertRegex(code, r"^[A-Z]+(_[A-Z]+)+$")

    def test_inspector_fields_are_the_ones_of_the_specification(self):
        self.assertEqual(dg.CATALOG["inspector_fields"], ["severity", "code", "definition", "file", "location", "observed", "expected", "recovery", "fix"])

    def test_made_diagnostic_has_every_inspector_field_but_optional_location(self):
        d = dg.make("CARD_SCHEMA", location="line 9", **args())
        self.assertEqual(set(d), set(dg.CATALOG["inspector_fields"]))
        d = dg.make("CARD_SCHEMA", **args())
        self.assertEqual(set(d), set(dg.CATALOG["inspector_fields"]) - {"location"})

    def test_severity_and_recovery_come_from_the_catalog(self):
        d = dg.make("PACK_REFERENCE", **args())
        self.assertEqual((d["severity"], d["recovery"]), ("warning", dg.CATALOG["codes"]["PACK_REFERENCE"]["recovery"]))

    def test_unknown_code_and_empty_fields_are_rejected(self):
        with self.assertRaises(dg.DiagnosticError):
            dg.make("NOPE", **args())
        for field in ("definition", "file", "observed", "expected", "fix"):
            with self.assertRaises(dg.DiagnosticError):
                dg.make("CARD_SCHEMA", **args(**{field: ""}))
        with self.assertRaises(dg.DiagnosticError):
            dg.make("CARD_SCHEMA", location="", **args())

    def test_private_state_is_detected(self):
        self.assertFalse(dg.leaks_private_state(dg.make("CARD_SCHEMA", **args())))
        self.assertTrue(dg.leaks_private_state(dg.make("DECISION_STALE", **args(observed="hand = [4007, 4008]"))))
        self.assertTrue(dg.leaks_private_state(dg.make("DECISION_STALE", **args(observed="seed=12345"))))

    def test_repeats_are_collapsed_and_counted(self):
        a = dg.make("CARD_SCHEMA", **args())
        b = dg.make("CARD_SCHEMA", **args(observed="level = 0"))
        out = dg.dedupe([a, a, b, a])
        self.assertEqual([(d["observed"], d["count"]) for d in out], [("level = 13", 3), ("level = 0", 1)])


if __name__ == "__main__":
    unittest.main()
