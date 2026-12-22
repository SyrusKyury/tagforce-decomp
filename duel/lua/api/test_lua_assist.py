"""Runs test_lua_assist.js: what the script editor suggests and explains."""
import shutil
import subprocess
import unittest
from pathlib import Path


@unittest.skipIf(shutil.which("node") is None, "node is not installed")
class LuaAssistTests(unittest.TestCase):
    def test_suggestions_and_help(self):
        done = subprocess.run(["node", str(Path(__file__).with_suffix(".js"))], capture_output=True, text=True)
        self.assertEqual((done.returncode, done.stdout.strip()), (0, "ok"), done.stderr[-2000:])


if __name__ == "__main__":
    unittest.main()
