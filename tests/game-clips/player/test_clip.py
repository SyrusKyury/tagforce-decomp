"""platform/pc/clip.c with the address and undefined behavior sanitizers, on videos made here. No game data. (T01 to T03 of F458)"""
import os
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

import clips

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there
GRAYS = [clips.jpeg(v) for v in range(20, 120, 5)]           # 20 pictures; 20 is 0x141414
SUMMON, ATTACK, ACTIVATE, FIELD, EFFECT = range(5)
WRONG = {  # wrong versions, and the test that must see each
    "an end past the file": ("next > size || ", "", "test_t01_every_number_is_checked"),
    "a picture without its beginning": (" || data[at] != 0xFF || data[at + 1] != 0xD8", "", "test_t01_every_number_is_checked"),
    "a sound of another length": ("if (size - at != 2 * samples)", "if (0)", "test_t01_every_number_is_checked"),
    "a picture of any size": (" || w != CLIP_W || h != CLIP_H", "", "test_t01_pictures"),
    "the card before the effect": ("return i < 0 && moment == HOST_CLIP_EFFECT ?", "return moment == HOST_CLIP_EFFECT && find(slot, HOST_CLIP_ACTIVATE, 0) >= 0 ?", "test_t02_which_video"),
    "time counted in pictures": ("(sceDisplayGetVcount() - start) * clip.rate / 60", "shown + 1", "test_t03_time"),
    "a held button skips": ("pad[1] & ~held", "pad[1]", "test_t03_buttons"),
    "sound at another speed": ("host_speed() == 1 && ", "", "test_t03_sound"),
    "memory kept": ("    if (data != 0)\n        __libc_free(data);\n    return result;", "    return result;", "test_t03_time"),
}


