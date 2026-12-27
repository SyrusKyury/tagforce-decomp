#!/usr/bin/env python3
"""An invented disc image with the three files the deck builder reads (duel/release/browser-solo/disc_cards.js): the names of game_cards.json with values and
pictures made up from their numbers. usage: make_disc.py OUT.iso"""
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SITE = ROOT / "duel/release/browser-solo"
SECTOR = 2048
TOKEN, LOST = 5454, 4100          # a Token; a number whose card is marked as not in the game
KNOWN = {4007: (0, 1, 8, 1, 300, 250, 89631139), 4837: (13, 0, 0, 0, 0, 0, 24094653), 4008: (0, 1, 4, 18, 80, 200, 15025844)}   # kind, attribute, level, type, ATK/10, DEF/10, password


def dxt1(w, h, color):
    """The PSP's order: 32 bits of indices, then two colors. color(x, y) of a 4 x 4 block -> 0xRRGGBB"""
    out = bytearray()
    for y in range(0, h, 4):
        for x in range(0, w, 4):
            c = color(x, y)
            v = (c >> 19 & 31) << 11 | (c >> 10 & 63) << 5 | c >> 3 & 31
            out += struct.pack("<IHH", 0, v, 0)
    return bytes(out)


def gim(pixels):
    d = bytearray(0x80 + len(pixels))
    d[:11] = b"MIG.00.1PSP"
    for at, kind, size in ((0x10, 2, len(d) - 0x10), (0x20, 3, len(d) - 0x20), (0x30, 4, len(d) - 0x30)):
        struct.pack_into("<HHI", d, at, kind, 0, size)
    struct.pack_into("<HHHHH", d, 0x44, 8, 0, 128, 64, 4)
    struct.pack_into("<I", d, 0x40 + 0x1C, 0x40)
    d[0x80:] = pixels
    return bytes(d)


