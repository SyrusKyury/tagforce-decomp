import json
import unittest
from pathlib import Path

import check_envelope as ce

HERE = Path(__file__).parent
GOOD = (HERE / "example.trace.jsonl").read_text(encoding="utf-8")


def mutate(line_no, fn):
    lines = GOOD.strip().split("\n")
    obj = json.loads(lines[line_no])
    fn(obj)
    lines[line_no] = json.dumps(obj, separators=(",", ":"))
    return "\n".join(lines) + "\n"


class EnvelopeTests(unittest.TestCase):
    def test_blank_line_is_not_a_record(self):
        errors, _ = ce.check_trace(GOOD.replace("\n", "\n\n", 1))
        self.assertTrue(any("line 2" in error for error in errors))

    def test_example_trace_conforms(self):
        errs, n = ce.check_trace(GOOD)
        self.assertEqual(errs, [])
        self.assertEqual(n, 4)

    def test_missing_state_hash_is_rejected(self):
        errs, _ = ce.check_trace(mutate(1, lambda o: o.pop("state_hash")))
        self.assertTrue(any("state_hash" in e for e in errs))

    def test_unknown_field_is_rejected(self):
        errs, _ = ce.check_trace(mutate(2, lambda o: o.update(pointer="0x1000")))
        self.assertTrue(any("unknown field" in e for e in errs))

    def test_unknown_kind_is_rejected(self):
        errs, _ = ce.check_trace(mutate(1, lambda o: o.update(kind="chat")))
        self.assertTrue(errs)

    def test_integer_beyond_u32_is_rejected(self):
        errs, _ = ce.check_trace(mutate(3, lambda o: o.update(rng_cursor=2**32)))
        self.assertTrue(any("above" in e for e in errs))

    def test_seq_gap_is_rejected(self):
        errs, _ = ce.check_trace(mutate(2, lambda o: o.update(seq=9)))
        self.assertTrue(any("expected" in e for e in errs))

    def test_cause_must_be_earlier(self):
        errs, _ = ce.check_trace(mutate(2, lambda o: o.update(cause=2)))
        self.assertTrue(any("cause" in e for e in errs))

    def test_header_must_come_first_and_only_once(self):
        lines = GOOD.strip().split("\n")
        errs, _ = ce.check_trace("\n".join(lines[1:]) + "\n")
        self.assertTrue(any("header" in e for e in errs))
        errs, _ = ce.check_trace("\n".join(lines + [lines[0]]) + "\n")
        self.assertTrue(any("second header" in e for e in errs))

    def test_wrong_edition_and_bad_seed_text(self):
        errs, _ = ce.check_trace(mutate(0, lambda o: o.update(edition="EU")))
        self.assertTrue(errs)
        errs, _ = ce.check_trace(mutate(0, lambda o: o["rng"].update(seed=12345)))
        self.assertTrue(errs)

    def test_not_json_and_empty(self):
        errs, _ = ce.check_trace("{oops\n")
        self.assertTrue(any("not JSON" in e for e in errs))
        errs, _ = ce.check_trace("")
        self.assertEqual(errs, ["empty trace"])

    def test_main_exit_codes(self):
        self.assertEqual(ce.main(["x", str(HERE / "example.trace.jsonl")]), 0)
        self.assertEqual(ce.main(["x"]), 2)


if __name__ == "__main__":
    unittest.main()
