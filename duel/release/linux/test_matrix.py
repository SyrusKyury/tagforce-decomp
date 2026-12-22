import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import matrix as m


class ParseTests(unittest.TestCase):
    def test_parse_c_counts_passes_map_and_evidence(self):
        out = "build: gcc strict only (sanitizer runtimes not available on this host)\nPASS a\nPASS b\nVerified functions and links: (3, 7)\n"
        self.assertEqual(m.parse_c(out), (2, (3, 7), "gcc strict only (sanitizer runtimes not available on this host)"))

    def test_parse_c_reports_missing_parts_as_none(self):
        self.assertEqual(m.parse_c("nothing useful"), (0, None, None))
        self.assertEqual(m.parse_c("PASS x\n")[0:2], (1, None))

    def test_parse_c_does_not_count_pass_inside_a_line(self):
        self.assertEqual(m.parse_c("a PASS b\nFAIL PASS\n")[0], 0)

    def test_parse_py(self):
        self.assertEqual(m.parse_py("....\nRan 12 tests in 0.1s\nOK"), 12)
        self.assertEqual(m.parse_py("Ran 1 test in 0.0s"), 1)
        self.assertIsNone(m.parse_py("no summary"))

    def test_summarize(self):
        recs = [{"status": "PASS", "tests": 3}, {"status": "FAIL", "tests": None}, {"status": "PASS", "tests": 2}]
        self.assertEqual(m.summarize(recs), {"suites": 3, "failed": 1, "tests": 5})
        self.assertEqual(m.summarize([]), {"suites": 0, "failed": 0, "tests": 0})


class DiscoverTests(unittest.TestCase):
    def test_finds_known_suites_once_each(self):
        found = [d.relative_to(m.REPO).as_posix() for _, d in m.discover("")]
        self.assertEqual(len(found), len(set(found)))
        self.assertIn("duel/core/execution/journal", found)
        self.assertIn("duel/content/atomic", found)
        kinds = dict((d.relative_to(m.REPO).as_posix(), k) for k, d in m.discover(""))
        self.assertEqual(kinds["duel/core/execution/journal"], "c")
        self.assertEqual(kinds["duel/content/atomic"], "py")

    def test_only_filters_by_substring(self):
        only = m.discover("duel/ai/")
        self.assertTrue(only and all("duel/ai/" in d.as_posix() for _, d in only))
        self.assertEqual(m.discover("no-such-suite-anywhere"), [])

    def test_run_suite_reports_a_real_c_suite(self):
        (kind, d), = m.discover("duel/core/execution/journal")
        rec = m.run_suite((kind, d))
        self.assertEqual(rec["status"], "PASS")
        self.assertGreater(rec["tests"], 0)
        self.assertIsNotNone(rec["map"])

    def test_run_suite_marks_a_failing_suite(self):
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp) / "x"
            d.mkdir()
            (d / "test_fail.py").write_text("import unittest\nclass T(unittest.TestCase):\n    def test(self): self.fail('x')\n")
            old = m.REPO
            m.REPO = Path(tmp)
            try:
                rec = m.run_suite(("py", d))
            finally:
                m.REPO = old
        self.assertEqual(rec["status"], "FAIL")
        self.assertIn("tail", rec)


if __name__ == "__main__":
    unittest.main()
