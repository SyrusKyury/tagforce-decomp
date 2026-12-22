import unittest

import stable_ids as s


class IdTests(unittest.TestCase):
    def test_round_trip(self):
        self.assertEqual(s.definition_id(4007), "original.4007")
        self.assertEqual(s.external_id("original.4007"), 4007)
        self.assertEqual(s.external_id(s.definition_id(0)), 0)

    def test_bad_external_ids(self):
        for bad in (-1, 2**32 - 1, "4007", 4007.0, True, None):
            with self.assertRaises(ValueError):
                s.definition_id(bad)

    def test_bad_definitions(self):
        for bad in ("original.", "original.007", "original.-1", "lab.sky", "Original.1", 4007, None):
            with self.assertRaises(ValueError):
                s.external_id(bad)
            self.assertFalse(s.is_original(bad))
        self.assertTrue(s.is_original("original.0"))

    def test_numbers_follow_external_order_not_input_order(self):
        a = s.assign_numbers(["original.4009", "original.4007", "original.4100"])
        b = s.assign_numbers(["original.4100", "original.4009", "original.4007"])
        self.assertEqual(a, b)
        self.assertEqual(a, {"original.4007": 1, "original.4009": 2, "original.4100": 3})
        self.assertEqual(s.assign_numbers(["original.10", "original.9"]), {"original.9": 1, "original.10": 2})

    def test_numbers_reject_duplicates_and_foreign_ids(self):
        with self.assertRaises(ValueError):
            s.assign_numbers(["original.1", "original.1"])
        with self.assertRaises(ValueError):
            s.assign_numbers(["lab.sky"])
        self.assertEqual(s.assign_numbers([]), {})

    def test_collisions(self):
        cards = [{"id": "original.2"}, {"id": "original.1"}, {"id": "original.2"}, {"id": "lab.x"}, {"id": "lab.x"}]
        self.assertEqual(s.find_collisions(cards), ["original.2", "lab.x"])
        self.assertEqual(s.find_collisions([]), [])


if __name__ == "__main__":
    unittest.main()
