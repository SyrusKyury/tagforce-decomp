import unittest

import redact as rd
from redact import diagnostic as dg


def diag(observed="level = 13", **kw):
    base = dict(definition="lab.x", file="card.toml", observed=observed, expected="1..12", fix="Use 1 to 12")
    base.update(kw)
    return dg.make("CARD_SCHEMA", **base)


class RedactTests(unittest.TestCase):
    def test_private_values_are_hidden_and_keys_stay(self):
        self.assertEqual(rd.redact_text("hand = [4007, 4008]"), "hand = <hidden>")
        self.assertEqual(rd.redact_text("seed=12345 and level=3"), "seed=<hidden> and level=3")
        self.assertEqual(rd.redact_text('deck_order: "a b"'), "deck_order: <hidden>")
        self.assertEqual(rd.redact_text("FaceDown = 4007"), "FaceDown = <hidden>")

    def test_text_without_private_keys_is_unchanged(self):
        s = "level = 13 is above 12; the hand of the rules is not here"
        self.assertEqual(rd.redact_text(s), s)

    def test_redaction_removes_what_the_leak_check_flags(self):
        d = diag(observed="hand = [4007]")
        self.assertTrue(dg.leaks_private_state(d))
        self.assertFalse("4007" in rd.redact(d)["observed"])

    def test_redact_does_not_modify_its_input_and_keeps_other_fields(self):
        d = diag(observed="seed=99")
        r = rd.redact(d)
        self.assertEqual(d["observed"], "seed=99")
        self.assertEqual((r["code"], r["severity"], r["recovery"]), (d["code"], d["severity"], d["recovery"]))

    def test_all_text_fields_are_redacted(self):
        d = diag(observed="x", expected="seed=1", fix="hand = [1]", location="deck_order: z")
        r = rd.redact(d)
        for f in ("expected", "fix", "location"):
            self.assertIn(rd.HIDDEN, r[f], f)

    def test_publish_collapses_messages_that_differ_only_in_a_private_value(self):
        out = rd.publish([diag("seed=1"), diag("seed=2"), diag("seed=3")])
        self.assertEqual(len(out), 1)
        self.assertEqual((out[0]["observed"], out[0]["count"]), ("seed=<hidden>", 3))

    def test_publish_keeps_distinct_messages_in_first_seen_order(self):
        out = rd.publish([diag("a"), diag("b"), diag("a")])
        self.assertEqual([(d["observed"], d["count"]) for d in out], [("a", 2), ("b", 1)])

    def test_publish_cut_is_announced_not_silent(self):
        out = rd.publish([diag(f"m{i}") for i in range(5)], limit=3)
        self.assertEqual(len(out), 4)
        self.assertEqual((out[-1]["code"], out[-1]["count"]), ("SUMMARY", 2))
        self.assertEqual(len(rd.publish([diag("a")], limit=3)), 1)

    def test_empty_input(self):
        self.assertEqual(rd.publish([]), [])


if __name__ == "__main__":
    unittest.main()
