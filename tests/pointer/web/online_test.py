#!/usr/bin/env python3
"""Two game pages (platform/web) in one headless Chromium find each other and pass messages (ui/lib/link.js, ui/features/44-online.js). The game is a stand-in
that writes down what comes, and the service that lets them meet is a small one here that speaks as a PeerJS server does.

usage: online_test.py [--shots DIR]      exit 0 all checks pass, 1 a check failed, 2 NOT RUN (no Chromium: set CHROME)"""
import base64
import functools
import hashlib
import http.server
import json
import socket
import socketserver
import sys
import tempfile
import threading
import time
from pathlib import Path
from urllib.parse import parse_qs, urlparse

import page_test
from page_test import Failed, cdp_check

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools"))
import meet  # noqa: E402

GAME = """(cards) => {
  const memory = new Uint8Array(4096), out = [];
  window.GC = { sameAs: async (b) => { const [cards, numbers] = new TextDecoder().decode(b).split('/'); if (cards === 'broken') throw new Error('broken'); return { cards, numbers: numbers || '', list: [['x.' + cards, 'Card ' + cards, '1'], ['x.both', 'Both', cards]] }; } };       // this page is without ui/lib/game_cards.js
  window.got = []; window.links = []; window.wanted = 0; window.gone = 0;
  window.Module = { HEAPU8: memory, _web_set_pad: () => {}, _web_link_ready: () => 100, _web_frames: () => (window.stopped ? 5 : performance.now() | 0), _web_link_duel: () => window.duel || 0, _web_link_wanted: () => wanted, _web_link_cancel: () => { gone++; wanted = 0; },
    _web_link_put: (n) => { got.push(Array.from(memory.slice(100, 100 + n))); }, _web_link_set: (me) => { links.push(me); if (me) { wanted = 0; } },
    _web_link_next: () => { const m = out.shift(); if (!m) return 0; memory.set(m, 100); return m.length; },
    FS: { analyzePath: () => ({ exists: !!cards }), readFile: () => new TextEncoder().encode(cards) } };
  window.sendOut = (m) => { out.push(m); Module.linkOut(); };
  $('drop').hidden = true; TF.runtimeUp = true; setPhase('running'); TF.emit('running');
}"""


