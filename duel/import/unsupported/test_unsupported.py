import json
import unittest

import unsupported as u

SKIPS = [(5, 4010, "token: dynamic card, needs separate treatment"),
         (2, 4003, "inactive row (presence flag clear)"),
         (9, 4020, "attribute 0 has no schema value (0 is dynamic)"),
         (3, 4004, "token: dynamic card, needs separate treatment"),
         (7, 4012, "something new")]


class UnsupportedTests(unittest.TestCase):
    def test_categories(self):
        want = {"token: x": "token", "inactive row (presence flag clear)": "inactive", "kind 99 is not a known card category":
                "unknown-kind", "attribute 0 has no schema value": "dynamic-or-unmapped-attribute", "race code 21 has no schema value":
                "unmapped-race", "level 13 is outside 1..12": "level-out-of-range", "spell icon 9 has no schema subtype":
                "spell-trap-icon", "trap icon 9 has no schema subtype": "spell-trap-icon", "schema: id: bad": "schema",
                "weird": "other"}
        for reason, cat in want.items():
            self.assertEqual(u.category(reason), cat, reason)

    def test_report_is_sorted_and_counted(self):
        rep = u.build(SKIPS)
        self.assertEqual(rep["total"], 5)
        self.assertEqual([e["external_id"] for e in rep["entries"]], [4003, 4004, 4010, 4012, 4020])
        self.assertEqual(rep["counts"], {"dynamic-or-unmapped-attribute": 1, "inactive": 1, "other": 1, "token": 2})

    def test_order_independent_and_canonical(self):
        a = u.to_json(u.build(SKIPS))
        b = u.to_json(u.build(list(reversed(SKIPS))))
        self.assertEqual(a, b)
        self.assertTrue(a.endswith("}\n") and a.count("\n") == 1)
        self.assertEqual(json.loads(a)["total"], 5)

    def test_empty_report(self):
        rep = u.build([])
        self.assertEqual(rep, {"total": 0, "counts": {}, "entries": []})
        self.assertEqual(u.summary_lines(rep), ["0 unsupported"])

    def test_summary_lines_most_frequent_first(self):
        lines = u.summary_lines(u.build(SKIPS))
        self.assertEqual(lines[0], "5 unsupported")
        self.assertTrue(lines[1].endswith("token"))

    def test_report_has_no_card_text_fields(self):
        for e in u.build(SKIPS)["entries"]:
            self.assertEqual(sorted(e), ["category", "external_id", "reason", "record_index"])


if __name__ == "__main__":
    unittest.main()
