"""Extreme, the speed above the highest one of the game (docs/features/F482): the functions of the duel that read the option, the effects from start to
end, and the three option screens, all in the game's own code. gcc and ld for i386; no disc."""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import build  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"
FLAGS = ["-m32", "-mno-sse", "-O1", "-w", "-ffreestanding", "-fno-builtin", "-fno-common", "-fno-pie", "-fno-stack-protector", "-fno-asynchronous-unwind-tables", f"-I{ROOT / 'include'}"]
EFFECTS = [f"dd_fx_{n}.c" for n in "fusion summon spiral twist orb ring orbs shatter rays swirl lpicon tally counter card2d flipup ringglow lpjump coinfly toss".split()]


def program(out, test, sources, src=ROOT / "src"):
    """The test with these files of the game. Functions that nobody has do nothing and give back a big block; other names are zeros."""
    with tempfile.TemporaryDirectory() as tmp:
        objects = []
        for i, (path, std) in enumerate([*((src / s, ["-std=gnu89", "-DNON_MATCHING"]) for s in sources), (HERE / "speed" / test, ["-std=gnu99"])]):
            objects.append(f"{tmp}/{i}.o")
            build.run("gcc", *FLAGS, *std, "-c", path, "-o", objects[-1])
        build.run("ld", "-m", "elf_i386", "-r", *objects, "-o", f"{tmp}/all.o")
        missing = re.findall(r"^\s+U (\w+)$", build.run("nm", f"{tmp}/all.o").stdout, re.M)
        used = build.run("objdump", "-dr", f"{tmp}/all.o").stdout
        called = {m for m in re.findall(r"R_386_PC32\s+(\w+)", used)} | {m for m in re.findall(r"R_386_PLT32\s+(\w+)", used)}
        Path(f"{tmp}/stubs.c").write_text("extern char scratch[];\n" + "".join(f"void *{n}(void) {{ return scratch; }}\n" if n in called else f"char {n}[4096];\n" for n in missing))
        build.run("gcc", *FLAGS, "-c", f"{tmp}/stubs.c", "-o", f"{tmp}/stubs.o")
        build.run("ld", "-m", "elf_i386", f"{tmp}/all.o", f"{tmp}/stubs.o", "-o", out)
    return out


class SpeedTests(unittest.TestCase):
    def setUp(self):
        if not all(map(shutil.which, ("gcc", "ld", "nm", "objdump"))) or "elf_i386" not in build.run("ld", "-V").stdout:
            if NEEDED:
                self.fail("gcc and ld for i386 are missing")
            self.skipTest("NOT RUN: gcc and ld for i386 are missing")
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.tmp = Path(folder.name)

    def run_it(self, path, *args):
        done = subprocess.run([str(path), *args], capture_output=True, text=True, timeout=120)
        self.assertEqual(done.returncode, 0, done.stdout[-3000:] + done.stderr)
        return done.stdout

    def test_effects(self):
        out = self.run_it(program(self.tmp / "speed", "speed_test.c", [f"libduel_draw/{n}" for n in [*EFFECTS, "dd_sfx.c", "dd_ease.c", "dd_cmove.c", "dd_cutin.c", "dd_scene.c"]]), "1", "2", "3", "0")
        parts = {p[0]: dict((line.split()[0], [int(x) for x in line.split()[1:]]) for line in p[2:].splitlines()) for p in out.split("option ")[1:]}
        # those of the game, as at the revision of the design
        self.assertEqual([parts[k]["values"] for k in "123"], [[1000, 375, 1000, 1, 1], [2000, 250, 2000, 2, 2], [5000, 100, 3000, 2, 2]])
        self.assertEqual(parts["0"]["values"], [10000, 34, 6000, 4, 4])
        for name, (pictures, sounds) in ((k, v) for k, v in parts["0"].items() if k != "values"):
            with self.subTest(effect=name):
                self.assertLess(pictures, parts["3"][name][0])
                self.assertEqual(sounds, parts["3"][name][1])

    def test_moves(self):
        out = self.run_it(program(self.tmp / "moves", "moves_test.c", ["libduel_draw/dd_cmove.c", "libduel_draw/dd_select_anim.c"]), "1", "2", "3", "0")
        game, extreme = [[int(x) for x in line.split()] for line in out.splitlines()][:3], [int(x) for x in out.splitlines()[3].split()]
        # pictures of a move, those in which the duel waits, where the card is, pictures of the marking of a zone
        self.assertEqual(game, [[12, 12, 100, 20], [8, 3, 100, 14], [3, 1, 100, 12]])
        self.assertEqual(extreme, [2, 0, 100, 10])

    def test_option_screens(self):
        out = self.run_it(program(self.tmp / "menus", "menus_test.c", ["libduel_draw/dd_duel_options.c", "libtitle/t_cfg.c", "libtitle/t_cfgdraw.c", "libfield/f_pdamenu.c", "libfield/f_pdapage.c"])).splitlines()
        names = {0: "Extreme", 1: "15", 2: "16", 3: "17"}
        self.assertEqual(len(out), 2 * 3 * 4)
        for i, line in enumerate(out):
            with self.subTest(language=i // 12, screen=i // 4 % 3, saved=i % 4):
                self.assertEqual(line, f"{names[i % 4]}:{i % 4} 15:1 16:2 17:3 Extreme:0 Extreme:0 Extreme:0")


if __name__ == "__main__":
    unittest.main()
