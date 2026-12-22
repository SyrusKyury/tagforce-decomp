import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import report as r

MATRIX = {
    "toolchain": {"git": "abc1234", "os": "TestOS", "python": "3.13", "gcc": "gcc test"},
    "summary": {"suites": 3, "tests": 10, "failed": 1},
    "suites": [
        {"suite": "duel/a", "kind": "c", "status": "PASS", "tests": 4, "map": [1, 2], "evidence": "gcc strict only"},
        {"suite": "duel/b", "kind": "c", "status": "FAIL", "tests": 3, "map": [1, 1], "evidence": "gcc strict only"},
        {"suite": "duel/c", "kind": "py", "status": "PASS", "tests": 3},
    ],
}


def part(i, scope, tests, status):
    return {"id": i, "scope": scope, "tests": tests, "status": status}


PARTS = [part("P1", "duel/a", "T01 T02", "ACCEPTED"), part("P2", "duel/z", "T02", "PLANNED"), part("P3", "duel/b", "T03", "ACCEPTED"),
         part("P4", "duel/c", "T04", "ACCEPTED"), part("P5", "duel/missing", "T05", "ACCEPTED"), part("P6", "duel/x", "T06", "PLANNED")]


class ClassifyTests(unittest.TestCase):
    def test_every_class(self):
        c = lambda s: r.classify(s, PARTS, MATRIX)[0]
        self.assertEqual(c("T01"), "PARTS ACCEPTED")
        self.assertEqual(c("T02"), "PARTIAL")
        self.assertEqual(c("T03"), "SUITE FAILED")
        self.assertEqual(c("T04"), "PARTS ACCEPTED")
        self.assertEqual(c("T05"), "PARTS ACCEPTED")          # accepted, no suite ran for its scope: counted, and named as such
        self.assertEqual(r.classify("T05", PARTS, MATRIX)[2], ["P5"])
        self.assertEqual(r.classify("T01", PARTS, MATRIX)[2], [])
        self.assertEqual(c("T06"), "NOT STARTED")
        self.assertEqual(c("T07"), "NO PART")

    def test_part_ids_are_listed_and_test_ids_match_whole_tokens(self):
        parts = [part("Q", "duel/a", "T010 T01X", "ACCEPTED")]
        self.assertEqual(r.classify("T01", parts, MATRIX), ("NO PART", [], []))
        self.assertEqual(r.classify("T02", PARTS, MATRIX)[1], ["P1", "P2"])
        parts2 = PARTS + [part("P7", "duel/b", "T06", "ACCEPTED")]
        self.assertEqual(r.classify("T06", parts2, MATRIX)[0], "SUITE FAILED")


class ParseTests(unittest.TestCase):
    def test_scenarios_come_from_table_rows_only(self):
        text = "| Test | Setup | Observation |\n|---|---|---|\n| T01 | do a | see b |\n| T02 | x | y |\nT03 not a row\n| W01 | no | no |\n"
        s = r.load_scenarios(text)
        self.assertEqual(list(s), ["T01", "T02"])
        self.assertEqual(s["T01"], ("do a", "see b"))

    def test_the_real_spec_has_26_scenarios(self):
        s = r.load_scenarios(r.SPEC.read_text(encoding="utf-8"))
        self.assertEqual(list(s), [f"T{i:02d}" for i in range(1, 27)])

    def test_slice_hash(self):
        self.assertEqual(r.slice_hash("a\nstate_hash " + "ab" * 32 + "\n"), "ab" * 32)
        self.assertIsNone(r.slice_hash("state_hash short\n"))
        self.assertIsNone(r.slice_hash(""))

    def test_suite_status(self):
        self.assertEqual(r.suite_status(MATRIX, "duel/a"), "PASS")
        self.assertIsNone(r.suite_status(MATRIX, "duel/none"))


class RenderTests(unittest.TestCase):
    def setUp(self):
        self.scen = r.load_scenarios("| T01 | s1 | o1 |\n| T02 | s2 | o2 |\n| T03 | s3 | o3 |\n| T07 | s7 | o|7 |\n")

    def test_report_names_revision_toolchain_classes_and_gaps(self):
        text = r.render(MATRIX, PARTS, self.scen, "state_hash " + "cd" * 32 + "\n")
        for needle in ("`abc1234`", "TestOS", "gcc test", "| T01 | PARTS ACCEPTED |", "| T02 | PARTIAL |", "| T03 | SUITE FAILED |",
                       "| T07 | NO PART |", "`" + "cd" * 32 + "`", "- duel/b", "Windows and macOS", "does not say the end-to-end scenario passed",
                       "2 C suites: gcc strict only", "1 Python suites"):
            self.assertIn(needle, text)

    def test_output_is_a_function_of_the_inputs(self):
        self.assertEqual(r.render(MATRIX, PARTS, self.scen), r.render(MATRIX, PARTS, self.scen))
        self.assertNotIn("/home/", r.render(MATRIX, PARTS, self.scen))

    def test_many_parts_are_abbreviated(self):
        parts = [part(f"P{i}", "duel/a", "T01", "ACCEPTED") for i in range(9)]
        text = r.render(MATRIX, parts, self.scen)
        self.assertIn("(+3)", text)

    def test_parts_without_a_suite_are_named(self):
        parts = [part("D1", "docs/x", "T01", "ACCEPTED"), part("D2", "duel/a", "T01", "ACCEPTED")]
        self.assertIn("D1, D2 [no suite: 1]", r.render(MATRIX, parts, self.scen))

    def test_no_failures_section_says_none(self):
        m = dict(MATRIX, suites=[MATRIX["suites"][0]], summary={"suites": 1, "tests": 4, "failed": 0})
        self.assertIn("- none", r.render(m, PARTS, self.scen))


class RealDataTests(unittest.TestCase):
    def test_real_subtasks_load_and_use_known_columns(self):
        parts = r.load_parts(r.SUBTASKS)
        self.assertGreater(len(parts), 100)
        self.assertTrue(all({"id", "scope", "tests", "status"} <= set(p) for p in parts[:3]))


if __name__ == "__main__":
    unittest.main()
