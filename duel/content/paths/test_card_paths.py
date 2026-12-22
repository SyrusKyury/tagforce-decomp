import unittest

import card_paths as cp


def ok(*names, extra=()):
    return [(n, "file") for n in names] + list(extra)


class PathTextTests(unittest.TestCase):
    def test_accepted_paths(self):
        for p in ("card.toml", "effect-dragon-power.lua", "a/b", "a/b/c"):
            self.assertIsNone(cp.path_problem(p), p)

    def test_rejected_paths(self):
        bad = ["", "/etc/passwd", "C:/x", "c:x", "../x", "a/../b", "a//b", "./a", "a/", "a\\b", "a\x00b", "a\tb",
               "e\u0301.lua", "a/b/c/d", "x" * 241, "a/" + "y" * 101]
        for p in bad:
            self.assertIsNotNone(cp.path_problem(p), repr(p))
        self.assertIsNotNone(cp.path_problem(None))


class ClassifyTests(unittest.TestCase):
    def test_roles(self):
        self.assertEqual(cp.classify("card.toml"), ("card", None))
        self.assertEqual(cp.classify("effect-dragon-power.lua"), ("effect-script", "dragon-power"))
        self.assertEqual(cp.classify("summon-fusion.lua"), ("summon-script", "fusion"))
        self.assertEqual(cp.classify("artwork.png"), ("artwork", None))
        self.assertEqual(cp.classify("ai.lua"), ("ai", None))

    def test_keys_must_be_lowercase_letters_digits_hyphens_and_start_with_a_letter(self):
        for bad in ("effect-Dragon.lua", "effect-1x.lua", "effect-a_b.lua", "effect-.lua", "effect.lua", "Card.toml"):
            self.assertIsNone(cp.classify(bad), bad)


class FolderTests(unittest.TestCase):
    def test_minimal_valid_folder(self):
        e, w, roles = cp.check_folder(ok("card.toml", "effect-dragon-power.lua", "artwork.png"))
        self.assertEqual((e, w), ([], []))
        self.assertEqual(len(roles), 3)

    def test_card_toml_is_required(self):
        e, _, _ = cp.check_folder(ok("artwork.png"))
        self.assertIn("card.toml is missing", e)

    def test_traversal_and_links_are_errors(self):
        e, _, _ = cp.check_folder(ok("card.toml", "../evil.lua"))
        self.assertTrue(any("'..'" in x for x in e))
        e, _, _ = cp.check_folder(ok("card.toml", extra=[("effect-x.lua", "link")]))
        self.assertTrue(any("links" in x for x in e))

    def test_case_folded_and_normalized_duplicates_collide(self):
        e, _, _ = cp.check_folder(ok("card.toml", "artwork.png", "ARTWORK.PNG"))
        self.assertTrue(any("collides" in x for x in e))
        e, _, _ = cp.check_folder(ok("card.toml", "effect-caf\u00e9.lua", "EFFECT-CAF\u00c9.LUA"))
        self.assertTrue(any("collides" in x for x in e))

    def test_unknown_files_and_subfolders_are_warnings(self):
        e, w, _ = cp.check_folder(ok("card.toml", "notes.txt", extra=[("art", "dir")]))
        self.assertEqual(e, [])
        self.assertEqual(len(w), 2)

    def test_nested_file_is_unknown_not_a_definition_part(self):
        e, w, roles = cp.check_folder(ok("card.toml", "sub/effect-x.lua"))
        self.assertEqual(e, [])
        self.assertTrue(any("unknown file" in x for x in w))
        self.assertNotIn("sub/effect-x.lua", roles)

    def test_ambiguous_media_is_a_warning_that_drops_the_media_and_keeps_the_card(self):
        e, w, roles = cp.check_folder(ok("card.toml", "artwork.png", "artwork.jpg", "summon.mp4", "effect-x.lua"))
        self.assertEqual(e, [])
        self.assertTrue(any("more than one artwork" in x for x in w))
        self.assertNotIn("artwork.png", roles)
        self.assertNotIn("artwork.jpg", roles)
        self.assertIn("summon.mp4", roles)                    # a single clip is not ambiguous
        self.assertIn("card.toml", roles)

    def test_two_clips_of_one_kind_drop_only_that_kind(self):
        e, w, roles = cp.check_folder(ok("card.toml", "summon.mp4", "summon.webm", "attack.mp4"))
        self.assertEqual(e, [])
        self.assertTrue(any("more than one summon-clip" in x for x in w))
        self.assertEqual(sorted(roles), ["attack.mp4", "card.toml"])

    def test_size_and_count_limits(self):
        e, _, _ = cp.check_folder(ok("card.toml", "artwork.png"), sizes={"artwork.png": cp.MAX_FILE_BYTES + 1})
        self.assertTrue(any("above" in x for x in e))
        many = [("card.toml", "file")] + [(f"f{i}.txt", "file") for i in range(cp.MAX_ENTRIES)]
        e, _, _ = cp.check_folder(many)
        self.assertTrue(any("more than" in x for x in e))
        sizes = {f"effect-a{i}.lua": cp.MAX_FILE_BYTES for i in range(0)}
        e, _, _ = cp.check_folder(ok("card.toml"), sizes={"card.toml": cp.MAX_FOLDER_BYTES + 1})
        self.assertTrue(any("folder is" in x for x in e))

    def test_order_of_entries_does_not_change_the_verdict(self):
        a = ok("card.toml", "artwork.png", "ARTWORK.png")
        b = list(reversed(a))
        self.assertEqual(len(cp.check_folder(a)[0]), len(cp.check_folder(b)[0]))


if __name__ == "__main__":
    unittest.main()
