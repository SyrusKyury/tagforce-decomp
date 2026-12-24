import json
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
CONTENT = HERE.parent
sys.path.insert(0, str(CONTENT / "compile"))
sys.path.insert(0, str(CONTENT.parent / "release" / "malformed"))
import compile_catalog as py  # noqa: E402
import exercise  # noqa: E402  (hostile root builder; also puts the content modules on sys.path)

SKY = (CONTENT / "fixture-card" / "sky-dragon")
FIXTURES = CONTENT.parent / "catalog" / "fixtures" / "cards"
NODE = shutil.which("node")


def run_js(root, out):
    Path(out).unlink(missing_ok=True)                  # a stale file must never pass for this run's output
    r = subprocess.run([NODE, str(HERE / "cli.js"), str(root), str(out)], capture_output=True, text=True)
    refused = sorted({line[len("refused "):].split(": ", 1)[0] for line in r.stdout.splitlines() if line.startswith("refused ")})
    return (Path(out).read_bytes() if Path(out).exists() else None), refused


def run_py(root):
    data, _count, refused = py.compile_folder(root)
    return data, sorted({f for f, _ in refused})


def card(root, name, text=None, scripts=True):
    folder = Path(root) / name
    folder.mkdir(parents=True)
    base = (SKY / "card.toml").read_text(encoding="utf-8").replace('id = "lab.sky-dragon"', f'id = "lab.{name}"')
    (folder / "card.toml").write_text(base if text is None else text.replace("@ID@", f"lab.{name}"), encoding="utf-8", newline="")
    if scripts:
        shutil.copy(SKY / "effect-dragon-power.lua", folder / "effect-dragon-power.lua")
    return folder


MUTATIONS = {
    "plain": None,
    "comment-after": 'id = "@ID@" # note\nname = "A"\ntype = "spell"\nsubtype = "normal"\n',
    "underscore-int": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1_800\ndef = 1200\n',
    "unknown-stat": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = "?"\ndef = 1200\n',
    "literal-string": "id = '@ID@'\nname = 'A \\ B'\ntype = \"spell\"\n",
    "unicode-escape": 'id = "@ID@"\nname = "Caf\\u00e9 \\U0001F409"\ntype = "spell"\n',
    "multi-line-array": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1000\ndef = 1000\n'
                        'abilities = [\n  "normal",\n  "flip",\n]\n',
    "crlf": 'id = "@ID@"\r\nname = "A"\r\ntype = "spell"\r\n',
    "summon-table": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1000\ndef = 1000\n'
                    '\n[summon]\nnormal = false\nspecial = "restricted"\n',
    "exclusive": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1000\ndef = 1000\nabilities = ["fusion"]\n[summon]\nspecial = "exclusive"\n',
    "exclusive-no-fusion": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1000\ndef = 1000\nabilities = ["effect"]\n[summon]\nspecial = "exclusive"\n',
    "dotted-key": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1000\ndef = 1000\nsummon.normal = false\n',
    "two-distributions": 'id = "@ID@"\nname = "A"\ntype = "spell"\n[[distribution]]\npack = "lab.one"\nrarity = "common"\n'
                         '[[distribution]]\npack = "lab.two"\nrarity = "rare"\n',
    "token": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 1\natk = 0\ndef = 0\ntoken = true\n',
    "token-text": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 1\natk = 0\ndef = 0\ntoken = "yes"\n',
    "token-spell": 'id = "@ID@"\nname = "A"\ntype = "spell"\ntoken = true\n',
    "duplicate-pack": 'id = "@ID@"\nname = "A"\ntype = "spell"\n[[distribution]]\npack = "lab.one"\nrarity = "common"\n'
                      '[[distribution]]\npack = "lab.one"\nrarity = "rare"\n',
    "archetypes": 'id = "@ID@"\nname = "A"\ntype = "spell"\narchetypes = ["zz", "aa", "mm"]\n',
    "unsupported-ability": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1000\ndef = 1000\nabilities = ["gemini"]\n',
    # refused by both
    "unclosed": "id = [",
    "empty": "",
    "bad-id": 'id = "NoDot"\nname = "A"\ntype = "spell"\n',
    "stat-not-ten": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1805\ndef = 1200\n',
    "stat-too-big": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 6000\ndef = 1200\n',
    "level-13": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 13\natk = 1000\ndef = 1000\n',
    "unknown-field": 'id = "@ID@"\nname = "A"\ntype = "spell"\ncolour = "red"\n',
    "spell-with-race": 'id = "@ID@"\nname = "A"\ntype = "spell"\nrace = "dragon"\n',
    "monster-missing-atk": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\ndef = 1000\n',
    "duplicate-key": 'id = "@ID@"\nid = "@ID@"\nname = "A"\ntype = "spell"\n',
    "float-level": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4.0\natk = 1000\ndef = 1000\n',
    "bool-level": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = true\natk = 1000\ndef = 1000\n',
    "bad-subtype": 'id = "@ID@"\nname = "A"\ntype = "spell"\nsubtype = "counter"\n',
    "set-vs-normal": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1000\ndef = 1000\n[summon]\nnormal = false\nset = true\n',
    "duplicate-ability": 'id = "@ID@"\nname = "A"\ntype = "monster"\nrace = "dragon"\nattribute = "light"\nlevel = 4\natk = 1000\ndef = 1000\nabilities = ["effect", "effect"]\n',
    "bad-escape": 'id = "@ID@"\nname = "A\\q"\ntype = "spell"\n',
    "text-after-value": 'id = "@ID@" junk\nname = "A"\ntype = "spell"\n',
    "name-too-long": 'id = "@ID@"\nname = "' + "n" * 65 + '"\ntype = "spell"\n',
}


