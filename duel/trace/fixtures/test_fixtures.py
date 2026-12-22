import json
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).parent
for sub in ("envelope", "diff"):
    sys.path.insert(0, str(HERE.parent / sub))
import check_envelope  # noqa: E402
import first_difference as fd  # noqa: E402

EXP = (HERE / "expected.trace.jsonl").read_text(encoding="utf-8")
ACT = (HERE / "actual.trace.jsonl").read_text(encoding="utf-8")
WANT = json.loads((HERE / "expected-difference.json").read_text(encoding="utf-8"))


def differing_leaves(a_text, b_text):
    """Count every differing leaf, not only the first, by walking each line pair."""
    count = 0
    for a, b in zip(a_text.strip().split("\n"), b_text.strip().split("\n")):
        x, y = json.loads(a), json.loads(b)
        for key in set(x) | set(y):
            if x.get(key) != y.get(key):
                count += 1
    return count


class FixtureTests(unittest.TestCase):
    def test_both_traces_are_valid_envelopes(self):
        for text in (EXP, ACT):
            self.assertEqual(check_envelope.check_trace(text)[0], [])

    def test_they_differ_in_exactly_one_field(self):
        self.assertEqual(differing_leaves(EXP, ACT), 1)
        self.assertEqual(len(EXP.strip().split("\n")), len(ACT.strip().split("\n")))

    def test_the_core_reports_the_expected_difference(self):
        d = fd.first_difference(EXP, ACT)
        self.assertEqual({"line": d.line, "seq": d.seq, "path": d.path, "expected": d.expected, "actual": d.actual, "reason": d.reason}, WANT)

    def test_the_difference_is_symmetric_in_place_and_swapped_in_value(self):
        d = fd.first_difference(ACT, EXP)
        self.assertEqual((d.line, d.path, d.expected, d.actual), (WANT["line"], WANT["path"], WANT["actual"], WANT["expected"]))

    def test_identical_copies_have_no_difference(self):
        self.assertIsNone(fd.first_difference(EXP, EXP))
        self.assertIsNone(fd.first_difference(ACT, ACT))

    def test_expected_trace_is_the_envelope_example(self):
        self.assertEqual(EXP, (HERE.parent / "envelope" / "example.trace.jsonl").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
