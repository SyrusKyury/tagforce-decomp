import json
import unittest
from pathlib import Path

import first_difference as fd

GOOD = (Path(__file__).parent.parent / "envelope" / "example.trace.jsonl").read_text(encoding="utf-8")


def edit(i, fn, text=GOOD):
    lines = text.strip().split("\n")
    o = json.loads(lines[i])
    fn(o)
    lines[i] = json.dumps(o)
    return "\n".join(lines) + "\n"


class FirstDifferenceTests(unittest.TestCase):
    def test_equal_traces_have_no_difference(self):
        self.assertIsNone(fd.first_difference(GOOD, GOOD))

    def test_formatting_is_not_a_difference(self):
        spaced = "\n".join(json.dumps(json.loads(l), indent=None, sort_keys=False) for l in GOOD.strip().split("\n")) + "\n\n"
        self.assertIsNone(fd.first_difference(GOOD, spaced))

    def test_one_changed_field_is_found_with_both_values(self):
        d = fd.first_difference(GOOD, edit(3, lambda o: o.update(rng_cursor=7)))
        self.assertEqual((d.line, d.seq, d.path, d.expected, d.actual, d.reason), (4, 3, "rng_cursor", "1", "7", "field"))

    def test_first_of_two_differences_wins(self):
        other = edit(3, lambda o: o.update(rng_cursor=7), edit(1, lambda o: o.update(actor="p1")))
        d = fd.first_difference(GOOD, other)
        self.assertEqual((d.line, d.path), (2, "actor"))

    def test_field_present_on_one_side(self):
        d = fd.first_difference(GOOD, edit(2, lambda o: o.pop("cause")))
        self.assertEqual((d.path, d.expected, d.actual), ("cause", "1", fd.ABSENT))
        d = fd.first_difference(edit(2, lambda o: o.pop("cause")), GOOD)
        self.assertEqual((d.path, d.expected, d.actual), ("cause", fd.ABSENT, "1"))

    def test_header_is_compared_first_and_nested_paths_are_named(self):
        d = fd.first_difference(GOOD, edit(0, lambda o: o["rng"].update(seed="9")))
        self.assertEqual((d.line, d.seq, d.path), (1, 0, "rng.seed"))

    def test_list_elements_are_compared_by_position(self):
        d = fd.first_difference(GOOD, edit(1, lambda o: o.update(choices=["choice-0", "choice-1"])))
        self.assertEqual(d.path, "choices[1]")

    def test_type_change_is_a_difference(self):
        d = fd.first_difference(GOOD, edit(3, lambda o: o.update(rng_cursor="1")))
        self.assertEqual(d.path, "rng_cursor")

    def test_missing_and_extra_records(self):
        short = "\n".join(GOOD.strip().split("\n")[:-1]) + "\n"
        d = fd.first_difference(GOOD, short)
        self.assertEqual((d.reason, d.line, d.seq), ("missing_record", 5, 4))
        d = fd.first_difference(short, GOOD)
        self.assertEqual((d.reason, d.line), ("extra_record", 5))

    def test_describe_and_main(self):
        self.assertEqual(fd.describe(None), "no difference")
        d = fd.first_difference(GOOD, edit(3, lambda o: o.update(rng_cursor=7)))
        self.assertIn("field rng_cursor: expected 1, got 7", fd.describe(d))
        self.assertIn("missing record", fd.describe(fd.first_difference(GOOD, "\n".join(GOOD.strip().split("\n")[:-1]))))
        p = Path(__file__).parent.parent / "envelope" / "example.trace.jsonl"
        self.assertEqual(fd.main(["x", str(p), str(p)]), 0)
        self.assertEqual(fd.main(["x"]), 2)


if __name__ == "__main__":
    unittest.main()
