"""Read-only reader for the original card database (cardinfo_<lang>.ehp), raw records only.

It never writes, never maps a value to the card schema (W13-B does that) and never trusts an offset: every
table length, index and text offset is checked and a bad one becomes a problem message instead of a crash or a
wrong read. Layout reference: docs/formats.md (EHP v3 container, CARD_*.bin tables) and W01-B (widths).
Stdlib only. No game data is shipped with the reader; tests build a synthetic pack.
"""
import struct
from dataclasses import dataclass, field

FIRST_ID = 4000          # card ids start here; CARD_IntID.bin[id - 4000] gives the table index
UNKNOWN_STAT = 0x1FF     # 9-bit raw value reserved for "?"


class PackError(ValueError):
    """The container itself is unreadable."""


def parse_ehp(data):
    """Return {name: bytes} for an EHP archive, checking every offset and size."""
    if len(data) < 16 or data[:3] != b"EHP":
        raise PackError("not an EHP archive")
    version = data[3]
    total, = struct.unpack_from("<I", data, 4)
    if total > len(data):
        raise PackError("declared size is larger than the file")
    # Physical padding is outside the archive, even when it contains a valid terminator.
    if total < 16:
        raise PackError("declared size is smaller than the header")
    data = data[:total]
    count, = struct.unpack_from("<I", data, 12)
    table_end = 16 + 8 * count
    if table_end > total:
        raise PackError("entry table runs past the file")
    entries = [struct.unpack_from("<II", data, 16 + 8 * i) for i in range(count)]
    out = {}
    for i, (name_off, data_off) in enumerate(entries):
        if name_off < table_end or data_off < table_end:
            raise PackError(f"entry {i}: offset overlaps the archive directory")
        end = data.find(b"\0", name_off)
        if end < 0:
            raise PackError(f"entry {i}: name is not terminated")
        name = data[name_off:end].decode("ascii", "replace")
        if version >= 3:
            if end + 5 > len(data):
                raise PackError(f"entry {name}: size field past the file")
            size, = struct.unpack_from("<I", data, end + 1)
        else:
            size = (entries[i + 1][1] if i + 1 < count else total) - data_off
        if size < 0 or data_off + size > len(data):
            raise PackError(f"entry {name}: data runs past the file")
        if name in out:
            raise PackError(f"entry {name}: duplicate name")
        out[name] = data[data_off:data_off + size]
    return out


@dataclass
class RawRecord:
    index: int
    card_id: int            # bits 0-12 of property word 0
    prop0: int              # raw 32-bit words, kept so nothing is lost
    prop1: int
    atk_raw: int            # 9 bits, value / 10, 0x1FF = unknown
    def_raw: int
    flag31: int
    attribute: int          # semantic names follow the TF1Effects packer, not legacy C labels
    kind: int
    level: int
    type_: int
    password: int
    genre: tuple
    sort: int
    name: str
    description: str
    icon: int
    rarity_raw: int
    reserved_raw: int

    @property
    def active(self):
        """Expose the presence bit without discarding flag31 or filtering raw rows."""
        return bool(self.flag31)


@dataclass
class RawDatabase:
    language: str
    records: list = field(default_factory=list)
    id_to_index: dict = field(default_factory=dict)
    problems: list = field(default_factory=list)


def _text(blob, off, what, problems):
    """UTF-16LE text ending in a NUL code unit; a bad offset or an unterminated text is a problem."""
    if off < 0 or off + 2 > len(blob) or off % 2:
        problems.append(f"{what}: offset {off} is outside the text table or odd")
        return ""
    end = off
    while end + 2 <= len(blob):
        if blob[end:end + 2] == b"\0\0":
            return blob[off:end].decode("utf-16-le", "replace")
        end += 2
    problems.append(f"{what}: text is not terminated")
    return blob[off:end].decode("utf-16-le", "replace")


