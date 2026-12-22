"""Changing the artwork of an imported card (W13-I). Stdlib only, Python 3.11+.

Artwork is presentation: replacing it must not change what the card does. Three things make that checkable:
  logical_hash(folder)  SHA-256 over the canonical card table (card.toml parsed) and the bytes of every *.lua file, in name order.
                        Artwork and clips (artwork.*, summon.*, attack.*) are NOT in it, so a change of art leaves the hash equal
                        (the specification: "cosmetic changes must not invalidate replay").
  set_artwork(...)      validates the image structurally (PNG: signature, chunk CRCs, IHDR, IDAT before IEND; JPEG: SOI, a frame
                        header, a scan, EOI; both with size bounds) and only then replaces artwork.<ext> in the card folder with
                        a write to a temporary file in the cards root, an fsync and os.replace. A refused image changes nothing.
                        The folder ends with exactly one artwork.* file. When the extension differs from the old art the new file
                        the old file is removed first and the new one put in place after, so a crash leaves the card with NO art (the default
                        presentation) and never with two: the content scan rejects a folder with two artwork files as a whole
                        (U-W13I-1, below), which must not happen because of a crash here.
  remove_artwork(...)   removes artwork.* (the card shows the default presentation).
Only artwork changes here: card.toml and the scripts are never opened for writing. GIF, WebP and animated formats need a verified
decoder (specification, section on artwork) and are refused with the reason until a part brings one; this is the Python side of
the C media probe and is not a decoder.
Finding U-W13I-1: card_paths.check_folder (W04-C, used by the scan) reports "more than one artwork" as an ERROR, so such a folder
rejects the whole card, while the content contract (C04) says ambiguous art is rejected and gameplay preserved: art ambiguity
should be a warning that disables the art only. Not changed here; this module never leaves two files.
"""
import hashlib
import json
import os
import struct
import tomllib
import zlib
from pathlib import Path

MAX_ART_BYTES = 8 * 1024 * 1024       # card_paths.MAX_FILE_BYTES
MAX_DIMENSION = 8192
SUFFIX = {"png": ".png", "jpeg": ".jpg"}
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
LOGICAL_EXTENSIONS = (".toml", ".lua")


class ArtError(Exception):
    """The image or the request was refused; nothing was changed."""


