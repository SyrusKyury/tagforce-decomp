import itertools
import unittest

import classes as c


def f(**kw):
    base = {"reference_reached": True, "candidate_reached": True, "fields_compared": 5, "difference": False}
    base.update(kw)
    return base


class ClassifyTests(unittest.TestCase):
    def test_each_class(self):
        self.assertEqual(c.classify(f())["class"], c.MATCH)
        self.assertEqual(c.classify(f(difference=True))["class"], c.DIVERGENCE)
        self.assertEqual(c.classify(f(reference_reached=False))["class"], c.UNVISITED)
        self.assertEqual(c.classify(f(candidate_reached=False))["class"], c.UNVISITED)
        self.assertEqual(c.classify(f(unsupported_mechanic="union"))["class"], c.UNSUPPORTED)
        self.assertEqual(c.classify(f(fault="SCRIPT_BUDGET"))["class"], c.FAULT)

    def test_nothing_compared_proves_nothing(self):
        self.assertEqual(c.classify(f(fields_compared=0))["class"], c.UNVISITED)

    def test_precedence(self):
        everything = f(difference=True, reference_reached=False, unsupported_mechanic="x", fault="y")
        self.assertEqual(c.classify(everything)["class"], c.FAULT)
        self.assertEqual(c.classify(f(difference=True, reference_reached=False, unsupported_mechanic="x"))["class"], c.UNSUPPORTED)
        self.assertEqual(c.classify(f(difference=True, reference_reached=False))["class"], c.UNVISITED)
        self.assertEqual(c.classify(f(difference=True))["class"], c.DIVERGENCE)
        self.assertEqual(c.PRECEDENCE[0], c.FAULT)
        self.assertEqual(set(c.PRECEDENCE), set(c.CLASSES))

    def test_a_difference_without_reference_evidence_is_not_confirmed(self):
        self.assertNotEqual(c.classify(f(difference=True, reference_reached=False))["class"], c.DIVERGENCE)

    def test_reasons_are_text(self):
        for kw in ({}, {"difference": True}, {"fault": "x"}, {"unsupported_mechanic": "y"}, {"reference_reached": False}):
            self.assertTrue(c.classify(f(**kw))["reason"])

    def test_malformed_findings_are_rejected(self):
        for bad in (None, [], {}, f(extra=1), f(difference="no"), f(fields_compared=-1), f(fields_compared=True),
                    f(fault=""), f(unsupported_mechanic=3), f(path=None)):
            with self.assertRaises(c.FindingError):
                c.classify(bad)
        missing = f()
        del missing["difference"]
        with self.assertRaises(c.FindingError):
            c.classify(missing)

    def test_path_is_allowed_evidence(self):
        self.assertEqual(c.classify(f(path="summon.fusion"))["class"], c.MATCH)


class SummaryTests(unittest.TestCase):
    def test_empty_run_is_inconclusive_not_compatible(self):
        self.assertEqual(c.summarize([])["verdict"], "inconclusive")

    def test_all_matches_are_compatible(self):
        s = c.summarize([f(), f(fields_compared=1)])
        self.assertEqual((s["verdict"], s["total"], s["counts"][c.MATCH]), ("compatible", 2, 2))

    def test_a_failure_makes_the_run_incompatible(self):
        self.assertEqual(c.summarize([f(), f(difference=True)])["verdict"], "incompatible")
        self.assertEqual(c.summarize([f(), f(fault="x")])["verdict"], "incompatible")

    def test_gaps_make_it_incomplete(self):
        self.assertEqual(c.summarize([f(), f(reference_reached=False)])["verdict"], "incomplete")
        self.assertEqual(c.summarize([f(), f(unsupported_mechanic="x")])["verdict"], "incomplete")

    def test_failure_outranks_gaps(self):
        self.assertEqual(c.summarize([f(reference_reached=False), f(difference=True)])["verdict"], "incompatible")

    def test_order_of_findings_does_not_matter(self):
        items = [f(), f(difference=True), f(reference_reached=False), f(unsupported_mechanic="m")]
        base = c.summarize(items)
        for perm in itertools.permutations(items):
            self.assertEqual(c.summarize(list(perm)), base)

    def test_claims_and_failures(self):
        self.assertTrue(c.claims_compatibility(c.MATCH))
        for k in (c.UNVISITED, c.UNSUPPORTED, c.FAULT, c.DIVERGENCE):
            self.assertFalse(c.claims_compatibility(k))
        self.assertTrue(c.is_candidate_failure(c.FAULT) and c.is_candidate_failure(c.DIVERGENCE))
        self.assertFalse(c.is_candidate_failure(c.UNVISITED) or c.is_candidate_failure(c.MATCH) or c.is_candidate_failure(c.UNSUPPORTED))


if __name__ == "__main__":
    unittest.main()
