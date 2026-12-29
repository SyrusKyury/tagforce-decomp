#!/usr/bin/env python3
"""Drives the real page in a headless Chromium through the DevTools protocol and checks the file-picker path (stdlib only).

usage: cdp_check.py            exit 0 all checks pass, 1 a check failed, 2 NOT RUN (no emcc or no Chromium: never a pass)
What it does, in a temporary directory: builds the page (build_demo.py), starts Chromium headless with a remote-debugging port, opens
the page, then
  1. selects the mode "Compiled catalog, solo", picks sample.tfcards in the file input, presses Play and compares the text shown
     with the native golden transcript (the first block of expected_catalog.txt, seed 20260101);
  2. picks a copy of the file with one changed byte: the page must show a FAILED catalog message and the status "duel failed";
  3. picks nothing (clears the input): the embedded sample must give the same text as step 1;
  4. picks a folder of cards (the page compiles it with compile_catalog.js): the text must equal the catalog duel of the compiled
     sample; with an extra broken card the others must still play and the broken one must be listed as refused;
  5. switches to Tag with the custom table: the text must start with "custom duel" and show seats 4.
Chromium comes from $CHROME, the PATH, or the Playwright cache (~/.cache/ms-playwright/chromium-*/chrome-linux64/chrome).
The WebSocket client below is the minimum the protocol needs (text frames, client masking); it is not a general client.
"""
import base64
import contextlib
import glob
import json
import os
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build_demo  # noqa: E402


def find_chrome():
    if os.environ.get("CHROME") and Path(os.environ["CHROME"]).exists():
        return os.environ["CHROME"]
    for name in ("chromium", "chromium-browser", "google-chrome", "chrome"):
        found = shutil.which(name)
        if found:
            return found
    cached = sorted(glob.glob(str(Path.home() / ".cache/ms-playwright/chromium-*/chrome-linux64/chrome")))
    return cached[-1] if cached else None


