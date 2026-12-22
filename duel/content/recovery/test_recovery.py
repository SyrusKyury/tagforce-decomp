import json
import shutil
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import recovery  # noqa: F401  (puts the sibling modules on sys.path)
import atomic  # noqa: E402
import scan  # noqa: E402

FIXTURE = Path(__file__).resolve().parent.parent / "fixture-card" / "sky-dragon"


def make_card(folder, id_, name="Sky Dragon"):
    folder.mkdir(parents=True)
    text = (FIXTURE / "card.toml").read_text(encoding="utf-8").replace('id = "lab.sky-dragon"', f'id = "{id_}"').replace(
        'name = "Sky Dragon"', f'name = "{name}"')
    (folder / "card.toml").write_text(text, encoding="utf-8")
    shutil.copy(FIXTURE / "effect-dragon-power.lua", folder / "effect-dragon-power.lua")


def break_card(folder):
    (folder / "card.toml").write_bytes(b"id = [")


class SimulatedCrash(Exception):
    simulated_crash = True


class RecoveryTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.root = self.tmp / "cards"
        self.root.mkdir()
        self.store = self.tmp / "store"

    def ids(self, body, section="cards"):
        return [c["entry"]["id"] for c in body[section]]

    def codes(self, report):
        return sorted({d["code"] for d in report["diagnostics"]})

    def test_a_broken_install_keeps_every_valid_neighbor_and_shows_warnings(self):
        make_card(self.root / "good", "lab.good")
        make_card(self.root / "also", "lab.also")
        for name, data in (("bad1", b"id = ["), ("bad2", b"\xff\xfe")):
            (self.root / name).mkdir()
            (self.root / name / "card.toml").write_bytes(data)
        r = recovery.recover(self.root, self.store)
        self.assertEqual(r["status"], "OK")
        self.assertTrue(r["published"])
        body, source = atomic.load(self.store)
        self.assertEqual(source, "active")
        self.assertEqual(self.ids(body), ["lab.also", "lab.good"])
        self.assertEqual(body["rejected"], ["bad1", "bad2"])
        self.assertEqual(r["counts"]["rejected"], 2)
        self.assertIn("CARD_SCHEMA", self.codes(r))
        self.assertTrue(all(d["severity"] in ("error", "warning") for d in r["diagnostics"]))

    def test_a_collision_quarantines_both_customs_and_an_original_is_preserved(self):
        make_card(self.root / "a", "lab.twin")
        make_card(self.root / "b", "lab.twin")
        make_card(self.root / "c", "orig.one")
        make_card(self.root / "d", "lab.fine")
        r = recovery.recover(self.root, self.store, originals=["orig.one"])
        body, _ = atomic.load(self.store)
        self.assertEqual(self.ids(body), ["lab.fine"])
        self.assertEqual(sorted(q["folder"] for q in body["quarantined"]), ["a", "b", "c"])
        self.assertIn("CARD_COLLISION", self.codes(r))

    def test_a_dependency_problem_excludes_the_card_but_keeps_it_visible(self):
        make_card(self.root / "a", "lab.needs")
        make_card(self.root / "b", "lab.base")
        r = recovery.recover(self.root, self.store, requires={"lab.needs": ["lab.missing"]})
        body, _ = atomic.load(self.store)
        self.assertEqual(self.ids(body), ["lab.base"])
        self.assertEqual(self.ids(body, "excluded"), ["lab.needs"])
        self.assertIn("CARD_DEPENDENCY", self.codes(r))

    def test_a_card_whose_folder_got_damaged_is_retained_from_the_previous_catalog(self):
        make_card(self.root / "mine", "lab.mine")
        make_card(self.root / "other", "lab.other")
        recovery.recover(self.root, self.store)
        break_card(self.root / "mine")
        r = recovery.recover(self.root, self.store)
        body, _ = atomic.load(self.store)
        self.assertEqual(self.ids(body), ["lab.mine", "lab.other"])
        mine = [c for c in body["cards"] if c["entry"]["id"] == "lab.mine"][0]
        self.assertTrue(mine.get("retained"))
        self.assertEqual(r["counts"]["retained"], 1)
        self.assertTrue(any("previous version" in d["observed"] for d in r["diagnostics"]))

    def test_a_retained_card_whose_id_was_taken_is_dropped_with_a_warning(self):
        make_card(self.root / "mine", "lab.mine")
        recovery.recover(self.root, self.store)
        break_card(self.root / "mine")
        make_card(self.root / "usurper", "lab.mine")
        r = recovery.recover(self.root, self.store)
        body, _ = atomic.load(self.store)
        self.assertEqual([c["folder"] for c in body["cards"]], ["usurper"])
        self.assertTrue(any("cannot be kept" in d["observed"] for d in r["diagnostics"]))

    def test_a_scan_stopped_by_a_limit_publishes_nothing(self):
        make_card(self.root / "a", "lab.a")
        recovery.recover(self.root, self.store)
        before = (self.store / "catalog.json").read_text(encoding="utf-8")
        make_card(self.root / "b", "lab.b")
        with patch.object(scan, "MAX_DIRECTORIES", 1):
            r = recovery.recover(self.root, self.store)
        self.assertEqual(r["status"], "TRUNCATED")
        self.assertFalse(r["published"])
        self.assertEqual((self.store / "catalog.json").read_text(encoding="utf-8"), before)

    def test_a_missing_root_keeps_the_active_catalog(self):
        make_card(self.root / "a", "lab.a")
        recovery.recover(self.root, self.store)
        r = recovery.recover(self.tmp / "gone", self.store)
        self.assertEqual(r["status"], "NO_ROOT")
        self.assertEqual(self.ids(atomic.load(self.store)[0]), ["lab.a"])

    def test_an_emptied_root_does_not_wipe_the_catalog_unless_allowed(self):
        make_card(self.root / "a", "lab.a")
        recovery.recover(self.root, self.store)
        shutil.rmtree(self.root / "a")
        r = recovery.recover(self.root, self.store)
        self.assertEqual(r["status"], "EMPTY_ROOT_KEPT")
        self.assertEqual(self.ids(atomic.load(self.store)[0]), ["lab.a"])
        r = recovery.recover(self.root, self.store, allow_empty=True)
        self.assertEqual(r["status"], "OK")
        self.assertEqual(atomic.load(self.store)[0]["cards"], [])

    def test_an_interrupted_publish_leaves_the_previous_catalog_and_a_retry_succeeds(self):
        make_card(self.root / "a", "lab.a")
        recovery.recover(self.root, self.store)
        make_card(self.root / "b", "lab.b")

        def crash(stage):
            if stage == "validated":
                raise SimulatedCrash()
        with self.assertRaises(SimulatedCrash):
            recovery.recover(self.root, self.store, fault=crash)
        self.assertEqual(self.ids(atomic.load(self.store)[0]), ["lab.a"])
        r = recovery.recover(self.root, self.store)
        self.assertEqual(r["status"], "OK")
        self.assertEqual(self.ids(atomic.load(self.store)[0]), ["lab.a", "lab.b"])

    def test_a_failed_publish_is_reported_and_the_active_catalog_is_unchanged(self):
        make_card(self.root / "a", "lab.a")
        recovery.recover(self.root, self.store)
        make_card(self.root / "b", "lab.b")

        def fail(stage):
            if stage == "written":
                raise OSError("disk full")
        r = recovery.recover(self.root, self.store, fault=fail)
        self.assertEqual(r["status"], "PUBLISH_FAILED")
        self.assertFalse(r["published"])
        self.assertEqual(self.ids(atomic.load(self.store)[0]), ["lab.a"])
        self.assertIn("not published", " ".join(d["observed"] for d in r["diagnostics"]))

    def test_the_same_cards_in_another_creation_order_give_the_same_catalog(self):
        names = [("z", "lab.z"), ("a", "lab.a"), ("m", "lab.m")]
        other = self.tmp / "cards2"
        other.mkdir()
        for n, i in names:
            make_card(self.root / n, i)
        for n, i in reversed(names):
            make_card(other / n, i)
        recovery.recover(self.root, self.tmp / "s1")
        recovery.recover(other, self.tmp / "s2")
        a = (self.tmp / "s1" / "catalog.json").read_text(encoding="utf-8")
        b = (self.tmp / "s2" / "catalog.json").read_text(encoding="utf-8")
        self.assertEqual(a, b)

    def test_repeated_identical_damage_is_one_diagnostic_with_a_count(self):
        make_card(self.root / "good", "lab.good")
        (self.root / "bad").mkdir()
        (self.root / "bad" / "card.toml").write_bytes(b"id = [")
        r1 = recovery.recover(self.root, self.store)
        self.assertEqual(len([d for d in r1["diagnostics"] if d["file"] == "bad"]), 1)

    def test_private_state_is_redacted_in_the_visible_warnings(self):
        make_card(self.root / "good", "lab.good")
        real = scan.discover

        def spy(root):
            res = real(root)
            res["rejected"].append(("odd", [recovery.diagnostic.make("CARD_SCHEMA", definition="x", file="odd",
                                                                       observed="bad hand=[1,2,3] seed=99", expected="valid", fix="fix")]))
            return res
        with patch.object(scan, "discover", spy):
            r = recovery.recover(self.root, self.store)
        text = json.dumps(r["diagnostics"])
        self.assertNotIn("[1,2,3]", text)
        self.assertNotIn("99", text)
        self.assertIn("<hidden>", text)


if __name__ == "__main__":
    unittest.main()
