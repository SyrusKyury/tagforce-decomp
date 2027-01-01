"""The decoder of the game's music in the event editor: tools/at3_build.py and tune.js, on files of silence. What it makes of real music was compared with FFmpeg's own once, by hand (docs/events.md)."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(Path(__file__).resolve().parent), str(ROOT / "duel/release/browser-solo")]
import at3_build  # noqa: E402
import page_check  # noqa: E402

LOOK = """const fs = require("fs"), [, tune, wasm, ...songs] = process.argv; globalThis.TF_AT3 = fs.readFileSync(wasm).toString("base64"); const T = require(tune);
(async () => { const out = []; for (const f of songs) { const r = await T.decode(new Uint8Array(fs.readFileSync(f))); out.push(r && [r.left.length, r.right.length, r.loop, r.left.every((x) => x === 0)]); } console.log(JSON.stringify(out)); })();"""


class TuneTests(unittest.TestCase):
    def test_silence(self):
        with tempfile.TemporaryDirectory() as tmp:
            wasm, good, bad, short = (Path(tmp) / n for n in ("at3.wasm", "good", "bad", "short"))
            if at3_build.build(wasm) is None:
                self.skipTest("NOT RUN: clang, wasm-ld, or the sources of FFmpeg from GitHub are missing")
            good.write_bytes(page_check.tune(5))
            bad.write_bytes(b"RIFF" + bytes(100))
            short.write_bytes(page_check.tune(5)[:900])
            done = subprocess.run(["node", "-e", LOOK, str(ROOT / "duel/release/browser-solo/tune.js"), *map(str, (wasm, good, bad, short, good))], capture_output=True, text=True)
            self.assertEqual(done.returncode, 0, done.stderr)
            rows = json.loads(done.stdout)
            self.assertEqual(rows[0], [10240, 10240, [1000, 10240], True])
            self.assertIsNone(rows[1])
            self.assertEqual(rows[2][:2], [10240, 10240])              # cut off: silence after its end
            self.assertEqual(rows[3], rows[0])


if __name__ == "__main__":
    unittest.main()
