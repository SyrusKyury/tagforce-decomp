import json
import unittest
from pathlib import Path

import report as rp

ENV = Path(__file__).parent.parent / "envelope"
GOOD = (ENV / "example.trace.jsonl").read_text(encoding="utf-8")


def edit(i, fn, text=GOOD):
    lines = text.strip().split("\n")
    o = json.loads(lines[i])
    fn(o)
    lines[i] = json.dumps(o)
    return "\n".join(lines) + "\n"


class ReportTests(unittest.TestCase):
    def test_no_difference_gives_no_report(self):
        self.assertIsNone(rp.build_report(GOOD, GOOD))

    def test_public_field_is_shown_and_prefix_stops_at_the_difference(self):
        r = rp.build_report(GOOD, edit(3, lambda o: o.update(rng_cursor=2)))
        self.assertEqual(r["difference"]["path"], "rng_cursor")
        self.assertEqual((r["public"]["expected"], r["public"]["actual"]), ("1", "2"))
        self.assertEqual(r["prefix"], {"decisions": [{"seq": 1, "actor": "p0", "decision": "d1", "choices": ["choice-0"]}], "through_seq": 3})

    def test_private_field_values_are_masked_in_the_public_summary_only(self):
        r = rp.build_report(GOOD, edit(4, lambda o: o.update(state_hash="0" * 64)))
        self.assertEqual(r["public"]["expected"], rp.MASK)
        self.assertEqual(r["public"]["actual"], rp.MASK)
        self.assertEqual(r["difference"]["actual"], json.dumps("0" * 64))
        self.assertNotIn("0" * 64, rp.render({"public": r["public"]}))

    def test_decision_field_is_masked_too(self):
        r = rp.build_report(GOOD, edit(1, lambda o: o.update(choices=["choice-9"])))
        self.assertEqual(r["public"]["expected"], rp.MASK)
        self.assertEqual(r["difference"]["path"], "choices[0]")

    def test_prefix_excludes_later_decisions(self):
        extra = GOOD.rstrip("\n") + "\n" + json.dumps({"kind": "decision", "seq": 5, "revision": 3, "actor": "p1", "decision": "d2", "choices": ["choice-0"], "rng_cursor": 1, "state_hash": "a" * 64}) + "\n"
        r = rp.build_report(extra, edit(3, lambda o: o.update(rng_cursor=2), extra))
        self.assertEqual([d["seq"] for d in r["prefix"]["decisions"]], [1])

    def test_header_difference_has_an_empty_prefix_and_masked_values(self):
        r = rp.build_report(GOOD, edit(0, lambda o: o["rng"].update(seed="9")))
        self.assertEqual(r["prefix"]["decisions"], [])
        self.assertEqual(r["public"]["expected"], rp.MASK)

    def test_missing_record_is_masked(self):
        short = "\n".join(GOOD.strip().split("\n")[:-1]) + "\n"
        r = rp.build_report(GOOD, short)
        self.assertEqual(r["difference"]["reason"], "missing_record")
        self.assertEqual(r["public"]["expected"], rp.MASK)

    def test_render_is_canonical_and_stable(self):
        a = rp.render(rp.build_report(GOOD, edit(3, lambda o: o.update(rng_cursor=2))))
        b = rp.render(rp.build_report(GOOD, edit(3, lambda o: o.update(rng_cursor=2))))
        self.assertEqual(a, b)
        self.assertEqual(json.loads(a)["version"], 1)

    def test_main(self):
        p = ENV / "example.trace.jsonl"
        self.assertEqual(rp.main(["x", str(p), str(p)]), 0)
        self.assertEqual(rp.main(["x"]), 2)


if __name__ == "__main__":
    unittest.main()
