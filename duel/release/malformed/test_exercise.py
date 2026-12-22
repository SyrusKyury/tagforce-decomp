import tempfile
import unittest
from pathlib import Path

import exercise


class ExerciseTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.result = exercise.run_content(self.tmp.name)

    def test_the_pipeline_finishes_and_publishes_despite_hostile_folders(self):
        self.assertEqual(self.result["status"], "OK")
        self.assertTrue(self.result["published"])

    def test_every_valid_card_survives_and_no_hostile_id_is_accepted(self):
        for id_ in exercise.VALID:
            self.assertIn(id_, self.result["ids"])
        for bad in ("lab.dup", "lab.outside"):
            self.assertNotIn(bad, self.result["ids"])
        self.assertTrue(all(i.startswith("lab.") and len(i) < 100 and ".." not in i for i in self.result["ids"]))

    def test_each_hostile_folder_is_rejected_or_ignored_with_diagnostics(self):
        hostile = [n for n, data in exercise.hostile_cases() if data is not None]
        for name in hostile:
            self.assertIn(name, self.result["rejected"], name)
        self.assertGreaterEqual(self.result["diagnostics"], len(hostile))

    def test_a_link_to_an_outside_card_is_not_followed(self):
        self.assertNotIn("link-out", self.result["rejected"])
        self.assertNotIn("lab.outside", self.result["ids"])

    def test_running_the_exercise_twice_gives_the_same_result(self):
        with tempfile.TemporaryDirectory() as other:
            again = exercise.run_content(other)
        self.assertEqual(again, self.result)

    def test_the_malicious_script_suite_passes(self):
        ok, passes, _tail = exercise.run_scripts()
        self.assertTrue(ok)
        self.assertGreaterEqual(passes, 6)

    def test_the_input_root_is_not_modified_by_the_pipeline(self):
        root = Path(self.tmp.name) / "cards"
        before = sorted(str(p.relative_to(root)) for p in root.rglob("*"))
        exercise.recovery.recover(root, Path(self.tmp.name) / "store2")
        self.assertEqual(before, sorted(str(p.relative_to(root)) for p in root.rglob("*")))


if __name__ == "__main__":
    unittest.main()
