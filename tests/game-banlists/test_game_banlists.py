"""Banlists of the player: what the page makes of a patch, and the game's own code with those files, as a program of this computer."""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there
PC, INV, MENU = "platform/pc/banlists.c", "src/BOOT/inv.c", "src/liblimitlist/ll_menu.c"
WRONG = (("the default comes back at every start", PC, "first_choice != word(DEFAULT) && ", ""), ("a changed list is not put in again", PC, "if (word(IN_USE) == now && now != 0)", "if (0)"),
         ("a card of the player has only its own limit", INV, "host_banlist_limits[id & 0x1FFF] < copies ?", "0 ?"), ("the list in use is forgotten", INV, "memset(s->player_name, 0, HOST_BANLIST_WORDS * 2);", "memset(s->player_name, 0, sizeof s->player_name);"),
         ("limits of the old list stay", PC, "            inv_set_limit((u16)id, 3);", "            ;"), ("the lists of the player are not in the menu", MENU, "(choice >= 2 && choice - 2 < own)", "0"))


class Banlists(unittest.TestCase):
    def need(self, why):
        if why:
            if NEEDED:
                self.fail(why)
            self.skipTest("NOT RUN: " + why)

    def build(self, tmp, changed=None):
        out, objects = Path(tmp) / "lists", []
        for i, source in enumerate((PC, INV, MENU, "src/liblimitlist/ll_util.c", "tests/game-banlists/lists.c")):
            text = (ROOT / source).read_text(encoding="utf-8")
            if changed and changed[0] == source:
                self.assertEqual(text.count(changed[1]), 1, changed)
                text = text.replace(changed[1], changed[2])
            code = Path(tmp) / f"{i}.c"
            code.write_text(text, encoding="utf-8")
            game = source.startswith("src/")
            r = subprocess.run(["gcc", "-std=gnu89" if game else "-std=gnu99", "-w", *([] if game else ["-Werror=implicit-function-declaration", "-Werror=int-conversion", "-Werror=incompatible-pointer-types"]), "-fno-builtin", "-fno-pie", "-Dwcsncpy=wcsncpy16", "-DNON_MATCHING", "-iquote", ROOT / "include", f"-I{tmp}", "-c", code, "-o", f"{tmp}/{i}.o"], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)
            objects.append(f"{tmp}/{i}.o")
        r = subprocess.run(["gcc", "-no-pie", "-Wl,--unresolved-symbols=ignore-all", *objects, "-o", out], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr)
        return out

    def cases(self, program, tmp):
        for case in range(8):
            done = subprocess.run([program, tmp, str(case)], capture_output=True, text=True, timeout=60)
            if (done.returncode, done.stdout) != (0, "ok\n") or ("not a file of banlists" in done.stderr) != (case == 7):
                return f"case {case}: {done.returncode} {done.stdout} {done.stderr}"
            if case == 5:                                    # case 6 reads the save of case 3
                subprocess.run([program, tmp, "0"], check=True, capture_output=True)
                subprocess.run([program, tmp, "3"], check=True, capture_output=True)
        return ""

    def test_the_game(self):
        self.need(None if shutil.which("node") and shutil.which("gcc") and sys.platform != "win32" else "needs node and gcc")
        with tempfile.TemporaryDirectory() as tmp:
            made = subprocess.run(["node", str(HERE / "make.js"), tmp], capture_output=True, text=True)
            self.assertEqual((made.returncode, made.stdout), (0, "ok\n"), made.stderr)
            (Path(tmp) / "bad.bin").write_bytes(b"TFBX" + bytes(40))
            self.assertEqual(self.cases(self.build(tmp), tmp), "")
            for name, *change in WRONG:
                with self.subTest(name):
                    self.assertNotEqual(self.cases(self.build(tmp, change), tmp), "", "this wrong version passes")


if __name__ == "__main__":
    unittest.main()
