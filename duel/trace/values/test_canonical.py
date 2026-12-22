import unittest

import canonical as c


class CanonicalTests(unittest.TestCase):
    def test_invalid_unicode_and_mixed_keys_raise_contract_errors(self):
        for value in ("\ud800", {"x": 1, 2: 3}):
            with self.subTest(value=repr(value)), self.assertRaises(c.CanonicalError):
                c.dumps(value)
        self.assertFalse(c.is_canonical("1" * 5000))

    def test_keys_are_sorted_without_whitespace(self):
        self.assertEqual(c.dumps({"b": 1, "a": [2, "x"]}), '{"a":[2,"x"],"b":1}')

    def test_integers_are_plain_decimal(self):
        self.assertEqual(c.dumps([0, 7, 4294967295]), "[0,7,4294967295]")

    def test_rejected_numbers(self):
        for bad in (-1, 2**32, 1.5, True):
            with self.assertRaises(c.CanonicalError):
                c.dumps({"n": bad})

    def test_null_is_rejected_and_must_be_omitted(self):
        with self.assertRaises(c.CanonicalError):
            c.dumps({"a": None})

    def test_strings_must_be_nfc_without_control_characters(self):
        self.assertEqual(c.dumps("\u00e9"), '"\u00e9"')
        with self.assertRaises(c.CanonicalError):
            c.dumps("e\u0301")
        with self.assertRaises(c.CanonicalError):
            c.dumps("a\x00b")
        with self.assertRaises(c.CanonicalError):
            c.dumps("tab\there")

    def test_non_text_key_and_unsupported_type(self):
        with self.assertRaises(c.CanonicalError):
            c.dumps({1: 2})
        with self.assertRaises(c.CanonicalError):
            c.dumps({"a": {1, 2}})

    def test_array_order_is_kept_and_sets_are_sorted(self):
        self.assertEqual(c.dumps(["b", "a"]), '["b","a"]')
        self.assertEqual(c.sorted_set(["b", "a", "b"]), ["a", "b"])

    def test_is_canonical(self):
        self.assertTrue(c.is_canonical('{"a":1,"b":[2]}'))
        self.assertFalse(c.is_canonical('{"b":1,"a":2}'))
        self.assertFalse(c.is_canonical('{"a": 1}'))
        self.assertFalse(c.is_canonical('{"a":1.0}'))
        self.assertFalse(c.is_canonical('{"a":1,"a":2}'))
        self.assertFalse(c.is_canonical("not json"))

    def test_duplicate_key_is_an_error_on_load(self):
        with self.assertRaises(c.CanonicalError):
            c.loads('{"a":1,"a":2}')

    def test_numeric_id_differs_from_text_id(self):
        self.assertNotEqual(c.dumps({"id": 1}), c.dumps({"id": "1"}))

    def test_same_value_same_bytes_regardless_of_insertion_order(self):
        self.assertEqual(c.dumps({"x": 1, "y": 2}), c.dumps({"y": 2, "x": 1}))

    def test_envelope_example_is_canonical_after_reordering(self):
        import json
        from pathlib import Path
        p = Path(__file__).parent.parent / "envelope" / "example.trace.jsonl"
        if not p.exists():
            self.skipTest("envelope example not present on this branch")
        for line in p.read_text().strip().split("\n"):
            self.assertEqual(c.dumps(json.loads(line)), c.dumps(c.loads(c.dumps(json.loads(line)))))


if __name__ == "__main__":
    unittest.main()
