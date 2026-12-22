import json
import os
import socket
import struct
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import cdp_check


def server_frame(text, split=False):
    data = text.encode()
    n = len(data)
    head = bytes([0x81]) + (bytes([n]) if n < 126 else bytes([126]) + struct.pack(">H", n) if n < 65536 else bytes([127]) + struct.pack(">Q", n))
    if split:                                    # a text frame followed by a continuation frame
        half = n // 2
        return bytes([0x01, half]) + data[:half] + bytes([0x80, n - half]) + data[half:]
    return head + data


def cdp_over(sock):
    c = cdp_check.Cdp.__new__(cdp_check.Cdp)
    c.sock, c.n = sock, 0
    return c


class CdpTests(unittest.TestCase):
    def test_a_client_frame_is_masked_and_carries_the_text(self):
        a, b = socket.socketpair()
        self.addCleanup(a.close)
        self.addCleanup(b.close)
        for size in (5, 300, 70000):
            text = "x" * size
            cdp_over(a)._send(text)
            first = b.recv(2)
            self.assertEqual(first[0], 0x81)
            self.assertTrue(first[1] & 0x80)                         # client frames are masked
            n = first[1] & 0x7F
            n = struct.unpack(">H", b.recv(2))[0] if n == 126 else struct.unpack(">Q", b.recv(8))[0] if n == 127 else n
            mask = b.recv(4)
            body = b""
            while len(body) < n:
                body += b.recv(n - len(body))
            self.assertEqual(bytes(c ^ mask[i % 4] for i, c in enumerate(body)).decode(), text)

    def test_server_frames_are_read_short_long_and_split(self):
        a, b = socket.socketpair()
        self.addCleanup(a.close)
        self.addCleanup(b.close)
        for text, split in (("hi", False), ("y" * 300, False), ("z" * 70000, False), ("split frame text", True)):
            b.sendall(server_frame(text, split))
            self.assertEqual(cdp_over(a)._frame(), text)

    def test_call_returns_the_result_of_its_own_id_and_skips_events(self):
        a, b = socket.socketpair()
        self.addCleanup(a.close)
        self.addCleanup(b.close)
        b.sendall(server_frame(json.dumps({"method": "Page.loadEventFired"})) + server_frame(json.dumps({"id": 1, "result": {"v": 7}})))
        self.assertEqual(cdp_over(a).call("Page.enable"), {"v": 7})

    def test_a_protocol_error_raises(self):
        a, b = socket.socketpair()
        self.addCleanup(a.close)
        self.addCleanup(b.close)
        b.sendall(server_frame(json.dumps({"id": 1, "error": {"message": "no"}})))
        with self.assertRaises(RuntimeError):
            cdp_over(a).call("Bad.method")

    def test_chrome_is_taken_from_the_environment_first(self):
        with tempfile.TemporaryDirectory() as tmp:
            fake = Path(tmp) / "chrome"
            fake.write_text("")
            with mock.patch.dict(os.environ, {"CHROME": str(fake)}):
                self.assertEqual(cdp_check.find_chrome(), str(fake))

    def test_without_chromium_or_emcc_the_check_is_not_run_and_never_passes(self):
        with mock.patch.object(cdp_check, "find_chrome", return_value=None):
            self.assertEqual(cdp_check.main(), 2)
        with mock.patch.object(cdp_check, "find_chrome", return_value="/x"), mock.patch.object(cdp_check.build_demo, "find_env", return_value=None):
            self.assertEqual(cdp_check.main(), 2)

    def test_the_debugging_port_is_one_the_system_gives_free(self):
        ports = {cdp_check.free_port() for _ in range(5)}
        self.assertTrue(all(1024 <= p < 65536 for p in ports))
        port = cdp_check.free_port()
        with socket.socket() as taken:                                   # a port that is free can be bound at once
            taken.bind(("127.0.0.1", port))


if __name__ == "__main__":
    unittest.main()
