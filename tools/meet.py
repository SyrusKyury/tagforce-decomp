"""Two players whose pages come from the same server duel through it (docs/online.md): `make wasm-serve` passes the messages of one page to the other, and nobody else has a part in it.

GET /meet                               {"meet": 1}: this server can do it
GET /meet?room=CODE&side=1|2&key=KEY    a WebSocket. Side 1 makes the room, side 2 enters it. Both get the text "!" when both are there, and from then on what the other one sends.
                                        When one goes the other is closed too, and both can come back with their key. Closed with 4404: no such room; 4409: somebody else is in it.
Only http.server's: no package is needed."""
import base64
import hashlib
import json
import re
import socket
import struct
import threading
from urllib.parse import parse_qs, urlsplit

MOST, ROOM = 1 << 16, 64                                # bytes of a message, rooms at a time
rooms, lock = {}, threading.Lock()


class Side:
    def __init__(self, handler, key):
        self.handler, self.key, self.other, self.writing = handler, key, None, threading.Lock()

    def send(self, first, data=b""):
        head = bytes([first]) + (bytes([len(data)]) if len(data) < 126 else b"\x7e" + struct.pack(">H", len(data)) if len(data) < 1 << 16 else b"\x7f" + struct.pack(">Q", len(data)))
        with self.writing:
            self.handler.connection.sendall(head + data)

    def close(self, code):
        try:
            self.send(0x88, struct.pack(">H", code))
            self.handler.connection.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass

    def read(self):
        """One frame: its first byte and what is in it; None at the end."""
        take = self.handler.rfile.read
        head = take(2)
        if len(head) < 2 or not head[1] & 0x80:
            return None
        size = head[1] & 0x7F
        if size > 125:
            size = int.from_bytes(take(2 if size == 126 else 8), "big")
        if size > MOST:
            return None
        mask, data = take(4), take(size)
        if len(mask) < 4 or len(data) < size:
            return None
        whole = (mask * (size // 4 + 1))[:size]
        return head[0], (int.from_bytes(data, "big") ^ int.from_bytes(whole, "big")).to_bytes(size, "big")


def enter(me, code, side):
    """0, or why not."""
    with lock:
        room = rooms.get(code, {})
        old = room.get(side)
        if side == 2 and 1 not in room:
            return 4404
        if old and old.key != me.key:
            return 4409
        if not old and side == 1 and len(rooms) >= ROOM:
            return 4409
        room[side] = me
        rooms[code] = room
        me.other = room.get(3 - side)
        if me.other:
            me.other.other = me
    if old:
        old.other = None
        old.close(1000)
    return 0


def leave(me, code, side):
    with lock:
        room, other = rooms.get(code, {}), me.other
        for n in (side, 3 - side):
            if room.get(n) in (me, other):
                room.pop(n, None)
        if not room.get(1):
            rooms.pop(code, None)
    if other and other.other is me:
        other.other = None
        other.close(1000)


def talk(handler):
    """Answers a request for /meet."""
    asked = parse_qs(urlsplit(handler.path).query)
    get = lambda name: asked.get(name, [""])[0]  # noqa: E731
    if handler.headers.get("Upgrade", "").lower() != "websocket":
        body = json.dumps({"meet": 1}).encode()
        handler.send_response(200)
        handler.send_header("Content-Type", "application/json")
        handler.send_header("Content-Length", str(len(body)))
        handler.end_headers()
        handler.wfile.write(body)
        return
    # only the pages of this server: any other page in the browser could ask too
    if urlsplit(handler.headers.get("Origin", "")).netloc != handler.headers.get("Host") or not re.fullmatch(r"[A-Z0-9]{5}", get("room")) or get("side") not in ("1", "2") or not re.fullmatch(r"[A-Z0-9]{12}", get("key")):
        handler.send_error(403)
        return
    handler.close_connection = True
    accept = base64.b64encode(hashlib.sha1((handler.headers.get("Sec-WebSocket-Key", "") + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()).decode()
    me, code, side = Side(handler, get("key")), get("room"), int(get("side"))
    try:
        handler.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        handler.connection.sendall(f"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: {accept}\r\n\r\n".encode())
    except OSError:
        return
    why = enter(me, code, side)
    if why:
        me.close(why)
        return
    try:
        if me.other:
            me.other.send(0x81, b"!")
            me.send(0x81, b"!")
        while (frame := me.read()) is not None and frame[0] & 0xF != 8:
            if frame[0] & 0xF == 9:
                me.send(0x8A, frame[1])
            elif frame[0] & 0xF != 10 and me.other:
                me.other.send(*frame)
    except OSError:
        pass
    leave(me, code, side)
    me.close(1000)