def read_database(files, language="E"):
    """Build the raw database from {name: bytes} (the entries of the pack)."""
    db = RawDatabase(language)
    need = ["CARD_Prop.bin", "CARD_Pass.bin", "CARD_Genre.bin", "CARD_IntID.bin",
            f"CARD_Indx_{language}.bin", f"CARD_Name_{language}.bin", f"CARD_Desc_{language}.bin",
            f"CARD_Sort_{language}.bin"]
    for name in need:
        if name not in files:
            raise PackError(f"missing table {name}")
    prop = files["CARD_Prop.bin"]
    if len(prop) % 8:
        db.problems.append("CARD_Prop.bin: length is not a multiple of 8")
    n = len(prop) // 8
    tables = {"CARD_Pass.bin": (4, n), "CARD_Genre.bin": (6, n), f"CARD_Sort_{language}.bin": (2, n),
              f"CARD_Indx_{language}.bin": (8, n)}
    for name, (width, count) in tables.items():
        if len(files[name]) < width * count:
            raise PackError(f"{name}: shorter than {count} records of {width} bytes")
    idx_t, pass_t, genre_t, sort_t = (files[f"CARD_Indx_{language}.bin"], files["CARD_Pass.bin"],
                                      files["CARD_Genre.bin"], files[f"CARD_Sort_{language}.bin"])
    names, descs = files[f"CARD_Name_{language}.bin"], files[f"CARD_Desc_{language}.bin"]
    # Some localized packs append a pair of stream lengths after the final row.
    if len(idx_t) == (n + 1) * 8:
        if struct.unpack_from("<II", idx_t, n * 8) != (len(names), len(descs)):
            db.problems.append("CARD_Indx: terminal offsets disagree with text lengths")
    elif len(idx_t) != n * 8:
        db.problems.append("CARD_Indx: unexpected trailing data")

    for i in range(n):
        p0, p1 = struct.unpack_from("<II", prop, 8 * i)
        name_off, desc_off = struct.unpack_from("<II", idx_t, 8 * i)
        rec = RawRecord(
            index=i, card_id=p0 & 0x1FFF, prop0=p0, prop1=p1,
            atk_raw=p0 >> 13 & 0x1FF, def_raw=p0 >> 22 & 0x1FF, flag31=p0 >> 31,
            kind=p1 & 0xF,
            attribute=(p1 >> 4) & 0xF,
            level=(p1 >> 8) & 0xF,
            icon=(p1 >> 12) & 0x7,
            type_=(p1 >> 15) & 0x1F,
            rarity_raw=(p1 >> 20) & 0x7,
            reserved_raw=p1 >> 23,
            password=struct.unpack_from("<I", pass_t, 4 * i)[0],
            genre=struct.unpack_from("<3H", genre_t, 6 * i),
            sort=struct.unpack_from("<H", sort_t, 2 * i)[0],
            name=_text(names, name_off, f"record {i} name", db.problems),
            description=_text(descs, desc_off, f"record {i} description", db.problems))
        db.records.append(rec)
    int_id = files["CARD_IntID.bin"]
    if len(int_id) % 2:
        db.problems.append("CARD_IntID.bin: odd length")
    for k in range(len(int_id) // 2):
        idx, = struct.unpack_from("<H", int_id, 2 * k)
        if idx == 0:
            continue
        cid = FIRST_ID + k
        if idx >= n:
            db.problems.append(f"id {cid}: index {idx} is outside the {n} records")
            continue
        if db.records[idx].card_id != cid:
            db.problems.append(f"id {cid}: record {idx} says id {db.records[idx].card_id}")
            continue
        db.id_to_index[cid] = idx
    return db


def read_file(path, language="E"):
    """Read cardinfo_<lang>.ehp from disk (read-only)."""
    with open(path, "rb") as fh:
        return read_database(parse_ehp(fh.read()), language)


def main(argv):
    import sys
    if len(argv) not in (2, 3):
        print("usage: card_db_reader.py cardinfo_e.ehp [LANG]", file=sys.stderr)
        return 2
    try:
        db = read_file(argv[1], argv[2] if len(argv) == 3 else "E")
    except (OSError, PackError) as error:
        print(f"cannot read card database: {error}", file=sys.stderr)
        return 2
    print(f"{len(db.records)} records, {len(db.id_to_index)} ids, {len(db.problems)} problems")
    for p in db.problems[:20]:
        print(" ", p)
    return 1 if db.problems else 0


if __name__ == "__main__":
    import sys
    sys.exit(main(sys.argv))