def logical_hash(folder):
    """The hash of what the card does: rules and scripts, never presentation."""
    folder = Path(folder)
    try:
        card = tomllib.loads((folder / "card.toml").read_text(encoding="utf-8"))
    except (OSError, ValueError, UnicodeDecodeError) as error:
        raise ArtError(f"card.toml cannot be read: {type(error).__name__}") from error
    h = hashlib.sha256()
    h.update(json.dumps(card, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8"))
    for p in sorted(folder.glob("*.lua"), key=lambda q: q.name):
        data = p.read_bytes()
        h.update(b"\0" + p.name.encode("utf-8") + b"\0" + str(len(data)).encode() + b"\0" + data)
    return h.hexdigest()


def probe_image(data):
    """Return (format, width, height) for a structurally valid PNG or JPEG; raise ArtError otherwise."""
    if not isinstance(data, (bytes, bytearray)):
        raise ArtError("image must be bytes")
    if len(data) == 0 or len(data) > MAX_ART_BYTES:
        raise ArtError(f"image size {len(data)} outside 1..{MAX_ART_BYTES}")
    if data[:8] == PNG_SIGNATURE:
        return _probe_png(bytes(data))
    if data[:2] == b"\xff\xd8":
        return _probe_jpeg(bytes(data))
    if data[:6] in (b"GIF87a", b"GIF89a") or (data[:4] == b"RIFF" and data[8:12] == b"WEBP"):
        raise ArtError("GIF and WebP need a verified decoder: not supported for artwork yet")
    raise ArtError("not a PNG or a JPEG")


def _dims(w, h):
    if not (1 <= w <= MAX_DIMENSION and 1 <= h <= MAX_DIMENSION):
        raise ArtError(f"dimensions {w}x{h} outside 1..{MAX_DIMENSION}")


def _probe_png(d):
    pos = 8
    width = height = 0
    first = True
    seen_idat = False
    while pos + 12 <= len(d):
        (length,) = struct.unpack(">I", d[pos:pos + 4])
        kind = d[pos + 4:pos + 8]
        if length > len(d) - pos - 12:
            raise ArtError("PNG chunk runs past the end of the file")
        body = d[pos + 8:pos + 8 + length]
        (crc,) = struct.unpack(">I", d[pos + 8 + length:pos + 12 + length])
        if zlib.crc32(kind + body) & 0xFFFFFFFF != crc:
            raise ArtError(f"PNG chunk {kind!r} has a bad CRC")
        if first:
            if kind != b"IHDR" or length != 13:
                raise ArtError("PNG does not start with a 13 byte IHDR")
            width, height = struct.unpack(">II", body[:8])
            _dims(width, height)
            first = False
        elif kind == b"IHDR":
            raise ArtError("PNG has a second IHDR")
        elif kind == b"acTL":
            raise ArtError("animated PNG needs a verified decoder: not supported for artwork yet")
        elif kind == b"IDAT":
            seen_idat = True
        elif kind == b"IEND":
            if length != 0 or pos + 12 != len(d):
                raise ArtError("PNG has data after IEND")
            if not seen_idat:
                raise ArtError("PNG has no IDAT")
            return "png", width, height
        pos += 12 + length
    raise ArtError("PNG ends before IEND")


def _probe_jpeg(d):
    pos = 2
    frame = None
    scan = False
    while pos + 2 <= len(d):
        if d[pos] != 0xFF:
            raise ArtError("JPEG marker expected")
        marker = d[pos + 1]
        if marker == 0xFF:
            pos += 1
            continue
        if marker == 0xD9:
            if frame is None or not scan:
                raise ArtError("JPEG ends without a frame and a scan")
            return "jpeg", frame[0], frame[1]
        if marker == 0x01 or 0xD0 <= marker <= 0xD8:
            pos += 2
            continue
        if pos + 4 > len(d):
            raise ArtError("JPEG segment runs past the end of the file")
        (length,) = struct.unpack(">H", d[pos + 2:pos + 4])
        if length < 2 or pos + 2 + length > len(d):
            raise ArtError("JPEG segment runs past the end of the file")
        if marker in (0xC0, 0xC1, 0xC2):
            if length < 8:
                raise ArtError("JPEG frame header too short")
            h, w = struct.unpack(">HH", d[pos + 5:pos + 9])
            _dims(w, h)
            frame = (w, h)
        elif marker in (0xC3, 0xC5, 0xC6, 0xC7, 0xC9, 0xCA, 0xCB, 0xCD, 0xCE, 0xCF):
            raise ArtError("JPEG coding process is not supported")
        elif marker == 0xDA:
            if frame is None:
                raise ArtError("JPEG scan before the frame header")
            scan = True
            pos += 2 + length
            while pos + 1 < len(d) and not (d[pos] == 0xFF and d[pos + 1] not in (0x00, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xFF)):
                pos += 1
            continue
        pos += 2 + length
    raise ArtError("JPEG ends before EOI")


def artwork_files(folder):
    return sorted(p for p in Path(folder).iterdir() if p.is_file() and p.name.startswith("artwork.") and not p.is_symlink())


def set_artwork(folder, data, fault=None):
    """Replace the artwork of the card in `folder`. Returns {"format", "width", "height", "file"}. `fault(stage)` is a test hook
    called at 'written' (temporary file complete) and 'removed' (old art of another extension removed, new not yet placed)."""
    folder = Path(folder)
    if not (folder / "card.toml").is_file():
        raise ArtError("not a card folder: card.toml is missing")
    fmt, w, h = probe_image(data)
    name = "artwork" + SUFFIX[fmt]
    tmp = folder.parent / f".art-tmp-{os.getpid()}-{folder.name}"
    try:
        with open(tmp, "wb") as fh:
            fh.write(data)
            fh.flush()
            os.fsync(fh.fileno())
        if fault:
            fault("written")
        for p in artwork_files(folder):
            if p.name != name:
                p.unlink()                         # a different extension: remove the old art first (see the module text)
        if fault:
            fault("removed")
        os.replace(tmp, folder / name)
    except BaseException as error:
        if getattr(error, "simulated_crash", False):
            raise                                  # a simulated crash leaves its debris on purpose
        try:
            tmp.unlink()
        except OSError:
            pass
        raise
    return {"format": fmt, "width": w, "height": h, "file": name}


def remove_artwork(folder):
    """Remove every artwork.* of the card; returns the names removed."""
    removed = []
    for p in artwork_files(folder):
        p.unlink()
        removed.append(p.name)
    return removed
