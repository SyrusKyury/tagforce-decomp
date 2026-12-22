import copy
import json
import unittest
from pathlib import Path

import check_kinds as ck

EXAMPLE = (Path(__file__).parent.parent / "envelope" / "example.trace.jsonl").read_text(encoding="utf-8")


def with_line(i, fn):
    lines = EXAMPLE.strip().split("\n")
    obj = json.loads(lines[i])
    fn(obj)
    lines[i] = json.dumps(obj)
    return "\n".join(lines) + "\n"


class KindTests(unittest.TestCase):
    def test_invalid_kind_is_reported_without_hashing_an_array(self):
        for kind in ([], {}):
            text = with_line(1, lambda row: row.update(kind=kind))
            self.assertTrue(any("line 2" in problem for problem in ck.check_records(text)))

    def test_catalog_agrees_with_the_schema(self):
        self.assertEqual(ck.catalog_problems(), [])

    def test_example_trace_has_no_kind_problems(self):
        self.assertEqual(ck.check_records(EXAMPLE), [])

    def test_decision_without_choices_is_rejected(self):
        self.assertTrue(any("choices" in p for p in ck.check_records(with_line(1, lambda o: o.pop("choices")))))

    def test_event_with_an_actor_is_rejected(self):
        self.assertTrue(any("actor" in p for p in ck.check_records(with_line(2, lambda o: o.update(actor="p0")))))

    def test_rng_without_cause_is_rejected(self):
        self.assertTrue(any("cause" in p for p in ck.check_records(with_line(3, lambda o: o.pop("cause")))))

    def test_hash_with_a_cursor_is_rejected(self):
        self.assertTrue(any("rng_cursor" in p for p in ck.check_records(with_line(4, lambda o: o.update(rng_cursor=1)))))

    def test_catalog_with_an_unknown_field_or_missing_kind_is_flagged(self):
        bad = copy.deepcopy(ck.CATALOG)
        bad["kinds"]["event"]["required"].append("pointer")
        self.assertTrue(any("pointer" in p for p in ck.catalog_problems(bad)))
        bad = copy.deepcopy(ck.CATALOG)
        del bad["kinds"]["hash"]
        self.assertTrue(any("kind list" in p for p in ck.catalog_problems(bad)))

    def test_catalog_with_an_unlisted_field_is_flagged(self):
        bad = copy.deepcopy(ck.CATALOG)
        bad["kinds"]["rng"]["forbidden"].remove("event")
        self.assertTrue(any("neither listed" in p for p in ck.catalog_problems(bad)))

    def test_main_codes(self):
        self.assertEqual(ck.main(["x", str(Path(__file__).parent.parent / "envelope" / "example.trace.jsonl")]), 0)
        self.assertEqual(ck.main(["x"]), 2)


if __name__ == "__main__":
    unittest.main()
