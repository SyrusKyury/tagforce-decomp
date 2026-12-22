import shutil
import tempfile
import unittest
from pathlib import Path

import atomic as a


class Crash(BaseException):
    simulated_crash = True


def crash_at(stage):
    def hook(s):
        if s == stage:
            raise Crash(stage)
    return hook


class AtomicTests(unittest.TestCase):
    def setUp(self):
        self.store = Path(tempfile.mkdtemp()) / "store"
        self.addCleanup(shutil.rmtree, self.store.parent, True)

    def test_encode_decode_round_trip(self):
        body = {"cards": [{"id": "lab.a"}], "n": 1}
        self.assertEqual(a.decode(a.encode(body)), (body, None))

    def test_decode_detects_tampering_and_bad_frames(self):
        text = a.encode({"n": 1})
        self.assertEqual(a.decode(text.replace('"n":1', '"n":2'))[1], "digest mismatch")
        self.assertEqual(a.decode("{")[1], "not valid JSON")
        self.assertEqual(a.decode("[]")[1], "unexpected frame")
        self.assertEqual(a.decode('{"format":1,"sha256":"x"}')[1], "unexpected frame")
        self.assertIn("unsupported format", a.decode(text.replace('"format":1', '"format":9'))[1])
        self.assertEqual(a.decode("[" * 100000)[1], "not valid JSON")

    def test_first_publish_then_load(self):
        self.assertEqual(a.load(self.store), (None, None))
        a.publish(self.store, {"v": 1})
        self.assertEqual(a.load(self.store), ({"v": 1}, "active"))

    def test_second_publish_replaces_and_keeps_the_previous(self):
        a.publish(self.store, {"v": 1})
        a.publish(self.store, {"v": 2})
        self.assertEqual(a.load(self.store), ({"v": 2}, "active"))
        self.assertEqual(a.decode((self.store / a.PREVIOUS).read_text(encoding="utf-8"))[0], {"v": 1})

    def test_a_failing_validator_leaves_the_active_catalog_alone(self):
        a.publish(self.store, {"v": 1})
        with self.assertRaises(a.PublishError):
            a.publish(self.store, {"v": 2}, validator=lambda b: ["bad reference"])
        self.assertEqual(a.load(self.store), ({"v": 1}, "active"))
        self.assertEqual(list(self.store.glob(a.TEMP_PREFIX + "*")), [])

    def test_a_crash_before_the_replace_keeps_the_old_catalog(self):
        a.publish(self.store, {"v": 1})
        for stage in ("written", "validated"):
            with self.assertRaises(Crash):
                a.publish(self.store, {"v": 2}, fault=crash_at(stage))
            self.assertTrue(list(self.store.glob(a.TEMP_PREFIX + "*")), stage)     # debris stays, as after a real crash
            self.assertEqual(a.load(self.store), ({"v": 1}, "active"), stage)       # and load cleans it
            self.assertEqual(list(self.store.glob(a.TEMP_PREFIX + "*")), [])

    def test_a_crash_after_the_replace_has_the_new_catalog(self):
        a.publish(self.store, {"v": 1})
        with self.assertRaises(Crash):
            a.publish(self.store, {"v": 2}, fault=crash_at("replaced"))
        self.assertEqual(a.load(self.store), ({"v": 2}, "active"))

    def test_a_damaged_active_file_falls_back_to_the_previous(self):
        a.publish(self.store, {"v": 1})
        a.publish(self.store, {"v": 2})
        (self.store / a.ACTIVE).write_text("garbage", encoding="utf-8")
        self.assertEqual(a.load(self.store), ({"v": 1}, "previous"))
        (self.store / a.PREVIOUS).write_text("garbage", encoding="utf-8")
        self.assertEqual(a.load(self.store), (None, None))

    def test_a_damaged_active_file_is_not_copied_over_the_good_previous(self):
        a.publish(self.store, {"v": 1})
        a.publish(self.store, {"v": 2})
        (self.store / a.ACTIVE).write_text("garbage", encoding="utf-8")
        a.publish(self.store, {"v": 3})
        self.assertEqual(a.load(self.store), ({"v": 3}, "active"))
        self.assertEqual(a.decode((self.store / a.PREVIOUS).read_text(encoding="utf-8"))[0], {"v": 1})

    def test_an_exception_in_the_hook_becomes_a_publish_error(self):
        a.publish(self.store, {"v": 1})
        def boom(stage):
            raise OSError("disk full")
        with self.assertRaises(a.PublishError):
            a.publish(self.store, {"v": 2}, fault=boom)
        self.assertEqual(a.load(self.store), ({"v": 1}, "active"))

    def test_stray_temporaries_are_removed_by_the_next_publish(self):
        self.store.mkdir(parents=True)
        (self.store / (a.TEMP_PREFIX + "999")).write_text("x", encoding="utf-8")
        self.assertEqual(a.clean_stray_temporaries(self.store), 1)
        (self.store / (a.TEMP_PREFIX + "998")).write_text("x", encoding="utf-8")
        a.publish(self.store, {"v": 1})
        self.assertEqual(list(self.store.glob(a.TEMP_PREFIX + "*")), [])

    def test_unreadable_active_path(self):
        self.store.mkdir(parents=True)
        (self.store / a.ACTIVE).mkdir()       # a directory where the file should be
        self.assertEqual(a.load(self.store), (None, None))


if __name__ == "__main__":
    unittest.main()
