#!/usr/bin/env python3
"""The icons of the deck editor's filters, for the card editor: cuts them out of your own copy of the game.

usage: filter_icons.py [EXTRACTED_DIR | icon06.gim]      default: extracted; writes duel/release/browser-solo/filter_icons.png
       filter_icons.py selftest

The game has them in icon06.gim of deck/all_e.ehp: 16x16, 8 in a row, icon n is bit n of CARD_Genre.bin (src/libdeck/dk_fmenu.c,
dk_draw_genre_value). duel/release/browser-solo/build_demo.py puts the file in the page when it is there.
"""
import struct
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import ehp  # noqa: E402
import gim  # noqa: E402

OUT = ROOT / "duel/release/browser-solo/filter_icons.png"
NAME, WIDTH, HEIGHT = "icon06.gim", 128, 80


def find(source):
    if source.is_file():
        return source.read_bytes()
    packs = sorted(source.rglob("all_?.ehp"), key=lambda p: (p.parent.name != "deck", p.name != "all_e.ehp", str(p)))
    for pack in packs:
        data, entries = ehp.read(pack)
        for name, off, size in entries:
            if name == NAME:
                return data[off:off + size]
    raise SystemExit(f"{NAME} is not in {source}. Extract the disc first: python3 tools/extract_iso.py your-disc.iso extracted")


def cut(data):
    w, h, rgba = gim.decode(data)
    if w < WIDTH or h < HEIGHT:
        raise SystemExit(f"{w}x{h}: not the sheet of the filters")
    return gim.png(WIDTH, HEIGHT, b"".join(rgba[y * w * 4:(y * w + WIDTH) * 4] for y in range(HEIGHT)))


def selftest():
    """A made-up sheet, 128x128 RGBA8888, in a pack of the same shape."""
    pixels = b"".join(bytes((x, y, 7, 255)) for y in range(128) for x in range(128))
    head = struct.pack("<HHHHHHHHHHIIIIII", 0x30, 0, 3, 0, 128, 128, 32, 16, 1, 2, 0, 0x30, 0x40, 0, 0, 0)
    picture = b"MIG.00.1PSP".ljust(16, b"\0") + struct.pack("<HHIII", 4, 0, 0x50 + len(pixels), 0, 0x10) + head.ljust(0x40, b"\0") + pixels
    name = NAME.encode() + b"\0" + struct.pack("<I", len(picture))
    pack = b"EHP\x03" + struct.pack("<I", 24 + len(name) + len(picture)) + b"NOT " + struct.pack("<III", 1, 24, 24 + len(name)) + name + picture
    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp) / "deck").mkdir()
        (Path(tmp) / "deck/all_e.ehp").write_bytes(pack)
        out = cut(find(Path(tmp)))
    assert struct.unpack(">II", out[16:24]) == (WIDTH, HEIGHT)
    print("ok")


def main(args):
    if args == ["selftest"]:
        return selftest()
    if len(args) > 1 or args[:1] in (["-h"], ["--help"]):
        raise SystemExit(__doc__)
    OUT.write_bytes(cut(find(Path(args[0]) if args else ROOT / "extracted")))
    print(f"{OUT.relative_to(ROOT)} written")


if __name__ == "__main__":
    main(sys.argv[1:])
