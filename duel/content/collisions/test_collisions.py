import itertools
import unittest

import collisions as c


def card(folder, id_):
    return {"folder": folder, "entry": {"id": id_}}


class CollisionTests(unittest.TestCase):
    def test_unique_ids_are_kept_in_a_fixed_order(self):
        kept, q, d = c.resolve_collisions([card("b", "lab.b"), card("a", "lab.a")])
        self.assertEqual([k["entry"]["id"] for k in kept], ["lab.a", "lab.b"])
        self.assertEqual((q, d), ([], []))

    def test_two_customs_with_one_id_are_both_quarantined(self):
        kept, q, d = c.resolve_collisions([card("m", "lab.x"), card("n", "lab.x"), card("o", "lab.ok")])
        self.assertEqual([k["folder"] for k in kept], ["o"])
        self.assertEqual([x["folder"] for x in q], ["m", "n"])
        self.assertEqual(len(d), 2)
        self.assertTrue(all(x["code"] == "CARD_COLLISION" for x in d))
        self.assertIn("claimed by n", d[0]["observed"])

    def test_case_and_normalization_folding(self):
        kept, q, _ = c.resolve_collisions([card("a", "lab.cafe\u0301"), card("b", "lab.caf\u00e9")])
        self.assertEqual(kept, [])
        self.assertEqual(len(q), 2)
        kept, q, _ = c.resolve_collisions([card("a", "lab.sky"), card("b", "lab.SKY")])
        self.assertEqual(len(q), 2)

    def test_an_imported_original_is_preserved_and_the_custom_is_quarantined(self):
        kept, q, d = c.resolve_collisions([card("mine", "original.4007"), card("ok", "lab.ok")], originals=["original.4007"])
        self.assertEqual([k["folder"] for k in kept], ["ok"])
        self.assertEqual([x["folder"] for x in q], ["mine"])
        self.assertIn("reserved by an imported original", d[0]["observed"])

    def test_result_is_the_same_for_every_input_order(self):
        items = [card("a", "lab.x"), card("b", "lab.x"), card("c", "lab.y"), card("d", "original.1")]
        base = c.resolve_collisions(items, ["original.1"])
        for perm in itertools.permutations(items):
            self.assertEqual(c.resolve_collisions(list(perm), ["original.1"]), base)

    def test_empty(self):
        self.assertEqual(c.resolve_collisions([]), ([], [], []))


class DependencyTests(unittest.TestCase):
    def test_no_requirements_excludes_nothing(self):
        self.assertEqual(c.check_dependencies(["a", "b"], {}), ([], []))

    def test_missing_requirement(self):
        ex, d = c.check_dependencies(["a"], {"a": ["ghost"]})
        self.assertEqual(ex, ["a"])
        self.assertIn("does not exist", d[0]["observed"])
        self.assertEqual(d[0]["code"], "CARD_DEPENDENCY")

    def test_an_original_satisfies_a_requirement(self):
        self.assertEqual(c.check_dependencies(["a"], {"a": ["original.1"]}, originals=["original.1"]), ([], []))

    def test_cycle_excludes_every_member(self):
        ex, d = c.check_dependencies(["a", "b", "c", "z"], {"a": ["b"], "b": ["c"], "c": ["a"]})
        self.assertEqual(ex, ["a", "b", "c"])
        self.assertIn("cycle members: a, b, c", d[0]["observed"])

    def test_sorted_cycle_members_are_not_a_dependency_path(self):
        edges = {"a": ["c"], "c": ["b"], "b": ["a"]}
        excluded, diagnostics = c.check_dependencies(["c", "a", "b"], edges)
        self.assertEqual(excluded, ["a", "b", "c"])
        for diag in diagnostics:
            self.assertIn("cycle members: a, b, c", diag["observed"])

    def test_self_loop_is_a_cycle(self):
        ex, _ = c.check_dependencies(["a"], {"a": ["a"]})
        self.assertEqual(ex, ["a"])

    def test_exclusion_spreads_to_dependents(self):
        ex, d = c.check_dependencies(["a", "b", "c"], {"a": ["gone"], "b": ["a"], "c": ["b"]})
        self.assertEqual(ex, ["a", "b", "c"])
        self.assertIn("is excluded", d[2]["observed"])

    def test_independent_branch_survives(self):
        ex, _ = c.check_dependencies(["a", "b", "ok", "dep"], {"a": ["b"], "b": ["a"], "dep": ["ok"]})
        self.assertEqual(ex, ["a", "b"])

    def test_deep_chain_has_no_recursion_limit(self):
        n = 5000
        ids = [f"c{i}" for i in range(n)]
        req = {ids[i]: [ids[i + 1]] for i in range(n - 1)}
        req[ids[-1]] = [ids[0]]
        ex, _ = c.check_dependencies(ids, req)
        self.assertEqual(len(ex), n)

    def test_order_of_inputs_does_not_matter(self):
        req = {"a": ["b"], "b": ["a"], "c": ["x"]}
        base = c.check_dependencies(["a", "b", "c", "d"], req)
        for perm in itertools.permutations(["a", "b", "c", "d"]):
            self.assertEqual(c.check_dependencies(list(perm), req), base)


if __name__ == "__main__":
    unittest.main()
