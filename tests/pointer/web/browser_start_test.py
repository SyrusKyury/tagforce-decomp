#!/usr/bin/env python3
"""The start of the test browser (cdp_check.browser), with programs that stand in for a Chromium that hangs or ends by itself.

Exit code: 0 passed, 1 failed, 2 not run (no Chromium)."""
import os
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "duel/release/browser-solo"))
import cdp_check  # noqa: E402


def stand_in(folder, name, body):
    path = Path(folder) / name
    path.write_text("#!/bin/sh\n" + body)
    path.chmod(0o755)
    return str(path)


def main():
    chrome = cdp_check.find_chrome()
    if chrome is None or os.name != "posix":
        print("NOT RUN: needs Chromium on a POSIX system")
        return 2
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        with cdp_check.browser(chrome, tmp):
            pass    # the first start on a computer can take long; the tries below have a short limit
        # the first start hangs, the second ends with a message, the third is a real one
        count = Path(tmp) / "count"
        flaky = stand_in(tmp, "flaky", f'echo x >> "{count}"\ncase $(wc -l < "{count}") in\n1) exec sleep 60;;\n2) echo "no display" >&2; exit 5;;\nesac\n'
                                       f'exec "{chrome}" "$@"\n')
        with cdp_check.browser(flaky, tmp, seconds=12) as cdp:
            assert cdp.eval("1 + 1") == 2
        assert len(count.read_text().splitlines()) == 3
        dead = stand_in(tmp, "dead", 'echo "no display" >&2\nexit 5\n')
        try:
            with cdp_check.browser(dead, tmp, tries=2, seconds=12):
                raise AssertionError("a dead browser gave a connection")
        except cdp_check.BrowserMissing as error:
            assert str(error).count("ended with code 5") == 2 and "no display" in str(error), error

        def check():
            with cdp_check.browser(dead, tmp, tries=1, seconds=12):
                pass
        assert cdp_check.run(check) == 2
        # an error of the check itself is not a reason to start again
        count.write_text("x\nx\n")
        try:
            with cdp_check.browser(flaky, tmp, seconds=20):
                raise ValueError("the check")
        except ValueError:
            pass
        assert len(count.read_text().splitlines()) == 3
    print("starts again after a hang and after a crash, and gives up with the reason")
    return 0


if __name__ == "__main__":
    sys.exit(main())