def cip(magic, numbers, chunks, picture, variants=()):
    """variants: numbers whose entry leads to a list of two pictures."""
    first, last = min(numbers), max(numbers)
    entries, lists, at = (last - first + 1), bytearray(), 0
    table_size = 0x30 + 8 * (entries + 1) + 16 * len(variants)
    start = -(-table_size // SECTOR)
    table, data = bytearray(8 * (entries + 1)), bytearray()
    for n in numbers:
        chunk = start + len(data) // SECTOR
        data += picture(n).ljust(chunks * SECTOR, b"\0")
        if n in variants:
            struct.pack_into("<I", table, 8 * (n - first), 0x80000000 | (0x30 + len(table) + len(lists)))
            lists += struct.pack("<IIII", chunk, 0, 0x80000000 | chunk, 0)
        else:
            struct.pack_into("<I", table, 8 * (n - first), chunk)
    struct.pack_into("<I", table, 8 * entries, 0xFFFFFFFF)
    head = struct.pack("<4sIIIIiiIiIII", magic, 0, 0, 0, table_size, first, last, 0x30, chunks, 0, 0, 0)
    return (head + table + lists).ljust(start * SECTOR, b"\0") + bytes(data)


def ehp(files):
    names, blob, at = bytearray(), bytearray(), 16 + 8 * len(files)
    placed, start = [], at + sum(len(n) + 5 for n in files)
    start = -(-start // 16) * 16
    for n, d in sorted(files.items()):
        placed.append((at + len(names), start + len(blob)))
        names += n.encode() + b"\0" + struct.pack("<I", len(d))
        blob += d.ljust(-(-len(d) // 16) * 16, b"\0")
    head = b"EHP\3" + struct.pack("<I4sI", start + len(blob), b"NOT ", len(files))
    return (head + b"".join(struct.pack("<II", *p) for p in placed) + names).ljust(start, b"\0") + bytes(blob)


def iso(tree):
    """tree: { folder or file name: dict or bytes }"""
    sectors = [bytes(SECTOR)] * 18

    def record(name, lba, size, folder):
        n = name.encode()
        r = bytearray(33 + len(n) + (len(n) + 1) % 2)
        r[0] = len(r)
        struct.pack_into("<I", r, 2, lba)
        struct.pack_into("<I", r, 10, size)
        r[25] = 2 if folder else 0
        r[32] = len(n)
        r[33:33 + len(n)] = n
        return bytes(r)

    def put(node):
        if isinstance(node, dict):
            children = [(k, *put(v), isinstance(v, dict)) for k, v in node.items()]
            d = record("\0", 0, 0, True) + record("\1", 0, 0, True) + b"".join(record(k if f else k + ";1", lba, size, f) for k, lba, size, f in children)
            node = d.ljust(SECTOR, b"\0")
        lba = len(sectors)
        sectors.extend(node[i:i + SECTOR].ljust(SECTOR, b"\0") for i in range(0, max(1, len(node)), SECTOR))
        return lba, len(node)
    lba, size = put(tree)
    head = bytearray(SECTOR)
    head[0:6] = b"\1CD001"
    struct.pack_into("<I", head, 158, lba)
    struct.pack_into("<I", head, 166, size)
    sectors[16] = bytes(head)
    return b"".join(sectors)


def make(out, count=None):
    names = {int(k): v for k, v in json.loads((SITE / "game_cards.json").read_text(encoding="utf-8")).items()}
    fusions = {int(line.split()[1]) for line in (SITE / "game_lists.txt").read_text(encoding="utf-8").splitlines() if line.startswith("fusion ")}
    names = dict(sorted(names.items())[:count] if count else names)
    names[TOKEN], names[LOST] = "Sheep Token", "Not there"
    numbers = sorted(names)
    text, index, desc, props, passwords, ids = bytearray(), bytearray(8), bytearray(2), bytearray(8), bytearray(4), [0] * (max(numbers) - 4000 + 1)
    for row, n in enumerate(numbers, 1):
        kind = 2 if n in fusions else 9 if n == TOKEN else 13 if n % 5 == 3 else 14 if n % 7 == 3 else (0, 1, 1, 4, 6, 7)[n % 6]
        kind, attribute, level, race, atk, dfn, password = KNOWN.get(n, (kind, n % 6 + 1, n % 8 + 1, n % 20 + 1, n * 7 % 31 * 10, n * 3 % 26 * 10, 10000000 + n))
        spell, icon = kind >= 13, n % 7 if kind == 13 else (n % 3 and 4 if n % 2 else 1)
        index += struct.pack("<II", len(text), len(desc))
        text += (names[n] if n != 4008 else "$RMystical(reading) Elf").encode("utf-16-le") + b"\0\0"
        desc += f"What {names[n]} does is made up for the tests: {'draw' if n % 9 == 0 else 'destroy'} a card.\n(Number {n})".encode("utf-16-le") + b"\0\0"
        props += struct.pack("<II", n | (0 if spell else 0x1FF if n == 4011 else atk) << 13 | (0 if spell else dfn) << 22 | (n != LOST) << 31,
                             kind | (kind - 5 if spell else attribute) << 4 | (0 if spell else level) << 8 | (icon if spell else 0) << 12 | (kind + 9 if spell else race) << 15)
        passwords += struct.pack("<I", password)
        ids[n - 4000] = row
    info = {"CARD_Name_E.bin": bytes(text), "CARD_Indx_E.bin": bytes(index), "CARD_Desc_E.bin": bytes(desc), "CARD_Prop.bin": bytes(props), "CARD_Pass.bin": bytes(passwords),
            "CARD_IntID.bin": struct.pack(f"<{len(ids)}H", *ids)}
    tone = lambda n, k=1: (n * 7919 * k) & 0x7F7F7F | 0x303030  # noqa: E731
    small = lambda n: dxt1(64, 64, lambda x, y: tone(n, 3) if 8 <= x < 56 and 12 <= y < 44 else 0xC8A060 if y < 12 else 0xE0D8C8)  # noqa: E731
    large = lambda n: gim(dxt1(128, 64, lambda x, y: tone(n, 3) if x < 80 else tone(n, 5)))  # noqa: E731
    Path(out).write_bytes(iso({"PSP_GAME": {"USRDIR": {"DUELSYS": {"CARDINFO_ENG.EHP": ehp(info)}, "CARD": {"CARDM_E.CIP": cip(b"CPM\x1a", numbers, 1, small, (4009,)), "CARDH_E.CIP": cip(b"CIP\x1a", numbers, 3, large)}}}}))
    return names


if __name__ == "__main__":
    make(sys.argv[1])
