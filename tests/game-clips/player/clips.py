"""Makes videos and files of videos as docs/features/F458/FEATURE.md, section 5, describes them. No picture of anybody: each is one color."""
import struct

W, H = 480, 272


def jpeg(y, cb=128, cr=128, width=W, height=H):
    """A baseline JPEG of one color. Every block says "as the one before", so the Huffman tables have only what is needed."""
    def part(marker, data):
        return bytes([0xFF, marker]) + struct.pack(">H", len(data) + 2) + data

    def table(kind, codes):          # codes of 4 bits for all the values
        return bytes([kind, 0, 0, 0, len(codes), *[0] * 12, *codes])

    bits = ""
    for first in [True] + [False] * (((width + 7) // 8) * ((height + 7) // 8) - 1):
        for value in (y, cb, cr):
            dc = (value - 128) * 8 if first else 0       # the average of 8x8 values, with a quantizer of 1
            size = abs(dc).bit_length()
            bits += f"{size:04b}" + (f"{dc if dc > 0 else dc + (1 << size) - 1:0{size}b}" if size else "") + "0000"      # and no other part
    bits += "1" * (-len(bits) % 8)
    data = int(bits, 2).to_bytes(len(bits) // 8, "big").replace(b"\xff", b"\xff\0")
    return (b"\xff\xd8" + part(0xDB, bytes([0] + [1] * 64)) + part(0xC0, struct.pack(">BHHB", 8, height, width, 3) + bytes([1, 0x11, 0, 2, 0x11, 0, 3, 0x11, 0]))
            + part(0xC4, table(0x00, list(range(12)))) + part(0xC4, table(0x10, [0])) + part(0xDA, bytes([3, 1, 0, 2, 0, 3, 0, 0, 63, 0])) + data + b"\xff\xd9")


def clip(pictures, sound=(), rate=30, version=1):
    at = [16 + 4 * (len(pictures) + 1)]
    for p in pictures:
        at.append(at[-1] + len(p))
    return b"TFCL" + struct.pack("<HHII", version, rate, len(pictures), len(sound)) + struct.pack(f"<{len(at)}I", *at) + b"".join(pictures) + struct.pack(f"<{len(sound)}h", *sound)


def shelf(videos, version=1, count=None):
    """The file for the game: videos are (slot, moment, effect, bytes)."""
    head, body, at = b"", b"", 16 + 16 * len(videos)
    for slot, moment, effect, data in videos:
        head += struct.pack("<HBBIII", slot, moment, effect, at + len(body), len(data), 0)
        body += data + bytes(-len(data) % 16)
    return b"TFCS" + struct.pack("<III", version, len(videos) if count is None else count, 0) + head + body
