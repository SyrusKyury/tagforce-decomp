import hashlib
import json
import unittest
from pathlib import Path

import state_hash as sh

VECTORS = json.loads((Path(__file__).parent / "vectors.json").read_text(encoding="utf-8"))


class StateHashTests(unittest.TestCase):
    def test_golden_vectors(self):
        self.assertEqual(VECTORS["version"], 1)
        for v in VECTORS["vectors"]:
            self.assertEqual(sh.state_text(v["state"]), v["canonical"], v["name"])
            self.assertEqual(sh.state_hash(v["state"]), v["hash"], v["name"])

    def test_independent_recomputation_of_one_vector(self):
        # Recomputed with plain hashlib from the written definition, not through state_hash().
        digest = hashlib.sha256(b"tf1-state-hash-v1\n" + b'{"turn":1}').hexdigest()
        self.assertEqual(digest, sh.state_hash({"turn": 1}))

    def test_key_order_does_not_change_the_hash(self):
        self.assertEqual(sh.state_hash({"a": 1, "b": 2}), sh.state_hash({"b": 2, "a": 1}))

    def test_any_changed_field_changes_the_hash(self):
        base = {"turn": 1, "players": [{"lp": 8000}]}
        self.assertNotEqual(sh.state_hash(base), sh.state_hash({"turn": 2, "players": [{"lp": 8000}]}))
        self.assertNotEqual(sh.state_hash(base), sh.state_hash({"turn": 1, "players": [{"lp": 7999}]}))
        self.assertNotEqual(sh.state_hash(base), sh.state_hash({"turn": 1, "players": [{"lp": 8000}], "x": 0}))

    def test_list_order_matters(self):
        self.assertNotEqual(sh.state_hash({"l": [1, 2]}), sh.state_hash({"l": [2, 1]}))

    def test_domain_tag_separates_the_digest(self):
        plain = hashlib.sha256(b'{"turn":1}').hexdigest()
        self.assertNotEqual(plain, sh.state_hash({"turn": 1}))

    def test_hash_has_the_envelope_shape(self):
        import re
        self.assertRegex(sh.state_hash({}), r"^[0-9a-f]{64}$")

    def test_unrepresentable_state_is_rejected(self):
        for bad in ({"f": 1.5}, {"n": None}, {"b": True}, {"big": 2**40}, [1], "text"):
            with self.assertRaises(sh.canonical.CanonicalError):
                sh.state_hash(bad)


if __name__ == "__main__":
    unittest.main()