class ClipTests(unittest.TestCase):
    source, strict = ROOT / "platform/pc/clip.c", "-Werror"

    @classmethod
    def setUpClass(cls):
        if not shutil.which("gcc"):
            if NEEDED:
                raise AssertionError("gcc is missing")
            raise unittest.SkipTest("NOT RUN: gcc is missing")
        cls.folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.folder.cleanup)
        cls.program, cls.file = Path(cls.folder.name) / "clip", Path(cls.folder.name) / "clips.bin"
        subprocess.run(["gcc", "-std=gnu11", "-g", "-O1", "-Wall", "-Wextra", cls.strict, "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                        "-fno-sanitize=signed-integer-overflow",                # stb_image adds without looking when a picture is damaged
                        "-iquote", str(ROOT / "include"),
                        "-iquote", str(ROOT / "platform/pc"), str(cls.source), str(HERE / "clip_test.c"), "-o", str(cls.program)], check=True)

    def run_it(self, *args, videos=None, code=0):
        if videos is not None:
            self.file.write_bytes(videos if isinstance(videos, bytes) else clips.shelf(videos))
        done = subprocess.run([str(self.program), *map(str, args)], capture_output=True, text=True, timeout=120, env={"TAGFORCE_CLIPS": str(self.file)})
        self.assertEqual(done.returncode, code, done.stdout[-500:] + done.stderr[-3000:])
        return done.stdout, done.stderr

    def check(self, *videos):
        self.file.write_bytes(b"".join(struct.pack("<I", len(v)) + v for v in videos))
        return self.run_it("check", self.file)[0].splitlines()

    def play(self, number, *args):
        out, err = self.run_it("play", number, *args)
        steps, end = out.split("| ")
        return [tuple(s.split(":")) for s in steps.split()], end.strip(), err

    def test_t01_every_number_is_checked(self):
        good = clips.clip(GRAYS[:3], [5] * 40)
        head = 16 + 4 * 4
        self.assertEqual(self.check(good, clips.clip(GRAYS[:1]), clips.clip(GRAYS[:15], rate=15)), ["1 1 1 1", "1 1", "1" + " 1" * 15])
        changed = [good[:i] + bytes([good[i] ^ bit]) + good[i + 1:] for i in range(head) for bit in (1, 0x80)]
        self.assertEqual(set(self.check(*changed)), {"0"})
        cut = [good[:n] for n in (*range(0, head + 6), len(good) - 81, len(good) - 80, len(good) - 1)] + [good + b"\0"]
        self.assertEqual(set(self.check(*cut)), {"0"})
        self.assertEqual(self.check(good[:head] + b"\0" + good[head + 1:], clips.clip(GRAYS[:2], version=2), clips.clip(GRAYS[:2], rate=60), clips.clip([])), ["0"] * 4)
        self.assertEqual(self.check(clips.clip(GRAYS[:1] * 150, [1] * 110250), clips.clip(GRAYS[:1] * 151), clips.clip(GRAYS[:1] * 76, rate=15), clips.clip(GRAYS[:1], [1] * 110251)),
                         ["1" + " 1" * 150, "0", "0", "0"])

    def test_t01_pictures(self):
        bad = [clips.jpeg(50, width=481), clips.jpeg(50, height=16), clips.jpeg(50, width=8, height=8), clips.jpeg(50, width=16000, height=16), GRAYS[0][:20], b"\xff\xd8\xff\xd9", b"\xff\xd8" + bytes(200)]
        self.assertEqual(self.check(clips.clip([GRAYS[0], *bad, GRAYS[1]])), ["1 1" + " 0" * len(bad) + " 1"])
        # every byte of the tables of a picture: any answer, no crash
        p = GRAYS[3]
        self.check(clips.clip([p[:i] + bytes([p[i] ^ 0xFF]) + p[i + 1:] for i in range(2, 150)]))

    def test_t02_which_video(self):
        v = clips.clip(GRAYS[:1])
        shelf = [(3, SUMMON, 0, v), (3, ATTACK, 0, v), (3, ACTIVATE, 0, v), (3, EFFECT, 1, v), (4, EFFECT, 0, v), (5, FIELD, 0, v)]
        asked = [(5003, SUMMON, 0), (5003, ATTACK, 0), (5003, ACTIVATE, 0), (5003, EFFECT, 1), (5003, EFFECT, 0), (5004, EFFECT, 0), (5004, EFFECT, 1), (5004, SUMMON, 0), (5005, FIELD, 0), (4010, SUMMON, 0), (5006, SUMMON, 0)]
        self.assertEqual(self.run_it("find", *[x for a in asked for x in a], videos=shelf)[0].split(), "0 1 2 3 2 4 -1 -1 5 -1 -1".split())

    def test_t02_characters(self):
        v = clips.clip(GRAYS[:1])
        self.run_it("find", videos=[(0x8000 + 47, 6, 0, v), (0x8000 + 47, 8, 0, v), (0x8000 + 48, 6, 0, v), (47, SUMMON, 0, v)])
        self.assertEqual(self.run_it("character", 47, 6, 47, 1, 48, 6, 48, 1, 50, 6)[0].split(), "0 1 2 -1 -1".split())
        self.run_it("find", videos=[(0x8000 + 47, 6, 0, clips.clip([b"\xff\xd8\xff\xd9"]))])
        self.assertEqual(self.play(0)[2], "clip: character 47, scene 6: a picture cannot be read\n")

    def test_t02_wrong_files(self):
        v = clips.clip(GRAYS[:1])
        good = clips.shelf([(0, SUMMON, 0, v)])
        for data, why in ((b"", "not a file of videos"), (b"XXXX" + good[4:], "not a file of videos"), (clips.shelf([(0, 0, 0, v)], version=2), "another version"),
                          (clips.shelf([(0, 0, 0, v)], count=1 << 20), "too many"), (clips.shelf([], count=3), "cannot be read")):
            out, err = self.run_it("find", 5000, 0, 0, videos=data)
            self.assertEqual(out, "-1 ")
            self.assertIn(why, err)
        self.file.unlink()
        self.assertEqual(self.run_it("find", 5000, 0, 0), ("-1 ", ""))
        for wrong in (good[:20] + struct.pack("<I", 1 << 31) + good[24:], good[:20] + struct.pack("<I", 9999999) + good[24:], good[:24] + struct.pack("<I", 0xFFFFFFFF) + good[28:],
                      good[:24] + struct.pack("<I", len(v) - 1) + good[28:], good[:40]):
            self.run_it("find", videos=wrong)
            self.assertEqual(self.play(0), ([], "-1 at 1000, 0 pictures, 0 blocks of sound 0 untouched", "clip: card 5000 summon: cannot be read\n"))

    def test_t03_time(self):
        self.run_it("find", videos=[(0, SUMMON, 0, clips.clip(GRAYS)), (1, ATTACK, 0, clips.clip(GRAYS, rate=15))])
        steps, end, err = self.play(0)
        self.assertEqual(steps, [(str(1000 + t), f"{20 + 5 * (t // 2):02x}" * 3) for t in range(40)])
        self.assertEqual((end, err), ("1 at 1040, 20 pictures, 0 blocks of sound 0 clean", ""))
        self.assertEqual(self.play(1)[1], "1 at 1080, 20 pictures, 0 blocks of sound 0 clean")
        self.assertEqual(self.play(0, "speed=4")[1], "1 at 1040, 10 pictures, 0 blocks of sound 0 clean")
        steps, end, err = self.play(0, "slow=9")                                # ten vertical blanks for a picture: four of them, in the same time
        self.assertEqual([s[1][:2] for s in steps], [f"{20 + 5 * n:02x}" for n in (0, 5, 10, 15)])
        self.assertEqual(end, "1 at 1040, 4 pictures, 0 blocks of sound 0 clean")
        self.assertEqual(self.play(7)[1].split(" at")[0], "-1")

    def test_t03_buttons(self):
        self.run_it("find", videos=[(0, SUMMON, 0, clips.clip(GRAYS, [2] * 5000))])
        self.assertEqual(self.play(0, "press=7")[1], "0 at 8, 4 pictures, 0 blocks of sound 0 clean")
        self.assertEqual(self.play(0, "held=99")[1].split(",")[0], "1 at 40")                 # down since before
        self.assertEqual(self.play(0, "held=99", "press=11")[1].split(",")[0], "0 at 12")     # another one

    def test_t03_sound(self):
        self.run_it("find", videos=[(0, SUMMON, 0, clips.clip(GRAYS, [2] * 5000))])
        self.assertEqual(self.play(0)[1], "1 at 1040, 20 pictures, 10 blocks of sound 20000 clean")
        for quiet in ("speed=2", "muted=1"):
            self.assertIn(" 0 blocks of sound", self.play(0, quiet)[1])

    def test_t03_failures(self):
        self.run_it("find", videos=[(0, ATTACK, 0, clips.clip([*GRAYS[:3], b"\xff\xd8\xff\xd9", GRAYS[4]], [2] * 5000))])
        steps, end, err = self.play(0)
        self.assertEqual((len(steps), end[:7], end[-5:], err), (6, "-1 at 1", "clean", "clip: card 5000 attack: a picture cannot be read\n"))
        for n in range(6):
            self.assertRegex(self.play(0, f"memory={n}")[1], "^-1 .*(clean|untouched)$")

    def test_wrong_versions_are_seen(self):
        if type(self).source != ClipTests.source:
            self.skipTest("a wrong version itself")
        text = self.source.read_text(encoding="utf-8").replace('"../../third_party', f'"{ROOT}/third_party')
        for name, (old, new, test) in WRONG.items():
            with self.subTest(name), tempfile.TemporaryDirectory() as tmp:
                self.assertEqual(text.count(old), 1)
                (Path(tmp) / "clip.c").write_text(text.replace(old, new), encoding="utf-8")
                result = unittest.TestResult()
                unittest.TestSuite([type("Wrong", (ClipTests,), {"source": Path(tmp) / "clip.c", "strict": "-w"})(test)]).run(result)
                self.assertTrue(result.failures and not result.errors, f"not seen by {test}: {result.errors}")


if __name__ == "__main__":
    unittest.main()