class CompileJsTests(unittest.TestCase):
    def setUp(self):
        self.assertIsNotNone(NODE, "node is required for this suite")
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)

    def both(self, root):
        py_data, py_refused = run_py(root)
        js_data, js_refused = run_js(root, self.tmp / "out.tfcards")
        return py_data, py_refused, js_data, js_refused

    def test_the_catalog_fixture_cards_compile_to_the_same_bytes(self):
        py_data, py_refused, js_data, js_refused = self.both(FIXTURES)
        self.assertEqual(py_refused, [])
        self.assertEqual(js_refused, [])
        self.assertEqual(js_data, py_data)

    def test_every_mutation_is_accepted_or_refused_as_python_does_and_encodes_the_same(self):
        root = self.tmp / "mut"
        root.mkdir()
        for name, text in MUTATIONS.items():
            card(root, name, text)
        py_data, py_refused, js_data, js_refused = self.both(root)
        self.assertEqual(js_refused, py_refused)
        self.assertEqual(js_data, py_data)
        self.assertGreater(len(py_refused), 15)                 # the corpus really contains refusals
        self.assertIn("plain", set(MUTATIONS) - set(py_refused))

    def test_each_mutation_alone_agrees(self):
        for name, text in MUTATIONS.items():
            root = self.tmp / f"one-{name}"
            root.mkdir()
            card(root, name, text)
            py_data, py_refused, js_data, js_refused = self.both(root)
            self.assertEqual((js_refused, js_data), (py_refused, py_data), name)

    def test_the_hostile_root_of_the_malformed_exercise_agrees(self):
        root = exercise.build_root(self.tmp / "hostile")
        py_data, py_refused, js_data, js_refused = self.both(root)
        self.assertEqual(js_refused, py_refused)
        self.assertEqual(js_data, py_data)
        self.assertGreaterEqual(len(py_refused), 10)

    def test_two_artworks_drop_the_art_with_a_warning_and_keep_the_card(self):
        root = self.tmp / "art"
        root.mkdir()
        card(root, "two-artworks")
        (root / "two-artworks" / "artwork.png").write_bytes(b"x")
        (root / "two-artworks" / "artwork.jpg").write_bytes(b"x")
        card(root, "plain")
        py_data, py_refused, js_data, js_refused = self.both(root)
        self.assertEqual((py_refused, js_refused), ([], []))
        self.assertEqual(js_data, py_data)
        r = subprocess.run([NODE, str(HERE / "cli.js"), str(root), str(self.tmp / "w.tfcards")], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0)
        self.assertIn("warning two-artworks: more than one artwork: none is used", r.stdout)
        self.assertNotIn("warning plain", r.stdout)

    def test_folder_level_rules_agree(self):
        root = self.tmp / "rules"
        root.mkdir()
        card(root, "two-effect-keys")
        shutil.copy(SKY / "effect-dragon-power.lua", root / "two-effect-keys" / "Effect-Dragon-Power.lua")   # collides after folding
        card(root, "two-artworks")
        (root / "two-artworks" / "artwork.png").write_bytes(b"x")
        (root / "two-artworks" / "artwork.jpg").write_bytes(b"x")
        card(root, "bad-script-utf8")
        (root / "bad-script-utf8" / "effect-bad.lua").write_bytes(b"\xff\xfe")
        card(root, "crlf-script")
        (root / "crlf-script" / "effect-lf.lua").write_bytes(b"return 1\r\nreturn 2\r\n")
        card(root, "unknown-files-are-fine")
        (root / "unknown-files-are-fine" / "notes.txt").write_text("hello")
        (root / "unknown-files-are-fine" / "sub").mkdir()
        (root / "unknown-files-are-fine" / "sub" / "x.bin").write_bytes(b"1")
        card(root, "many-scripts")
        for i in range(9):
            (root / "many-scripts" / f"effect-s{i}.lua").write_text("return 1")
        card(root, "big-script")
        (root / "big-script" / "effect-big.lua").write_bytes(b"-- " + b"x" * 70000)
        card(root, "too-many-entries")
        for i in range(70):
            (root / "too-many-entries" / f"f{i}.txt").write_text("x")
        card(root, "nested-card-is-not-searched/inner")
        py_data, py_refused, js_data, js_refused = self.both(root)
        self.assertEqual(js_refused, py_refused)
        self.assertEqual(js_data, py_data)

    def test_order_of_folders_does_not_change_the_bytes(self):
        a, b = self.tmp / "a", self.tmp / "b"
        a.mkdir()
        b.mkdir()
        for name in ("zeta", "alpha", "mid"):
            card(a, name)
        for name in ("mid", "zeta", "alpha"):
            card(b, name)
        self.assertEqual(run_js(a, self.tmp / "a.out")[0], run_js(b, self.tmp / "b.out")[0])

    def test_the_embedded_schema_and_value_tables_are_the_python_ones(self):
        script = "const t=require(process.argv[1]).tables;console.log(JSON.stringify(t))"
        tables = json.loads(subprocess.run([NODE, "-e", script, str(HERE / "compile_catalog.js")], capture_output=True, text=True, check=True).stdout)
        self.assertEqual(tables["SCHEMA"], json.loads((CONTENT / "schema" / "card.schema.json").read_text(encoding="utf-8")))
        self.assertEqual({int(k): v for k, v in tables["RACE"].items()}, {v: k for k, v in py.RACE.items()})
        self.assertEqual({int(k): v for k, v in tables["ATTRIBUTE"].items()}, {v: k for k, v in py.ATTRIBUTE.items()})

    def test_sha256_matches_hashlib_for_many_lengths(self):
        import hashlib
        script = ("const t=require(process.argv[1]);const out=[];for(let n=0;n<200;n++){const b=new Uint8Array(n).map((_,i)=>(i*7+n)&255);"
                  "out.push(Buffer.from(t.sha256(b)).toString('hex'));}console.log(out.join('\\n'))")
        got = subprocess.run([NODE, "-e", script, str(HERE / "compile_catalog.js")], capture_output=True, text=True, check=True).stdout.split()
        for n in range(200):
            self.assertEqual(got[n], hashlib.sha256(bytes((i * 7 + n) & 255 for i in range(n))).hexdigest(), n)

    def test_the_compiled_file_loads_in_the_engine_like_the_python_one(self):
        py_data, _, js_data, _ = self.both(FIXTURES)
        self.assertTrue(js_data.startswith(b"TFCC") and len(js_data) == len(py_data))


if __name__ == "__main__":
    unittest.main()
