"""The clips that the card editor writes and reads (clip_editor.js) are, byte for byte, those of docs/features/F458/FEATURE.md, section 5, as
tests/game-clips/player/clips.py makes them. The converting of videos needs a browser: page_check.py."""
import json
import os
import shutil
import subprocess
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE.parent / "player"))
import clips  # noqa: E402

RUN = """
const fs = require('fs'), vm = require('vm'), [patch, editor] = process.argv.slice(1);
globalThis.TFPatch = require(patch);
const TFClip = vm.runInThisContext(fs.readFileSync(editor, 'utf8') + '; TFClip');
const bytes = new Uint8Array(Buffer.from(fs.readFileSync(0, 'utf8'), 'hex')), clip = TFClip.read(bytes);
console.log(JSON.stringify({ rate: clip.rate, seconds: clip.seconds, pictures: clip.pictures.map((p) => Buffer.from(p).toString('hex')), sound: [...clip.sound],
  again: Buffer.from(TFClip.build(clip.rate, clip.pictures, clip.sound)).toString('hex'), problem: TFPatch.clipProblem(bytes) }));
"""


class ClipFormatTests(unittest.TestCase):
    def check(self, pictures, sound, rate):
        if not shutil.which("node"):
            if os.environ.get("GAME_CARDS_REQUIRED") == "1":
                self.fail("node is missing")
            self.skipTest("NOT RUN: node is missing")
        data = clips.clip(pictures, sound, rate)
        done = subprocess.run(["node", "-e", RUN, str(ROOT / "duel/content/patch-js/card_patch.js"), str(ROOT / "duel/release/browser-solo/clip_editor.js")], input=data.hex(), capture_output=True, text=True, timeout=60)
        self.assertEqual(done.returncode, 0, done.stderr)
        got = json.loads(done.stdout)
        self.assertEqual((got["rate"], got["seconds"], got["sound"], got["problem"]), (rate, len(pictures) / rate, list(sound), None))
        self.assertEqual(got["pictures"], [p.hex() for p in pictures])
        self.assertEqual(got["again"], data.hex())

    def test_with_sound_at_an_odd_address(self):
        pictures = [clips.jpeg(40), clips.jpeg(200) + b"\0", clips.jpeg(90)]
        for more in (b"", b"\0"):
            with self.subTest(more=more):
                self.check([*pictures, clips.jpeg(10) + more], [0, 1, -1, 32767, -32768], 30)

    def test_a_still_picture_without_sound(self):
        self.check([clips.jpeg(120)], [], 15)


if __name__ == "__main__":
    unittest.main()