class Cdp:
    def __init__(self, ws_url):
        host, port, path = ws_url[5:].split("/", 1)[0].split(":")[0], int(ws_url.split(":")[2].split("/")[0]), "/" + ws_url.split("/", 3)[3]
        self.sock = socket.create_connection((host, port), timeout=30)
        key = base64.b64encode(os.urandom(16)).decode()
        self.sock.sendall((f"GET {path} HTTP/1.1\r\nHost: {host}:{port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                           f"Sec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n\r\n").encode())
        head = b""
        while b"\r\n\r\n" not in head:
            head += self.sock.recv(1)
        if b" 101 " not in head.split(b"\r\n")[0]:
            raise RuntimeError("websocket upgrade refused")
        self.n = 0

    def _send(self, text):
        data = text.encode()
        mask = os.urandom(4)
        n = len(data)
        header = bytes([0x81]) + (bytes([0x80 | n]) if n < 126 else bytes([0x80 | 126]) + struct.pack(">H", n) if n < 65536
                                  else bytes([0x80 | 127]) + struct.pack(">Q", n))
        self.sock.sendall(header + mask + bytes(b ^ mask[i % 4] for i, b in enumerate(data)))

    def _read(self, k):
        buf = b""
        while len(buf) < k:
            chunk = self.sock.recv(k - len(buf))
            if not chunk:
                raise RuntimeError("websocket closed")
            buf += chunk
        return buf

    def _frame(self):
        message = b""
        while True:
            b0, b1 = self._read(2)
            n = b1 & 0x7F
            if n == 126:
                n = struct.unpack(">H", self._read(2))[0]
            elif n == 127:
                n = struct.unpack(">Q", self._read(8))[0]
            payload = self._read(n)
            if b0 & 0x0F in (1, 0):
                message += payload
                if b0 & 0x80:
                    return message.decode()

    def call(self, method, **params):
        self.n += 1
        mid = self.n
        self._send(json.dumps({"id": mid, "method": method, "params": params}))
        while True:
            msg = json.loads(self._frame())
            if msg.get("id") == mid:
                if "error" in msg:
                    raise RuntimeError(f"{method}: {msg['error']}")
                return msg.get("result", {})

    def eval(self, expression):
        r = self.call("Runtime.evaluate", expression=expression, returnByValue=True, awaitPromise=True)
        return r.get("result", {}).get("value")


class BrowserMissing(Exception):
    """Chromium did not start, after several tries: the checks are NOT RUN."""


def _stop(proc):
    proc.terminate()
    try:
        proc.wait(timeout=10)
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait()


@contextlib.contextmanager
def browser(chrome, tmp, tries=3, seconds=60):
    """A headless Chromium with a profile of its own under tmp: gives the connection to its page.

    Chromium chooses the port and writes it into the profile. On a busy machine it sometimes never gets that far (seen on GitHub's runners),
    so a start that takes too long or ends by itself is tried again. Raises BrowserMissing."""
    reasons = []
    for n in range(tries):
        profile = Path(tmp) / f"profile-{n}"
        with open(Path(tmp) / f"chromium-{n}.log", "w+", encoding="utf-8", errors="replace") as log:
            proc = subprocess.Popen([chrome, "--headless=new", "--no-sandbox", "--disable-gpu", "--enable-unsafe-swiftshader", "--no-first-run", "--remote-debugging-port=0",
                                     f"--user-data-dir={profile}", "about:blank"], stdout=log, stderr=log)
            try:
                url, end = None, time.time() + seconds
                while url is None and time.time() < end and proc.poll() is None:
                    time.sleep(0.2)
                    try:
                        port = (profile / "DevToolsActivePort").read_text().split()[0]
                        pages = json.load(urllib.request.urlopen(f"http://127.0.0.1:{port}/json", timeout=5))
                        url = next(t["webSocketDebuggerUrl"] for t in pages if t["type"] == "page")
                    except (OSError, IndexError, ValueError, StopIteration):
                        pass
                if url:
                    yield Cdp(url)
                    return
                log.seek(0)
                why = f"ended with code {proc.returncode}" if proc.poll() is not None else f"not ready after {seconds} s"
                reasons.append(why + "".join(f"\n    {line}" for line in log.read().splitlines()[-5:]))
            finally:
                _stop(proc)
    raise BrowserMissing("Chromium did not start: " + "; ".join(reasons))


def wait_for(cdp, expression, seconds=30):
    end = time.time() + seconds
    while time.time() < end:
        value = cdp.eval(expression)
        if value:
            return value
        time.sleep(0.2)
    raise RuntimeError(f"timeout waiting for {expression}")


def play(cdp, mode, files, input_id="#catalogfile"):
    """Selects the mode, sets the files of the file input (a list of paths, may be empty), presses Play, returns (status, text)."""
    cdp.eval("document.getElementById('out').textContent='';document.getElementById('status').textContent='running'")
    cdp.eval(f"document.getElementById('mode').value='{mode}'")
    root = cdp.call("DOM.getDocument")["root"]["nodeId"]
    node = cdp.call("DOM.querySelector", nodeId=root, selector=input_id)["nodeId"]
    cdp.eval("document.querySelector('" + input_id + "').value = ''")       # forget the earlier choice before the new one is listed
    if files:
        cdp.call("DOM.setFileInputFiles", files=[str(f) for f in files], nodeId=node)
        wait_for(cdp, f"document.querySelector('{input_id}').files.length > 0")      # a directory is listed asynchronously
    else:
        cdp.eval("document.querySelector('" + input_id + "').value = ''")      # the same as the user clearing the choice
    cdp.eval("document.getElementById('play').click()")
    wait_for(cdp, "document.getElementById('out').textContent.length > 0")
    return cdp.eval("document.getElementById('status').textContent"), cdp.eval("document.getElementById('out').textContent")


def main():
    chrome = find_chrome()
    env = build_demo.find_env()
    if chrome is None or env is None:
        print("NOT RUN: " + ("no Chromium (set CHROME)" if chrome is None else "no emcc (set EMSDK)"))
        return 2
    golden = (HERE / "expected_catalog.txt").read_text(encoding="utf-8").replace("\r\n", "\n")
    first = golden[: golden.index("catalog duel seed 20260101", 10)]
    failures = []
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        # Chromium child processes may still write into the profile when it is removed: a leftover temporary folder is not a failure
        site = Path(tmp) / "site"
        ok, err = build_demo.build(site, env)
        if not ok:
            print("build failed:\n" + err)
            return 1
        damaged = Path(tmp) / "damaged.tfcards"
        data = bytearray((HERE / "sample.tfcards").read_bytes())
        data[len(data) // 2] ^= 0x55
        damaged.write_bytes(bytes(data))
        with browser(chrome, tmp) as cdp:
            cdp.call("Page.enable")
            cdp.call("DOM.enable")
            cdp.call("Page.navigate", url=(site / "index.html").as_uri())
            wait_for(cdp, "document.getElementById('out') && document.getElementById('out').textContent.indexOf('duel seed')>=0")
            status, text = play(cdp, "catalog2", [HERE / "sample.tfcards"])
            print("picked sample.tfcards:", status)
            if status != "duel completed" or text.strip() != first.strip():
                failures.append("a picked catalog file does not give the native transcript")
            status, text = play(cdp, "catalog2", [damaged])
            print("picked a damaged file:", status)
            if status != "duel failed" or "FAILED catalog" not in text:
                failures.append("a damaged catalog file is not reported")
            status, text2 = play(cdp, "catalog2", [])
            print("no file (embedded sample):", status)
            if status != "duel completed" or text2.strip() != first.strip():
                failures.append("the embedded sample does not give the native transcript")
            cards = HERE.parents[1] / "catalog" / "fixtures" / "cards"
            status, text = play(cdp, "folder2", [cards], "#cardsdir")
            print("picked a card folder (compiled in the page):", status)
            if status != "duel completed" or not text.startswith(first.strip()) or "compiled_here 23 cards" not in text:
                failures.append("a picked card folder does not compile in the page to the native transcript")
            broken = Path(tmp) / "cards-with-a-broken-one"
            shutil.copytree(cards, broken)
            (broken / "broken").mkdir()
            (broken / "broken" / "card.toml").write_text("id = [", encoding="utf-8")
            status, text = play(cdp, "folder2", [broken], "#cardsdir")
            print("picked a card folder with a broken card:", status)
            if status != "duel completed" or "refused broken" not in text or "compiled_here 23 cards" not in text:
                failures.append("a broken card in a picked folder is not reported, or it stops the others")
            status, text = play(cdp, "custom4", [])
            print("custom cards, Tag:", status)
            if status != "duel completed" or not text.startswith("custom duel") or "seats 4" not in text:
                failures.append("custom cards in Tag mode failed")
    print("FAILED: " + "; ".join(failures) if failures else "all browser checks passed")
    return 1 if failures else 0


def run(check, *args):
    """The exit code of a check, 2 when the browser does not start."""
    try:
        return check(*args)
    except BrowserMissing as error:
        print(f"NOT RUN: {error}")
        return 2


if __name__ == "__main__":
    sys.exit(run(main))