class Meeting(socketserver.StreamRequestHandler):
    """The few words of a PeerJS server: OPEN, ID-TAKEN, EXPIRE, and messages from one name to another."""
    names, lock, heard, tokens, kept = {}, threading.Lock(), [], {}, {}
    home = False                                          # whether the server of the pages passes messages on itself (tools/meet.py)
    drops = []                                            # who is thrown out when he sends the next message of a kind: [(kind, before or after it is passed on)]

    def say(self, message):
        data = json.dumps(message).encode()
        head = bytes([0x81, len(data)]) if len(data) < 126 else bytes([0x81, 126]) + len(data).to_bytes(2, "big")
        self.wfile.write(head + data)
        self.wfile.flush()

    def handle(self):
        path, key = self.rfile.readline().decode().split()[1], ""
        while (line := self.rfile.readline().strip()):
            if line.lower().startswith(b"sec-websocket-key:"):
                key = line.split(b":", 1)[1].strip().decode()
        accept = base64.b64encode(hashlib.sha1((key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()).decode()
        self.wfile.write(f"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: {accept}\r\n\r\n".encode())
        name, token = (parse_qs(urlparse(path).query)[k][0] for k in ("id", "token"))
        with self.lock:
            taken = name in self.names and self.tokens[name] != token
            if not taken:
                self.names[name], self.tokens[name] = self, token
        self.say({"type": "ID-TAKEN" if taken else "OPEN"})
        for m in [] if taken else self.kept.pop(name, []):
            self.say(m)
        try:
            while not taken and (head := self.rfile.read(2)) and len(head) == 2 and head[0] & 15 != 8:
                size = head[1] & 127
                size = int.from_bytes(self.rfile.read({126: 2, 127: 8}[size]), "big") if size > 125 else size
                mask, data = self.rfile.read(4), self.rfile.read(size)
                m = json.loads(bytes(b ^ mask[i % 4] for i, b in enumerate(data)))
                if "dst" in m:
                    drop = next((d for d in self.drops if d[0] == m["type"]), None)
                    if drop:
                        self.drops.remove(drop)
                        if drop[1] == "before":
                            break
                        with self.lock:                   # gone before the answer: it is kept for him
                            self.names.pop(name, None)
                    self.heard.append(m["type"])
                    other = self.names.get(m["dst"])
                    if other:
                        other.say({**m, "src": name})
                        if drop:
                            break
                    elif m["dst"] in self.tokens and m["type"] == "ANSWER":
                        self.kept.setdefault(m["dst"], []).append({**m, "src": name})
                    else:
                        self.say({"type": "EXPIRE", "src": m["dst"], "dst": name})
        except (OSError, ValueError):
            pass
        with self.lock:
            if self.names.get(name) is self:
                del self.names[name]


def checks(cdp, url, meeting, shots):
    wait = lambda what: cdp_check.wait_for(cdp, what, 20)  # noqa: E731
    page = page_test.Page(cdp, url)
    expect = page.expect

    def pages(one="", two=""):
        cdp.call("Page.navigate", url="about:blank")
        wait("location.href === 'about:blank'")
        cdp.call("Page.navigate", url=url.replace("index.html", "two.html"))
        wait("window.frames.length === 2 && [0, 1].every((i) => { const w = frames[i]; return w.TF && w.eval(\"typeof TFLink !== 'undefined' && TF.features.some((f) => f.id === 'online')\"); })")
        for i, cards in enumerate((one, two)):
            run(i, f"localStorage.clear(); TFLink.SERVER = {json.dumps(meeting)}; TFLink.ICE = []; window.lines = []; RTCPeerConnection = class extends RTCPeerConnection {{ constructor(...a) {{ super(...a); lines.push(this); }} }}; ({GAME})({json.dumps(cards)})")

    def run(i, code):
        return cdp.eval(f"frames[{i}].eval({json.dumps(code)})")

    def until(i, code):
        wait(f"frames[{i}].eval({json.dumps(code)})")

    def push(i, words, among="button"):
        run(i, f"[...document.querySelectorAll('.room {among}')].find((b) => b.textContent === {json.dumps(words)}).click()")

    said = lambda i: run(i, "(document.querySelector('.room-said') || {}).textContent")  # noqa: E731

    def join(code):
        run(1, f"(() => {{ document.querySelector('.room-in').value = {json.dumps(code)}; document.querySelector('.room-join').requestSubmit(); }})()")

    # ---- a room and its code
    pages("same", "same")
    run(0, "wanted = 1; 0")
    until(0, "!!document.querySelector('dialog.room[open]')")                        # the game looks for somebody: the window comes by itself
    push(0, "Create a room")
    until(0, "!!document.querySelector('.room-code')")
    code = run(0, "document.querySelector('.room-code').textContent")
    expect("a code of five", len(code), 5)
    if shots:
        cdp.call("Emulation.setDeviceMetricsOverride", width=1200, height=1400, deviceScaleFactor=2, mobile=False)
        (shots / "room.png").write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
    run(1, "TF.features.find((f) => f.id === 'online').run()")
    join("ab")
    until(1, "document.querySelector('.room-said').textContent.includes('5 letters')")
    join("22222")
    until(1, "document.querySelector('.room-said').textContent.includes('no room')")
    if shots:
        (shots / "join.png").write_bytes(base64.b64decode(cdp.call("Page.captureScreenshot", format="png")["data"]))
    join(f" {code[:2].lower()}-{code[2:].lower()} ")
    for i in (0, 1):
        until(i, "links.length === 1")
    expect("who is who", [run(0, "links[0]"), run(1, "links[0]")], [1, 2])
    expect("the service hears two messages for a room", Meeting.heard[-2:], ["OFFER", "ANSWER"])
    run(0, "for (let i = 0; i < 300; i++) sendOut([i & 255, i >> 8, 7]); 0")
    until(1, "got.length === 300")
    expect("all of them, whole and in their order", run(1, "got.every((m, i) => m.length === 3 && m[0] + 256 * m[1] === i)"), True)
    run(1, "sendOut(new Array(1024).fill(9)); 0")
    until(0, "got.length === 1 && got[0].length === 1024")
    # ---- the line breaks in the middle of a duel, and nothing is missing after it
    for i in (0, 1):
        run(i, "TFLink.SILENCE = 2500; got.length = 0; 0")
        run(i, "(() => { const b = [...document.querySelectorAll('.room button')].find((x) => x.textContent === 'Close'); if (b) { b.click(); } })()")
    run(0, "for (let i = 0; i < 40; i++) sendOut([i, 1]); lines.forEach((p) => p.close()); for (let i = 40; i < 80; i++) sendOut([i, 1]); 0")
    run(1, "for (let i = 0; i < 50; i++) sendOut([i, 2]); 0")
    until(0, "!!document.querySelector('.online-bar') && document.querySelector('.online-bar').textContent.includes('was lost')")
    for i, n in ((1, 80), (0, 50)):
        until(i, f"got.length === {n} && !document.querySelector('.online-bar')")
        expect("all of them once, in their order", run(i, "got.every((m, k) => m[0] === k)"), True)
    expect("the game has noticed nothing", [run(0, "links.length"), run(1, "links.length")], [1, 1])

    # ---- a game that does not run, and a duel in which nobody is asked
    run(1, "stopped = 1; duel = 1; 0")
    until(0, "!!document.querySelector('.online-bar') && document.querySelector('.online-bar').textContent === 'The other player has the game paused.'")
    run(1, "stopped = 0; 0")
    until(0, "!document.querySelector('.online-bar')")
    run(0, "duel = 1; Date.now = ((real) => () => real() + (window.later || 0))(Date.now); 0")
    cdp_check.time.sleep(2.5)
    expect("nothing is said at once", run(0, "!!document.querySelector('.online-bar')"), False)
    run(0, "later = 61000; TFLink.SILENCE = 1e9; 0")
    until(0, "!!document.querySelector('.online-bar') && document.querySelector('.online-bar').textContent.includes('stands still') && document.querySelectorAll('.online-bar button').length === 2")
    run(0, "document.querySelector('.online-bar button').click()")
    until(0, "!document.querySelector('.online-bar')")
    run(1, "duel = 2; 0")
    cdp_check.time.sleep(2)
    run(0, "later = 200000; 0")
    cdp_check.time.sleep(2)
    expect("a player who thinks is no duel that stands still", run(0, "!!document.querySelector('.online-bar')"), False)
    run(1, "TF.features.find((f) => f.id === 'online').run()")
    push(1, "Disconnect")
    for i in (0, 1):
        until(i, "links.length === 2 && links[1] === 0")
    run(0, "TF.features.find((f) => f.id === 'online').run()")
    expect("the other one is told", said(0), "The other player left.")

    # ---- cards that are not the same, and none
    for one, two, words in (("a", "b", "Only you have: Card a. Only the other player has: Card b. Not the same version of: Both. "), ("", "b", "you have none"), ("a", "", "the other player has none"), ("a/1", "a/2", "number them differently"), ("broken", "broken", "cannot be read")):
        pages(one, two)
        for i in (0, 1):
            run(i, "TF.features.find((f) => f.id === 'online').run()")
        push(0, "Create a room")
        until(0, "!!document.querySelector('.room-code')")
        join(run(0, "document.querySelector('.room-code').textContent"))
        until(0, f"document.querySelector('.room-said').textContent.includes({json.dumps(words)})")
        expect(f"cards {one!r} and {two!r}", (words in said(0), run(0, "links.length"), run(1, "links.length")), (True, 0, 0))

    # ---- without the service
    pages()
    for i in (0, 1):
        run(i, "TFLink.SERVER = 'ws://127.0.0.1:9/x?'; TF.features.find((f) => f.id === 'online').run()")
    push(0, "Create a room")
    until(0, "document.querySelector('.room-said').textContent.includes('cannot be reached')")
    push(0, "I begin")
    until(0, "!!document.querySelector('.room textarea[readonly]')")
    run(1, f"document.querySelector('.room textarea').value = {json.dumps(run(0, 'document.querySelector(chr).value'.replace('chr', repr('.room textarea[readonly]')))[:-30])}")
    push(1, "Answer his text")
    until(1, "document.querySelector('.room-said').textContent.includes('not complete')")
    first = run(0, "document.querySelector('.room textarea[readonly]').value")
    run(1, f"document.querySelector('.room textarea').value = {json.dumps(first)}")
    push(1, "Answer his text")
    until(1, "!!document.querySelector('.room textarea[readonly]')")
    back = run(1, "document.querySelector('.room textarea[readonly]').value")
    run(0, f"document.querySelector('.room textarea:not([readonly])').value = {json.dumps(back)}")
    push(0, "Connect")
    for i in (0, 1):
        until(i, "links.length === 1")

    # ---- the player goes back: the game stops waiting
    pages()
    run(0, "wanted = 1; 0")
    until(0, "!!document.querySelector('dialog.room[open]')")
    push(0, "Back to the game")
    until(0, "gone === 1 && !document.querySelector('dialog.room')")


def drops(cdp, url, meeting):
    """The service closes a line in the middle: the room keeps its code, and both meet all the same."""
    wait = lambda what: cdp_check.wait_for(cdp, what, 20)  # noqa: E731
    page = page_test.Page(cdp, url)
    run = lambda i, code: cdp.eval(f"frames[{i}].eval({json.dumps(code)})")  # noqa: E731
    for what in ([("OFFER", "before")], [("OFFER", "after")], [("ANSWER", "before")], [("OFFER", "before"), ("OFFER", "before"), ("ANSWER", "before")]):
        Meeting.drops[:] = what
        cdp.call("Page.navigate", url="about:blank")
        wait("location.href === 'about:blank'")
        cdp.call("Page.navigate", url=url.replace("index.html", "two.html"))
        wait("window.frames.length === 2 && [0, 1].every((i) => { const w = frames[i]; return w.TF && w.eval(\"typeof TFLink !== 'undefined'\"); })")
        for i in (0, 1):
            run(i, f"TFLink.SERVER = {json.dumps(meeting)}; TFLink.ICE = []; TFLink.PAUSE = 100; window.said = []; window.told = []; window.l = TFLink.create({{ hello: {{ v: 1 }}, onmessage: () => {{}}, onstate: (s, w) => said.push(s + ' ' + w) }}); l.onlog = (w) => told.push(w); 0")
        run(0, "l.host().then((c) => { window.code = c; }); 0")
        wait("!!frames[0].eval('window.code')")
        run(1, f"l.join({json.dumps(run(0, 'code'))}).catch(() => {{}}); 0")
        try:
            wait("[0, 1].every((i) => frames[i].eval('l.state') === 'open')")
            met = True
        except RuntimeError:
            met = False
        page.expect(f"they meet though the service closes the line: {what}", (met, Meeting.drops), (True, []))
        page.expect("the console says so", "trying again" in run(0, "told.join()") + run(1, "told.join()"), True)
    # who waits alone and is dropped keeps his room
    run(0, "TFLink.TRIES = 2; l.close(); window.l = TFLink.create({ hello: {}, onmessage: () => {}, onstate: (s, w) => said.push(s + ' ' + w) }); window.code = ''; l.host().then((c) => { window.code = c; }); 0")
    wait("!!frames[0].eval('window.code')")
    code = run(0, "code")
    old = Meeting.names["tagforce-gx-" + code]
    old.connection.shutdown(2)
    cdp_check.wait_for(cdp, "true", 5)
    for _ in range(100):
        if Meeting.names.get("tagforce-gx-" + code) not in (None, old):
            break
        time.sleep(0.05)
    page.expect("a room is there again under its code", (Meeting.names.get("tagforce-gx-" + code) not in (None, old), run(0, "l.state")), (True, "waiting"))
    # a service that does not come back
    run(0, "TFLink.SERVER = 'ws://127.0.0.1:9/peerjs?key=peerjs'; 0")
    Meeting.names["tagforce-gx-" + code].connection.shutdown(2)
    wait("frames[0].eval('l.state') === 'closed'")
    page.expect("and what to do when it never comes back", "Without a code" in run(0, "said.pop()"), True)


def at_home(cdp, url, meeting):
    """Both pages come from one server, and that passes the messages on: no service, and no way between the computers."""
    wait = lambda what: cdp_check.wait_for(cdp, what, 20)  # noqa: E731
    page = page_test.Page(cdp, url)
    run = lambda i, code: cdp.eval(f"frames[{i}].eval({json.dumps(code)})")  # noqa: E731

    def pages(service, direct):
        cdp.call("Page.navigate", url="about:blank")
        wait("location.href === 'about:blank'")
        cdp.call("Page.navigate", url=url.replace("index.html", "two.html"))
        wait("window.frames.length === 2 && [0, 1].every((i) => { const w = frames[i]; return w.TF && w.eval(\"typeof TFLink !== 'undefined'\"); })")
        for i in (0, 1):
            run(i, ("" if direct else "RTCPeerConnection = class { constructor() { throw new Error('no direct way'); } }; ") + f"TFLink.SERVER = {json.dumps(service)}; TFLink.ICE = []; TFLink.PAUSE = 50; window.make = (v) => {{ window.said = []; window.told = []; window.got = [];"
                "window.l = TFLink.create({ hello: { v }, onmessage: (b) => got.push(b[0]), onstate: (s, w) => said.push(s + ' ' + w) }); l.onlog = (w) => told.push(w); }; make(1); 0")

    def host():
        run(0, "window.code = ''; l.host().then((c) => { window.code = c; }); 0")
        wait("!!frames[0].eval('window.code')")
        return run(0, "code")
    both = lambda state: wait(f"[0, 1].every((i) => frames[i].eval('l.state') === {json.dumps(state)})")  # noqa: E731
    none = "ws://127.0.0.1:9/peerjs?key=peerjs"
    pages(none, False)
    code = host()
    page.expect("a room without the service", run(0, "l.state"), "waiting")
    run(1, f"l.join({json.dumps(code)}).catch(() => {{}}); 0")
    both("open")
    run(0, "for (let i = 0; i < 200; i++) l.send(new Uint8Array([i])); l.send(new Uint8Array(1000).fill(7)); 0")
    run(1, "for (let i = 0; i < 50; i++) l.send(new Uint8Array([i])); 0")
    wait("frames[1].eval('got.length') === 201 && frames[0].eval('got.length') === 50")
    page.expect("all of them, in their order", run(1, "got.slice(0, 200).every((n, i) => n === i)") and run(0, "got.every((n, i) => n === i)"), True)
    # a third one, and one with another address
    for name, asked, origin, code_wanted in (("a room that is full", f"room={code}&side=2&key=ABCDEFGHJKLM", "", 4409), ("a page from elsewhere", f"room={code}&side=2&key=ABCDEFGHJKLM", "http://elsewhere.example", 403)):
        page.expect(name, knock(url, asked, origin), code_wanted)
    # the line breaks: both come back, nothing is missing
    for side in (1, 2):
        with meet.lock:
            meet.rooms[code][side].handler.connection.shutdown(socket.SHUT_RDWR)
        run(0, "got.length = 0; for (let i = 0; i < 20; i++) l.send(new Uint8Array([i])); 0")
        run(1, "got.length = 0; for (let i = 0; i < 30; i++) l.send(new Uint8Array([i])); 0")
        wait("frames[1].eval('got.length') >= 20 && frames[0].eval('got.length') >= 30")
        both("open")
        page.expect("once each, after a break", [run(1, "got.join()"), run(0, "got.join()")], [",".join(map(str, range(n))) for n in (20, 30)])
    run(1, "l.close(); 0")
    both("closed")
    page.expect("the other one is told", run(0, "said.pop()"), "closed The other player left.")
    for _ in range(100):
        if not meet.rooms:
            break
        time.sleep(0.05)
    page.expect("the room is gone", len(meet.rooms), 0)
    # not the same version
    run(0, "make(2); 0")
    run(1, "make(1); 0")
    run(1, f"l.join({json.dumps(host())}).catch(() => {{}}); 0")
    both("closed")
    page.expect("an older page is found out", "older version" in run(0, "said.pop()"), True)
    # a friend whose page is from another server still comes in with the service
    pages(meeting, True)
    run(1, "TFLink.HOUSE = 'nothing-here'; 0")
    code = host()
    for _ in range(100):
        if "tagforce-gx-" + code in Meeting.names:
            break
        time.sleep(0.05)
    run(1, f"l.join({json.dumps(code)}).catch(() => {{}}); 0")
    both("open")


def knock(url, asked, origin):
    """What /meet says to someone who is not a page: the status, or the code it closes with."""
    where = urlparse(url).netloc
    with socket.create_connection((where.split(":")[0], int(where.split(":")[1])), 5) as s, s.makefile("rb") as f:
        s.sendall(f"GET /meet?{asked} HTTP/1.1\r\nHost: {where}\r\nOrigin: {origin or 'http://' + where}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: AAAA\r\n\r\n".encode())
        status = int(f.readline().split()[1])
        while f.readline().strip():
            pass
        if status != 101:
            return status
        head = f.read(2)
        return int.from_bytes(f.read(head[1]), "big")


def main():
    chrome = cdp_check.find_chrome()
    if chrome is None:
        print("NOT RUN: Chromium is missing (set CHROME)")
        return 2
    shots = Path(sys.argv[sys.argv.index("--shots") + 1]) if "--shots" in sys.argv else None
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as temporary:
        folder = Path(temporary) / "site"
        folder.mkdir()
        page_test.site(folder)
        (folder / "two.html").write_text('<!doctype html><style>iframe{width:100%;height:660px;border:0}</style><iframe src="index.html"></iframe><iframe src="index.html"></iframe>')

        class Handler(http.server.SimpleHTTPRequestHandler):
            def end_headers(self):
                self.send_header("Cross-Origin-Opener-Policy", "same-origin")
                self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
                self.send_header("Cache-Control", "no-store")
                super().end_headers()

            def do_GET(self):
                if self.path.split("?")[0] == "/meet" and Meeting.home:
                    meet.talk(self)
                else:
                    super().do_GET()

            def log_message(self, *_a):
                pass

        class Server(socketserver.ThreadingTCPServer):
            daemon_threads = allow_reuse_address = True
        server, meeting = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Handler, directory=str(folder))), Server(("127.0.0.1", 0), Meeting)
        for s in (server, meeting):
            threading.Thread(target=s.serve_forever, daemon=True).start()
        try:
            with cdp_check.browser(chrome, temporary) as cdp:
                cdp.call("Page.enable")
                checks(cdp, f"http://127.0.0.1:{server.server_port}/index.html", f"ws://127.0.0.1:{meeting.server_address[1]}/peerjs?key=peerjs", shots)
                drops(cdp, f"http://127.0.0.1:{server.server_port}/index.html", f"ws://127.0.0.1:{meeting.server_address[1]}/peerjs?key=peerjs")
                Meeting.home = True
                at_home(cdp, f"http://127.0.0.1:{server.server_port}/index.html", f"ws://127.0.0.1:{meeting.server_address[1]}/peerjs?key=peerjs")
        except Failed as failed:
            print(failed)
            return 1
        finally:
            server.shutdown()
            meeting.shutdown()
    print("two pages meet with a code and with texts, and pass messages")
    return 0


if __name__ == "__main__":
    sys.exit(cdp_check.run(main))
