import copy
import json
import tempfile
import unittest
from pathlib import Path

import compare

T = "x\nstate_hash " + "ab" * 32 + "\n"


def matrix(git="abc1234", tests=5, status="PASS"):
    return {"toolchain": {"git": git}, "summary": {"suites": 1, "tests": tests, "failed": 0 if status == "PASS" else 1},
            "suites": [{"suite": "duel/a", "status": status, "tests": tests}]}


class CompareTests(unittest.TestCase):
    def runs(self, **second):
        m2 = matrix(**second.get("m", {}))
        return [("linux", matrix(), T), ("windows", m2, second.get("t", T))]

    def test_identical_platforms_have_no_divergence(self):
        rows, bad = compare.compare(self.runs())
        self.assertEqual(bad, [])
        self.assertEqual(len(rows), 4)

    def test_a_single_platform_is_refused(self):
        self.assertTrue(compare.compare([("linux", matrix(), T)])[1][0].startswith("COUNT"))

    def test_another_revision_is_reported(self):
        self.assertTrue(any(b.startswith("REVISION") for b in compare.compare(self.runs(m={"git": "zzz"}))[1]))

    def test_a_failing_suite_is_reported(self):
        self.assertTrue(any(b.startswith("FAILED") for b in compare.compare(self.runs(m={"status": "FAIL"}))[1]))

    def test_a_different_test_count_names_the_suite(self):
        bad = compare.compare(self.runs(m={"tests": 6}))[1]
        self.assertTrue(any(b.startswith("SUITES: duel/a") for b in bad))

    def test_a_different_transcript_names_the_first_line(self):
        bad = compare.compare(self.runs(t=T.replace("x\n", "y\n")))[1]
        self.assertTrue(any(b.startswith("SLICE: line 1") for b in bad))

    def test_a_transcript_without_hash_is_reported(self):
        bad = compare.compare([("a", matrix(), "x\n"), ("b", matrix(), "x\n")])[1]
        self.assertEqual(sum(b.startswith("SLICE") and "no state hash" in b for b in bad), 2)

    def test_a_missing_suite_on_one_platform_is_reported(self):
        m = matrix()
        m["suites"] = []
        bad = compare.compare([("a", matrix(), T), ("b", m, T)])[1]
        self.assertTrue(any("missing" in b for b in bad))

    def test_load_and_main_with_crlf_and_missing_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            for name, text in (("linux", T), ("windows", T.replace("\n", "\r\n"))):
                d = Path(tmp) / name
                d.mkdir()
                (d / "matrix.json").write_text(json.dumps(matrix()))
                (d / "slice.txt").write_bytes(text.encode())
            self.assertEqual(compare.main(["c", str(Path(tmp) / "linux"), str(Path(tmp) / "windows")]), 0)
            self.assertEqual(compare.main(["c", str(Path(tmp) / "linux"), str(Path(tmp) / "nope")]), 1)
        self.assertEqual(compare.main(["c"]), 2)

    def test_the_slice_transcript_builder_matches_the_golden_text(self):
        import slice_transcript
        golden = (Path(__file__).resolve().parent.parent / "browser" / "expected_output.txt").read_bytes().replace(b"\r\n", b"\n")
        self.assertEqual(slice_transcript.build_and_run().encode(), golden)


if __name__ == "__main__":
    unittest.main()
