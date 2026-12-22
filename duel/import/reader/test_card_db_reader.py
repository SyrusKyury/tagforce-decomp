import os
import struct
import tempfile
import unittest

import card_db_reader as r


def pack_ehp(files, version=3):
    """Synthetic EHP v3 builder: header, entry table, names with sizes, then data."""
    names = sorted(files)
    table = 16 + 8 * len(names)
    name_blob, name_offs = b"", []
    for n in names:
        name_offs.append(table + len(name_blob))
        name_blob += n.encode() + b"\0" + struct.pack("<I", len(files[n]))
    off = table + len(name_blob)
    entries, body = b"", b""
    for n, no in zip(names, name_offs):
        entries += struct.pack("<II", no, off + len(body))
        body += files[n]
    total = off + len(body)
    return b"EHP" + bytes([version]) + struct.pack("<I", total) + b"NOT " + struct.pack("<I", len(names)) + entries + name_blob + body


def utf16(s):
    return s.encode("utf-16-le") + b"\0\0"


def synthetic(**override):
    """Three records: index 0 empty, index 1 a 3000/2500 level 8 monster id 4007, index 2 a '?' monster id 4008."""
    p0 = [0, 4007 | (300 << 13) | (250 << 22) | (1 << 31), 4008 | (r.UNKNOWN_STAT << 13) | (0 << 22)]
    p1 = [0, 0x00408810, 4 | (2 << 8)]
    prop = b"".join(struct.pack("<II", a, b) for a, b in zip(p0, p1))
    t0, t1, t2 = utf16(""), utf16("Alpha"), utf16("Beta")
    names = t0 + t1 + t2
    offs = [0, len(t0), len(t0) + len(t1)]
    descs = utf16("") + utf16("A synthetic card.") + utf16("Another one.")
    doffs = [0, len(utf16("")), len(utf16("")) + len(utf16("A synthetic card."))]
    int_id = struct.pack("<H", 0) * 7 + struct.pack("<HH", 1, 2)   # ids 4000..4006 empty, 4007 -> 1, 4008 -> 2
    files = {
        "CARD_Prop.bin": prop,
        "CARD_Pass.bin": struct.pack("<III", 0, 11111111, 22222222),
        "CARD_Genre.bin": struct.pack("<9H", 0, 0, 0, 1, 2, 3, 4, 5, 6),
        "CARD_Sort_E.bin": struct.pack("<HHH", 0, 2, 1),
        "CARD_Indx_E.bin": b"".join(struct.pack("<II", a, b) for a, b in zip(offs, doffs)),
        "CARD_Name_E.bin": names, "CARD_Desc_E.bin": descs, "CARD_IntID.bin": int_id,
    }
    files.update(override)
    return files


class ReaderTests(unittest.TestCase):
    def test_reads_raw_fields(self):
        db = r.read_database(r.parse_ehp(pack_ehp(synthetic())))
        self.assertEqual(db.problems, [])
        a = db.records[1]
        self.assertEqual((a.card_id, a.atk_raw, a.def_raw, a.flag31, a.level, a.type_), (4007, 300, 250, 1, 8, 1))
        # Independently documented US word in docs/formats.md, not the decoder in reverse.
        self.assertEqual((a.kind, a.attribute), (0, 1))
        self.assertEqual((a.icon, a.rarity_raw, a.reserved_raw), (0, 4, 0))
        self.assertTrue(a.active)
        self.assertFalse(db.records[0].active)
        self.assertEqual((a.name, a.description, a.password, a.genre, a.sort), ("Alpha", "A synthetic card.", 11111111, (1, 2, 3), 2))
        self.assertEqual(db.id_to_index, {4007: 1, 4008: 2})

    def test_all_second_word_bits_have_one_owner(self):
        fields = ("kind", "attribute", "level", "icon", "type_", "rarity_raw", "reserved_raw")
        for bit in range(32):
            with self.subTest(bit=bit):
                files = synthetic()
                prop = bytearray(files["CARD_Prop.bin"])
                struct.pack_into("<I", prop, 12, 1 << bit)
                files["CARD_Prop.bin"] = bytes(prop)
                record = r.read_database(files).records[1]
                self.assertEqual(record.prop1, 1 << bit)
                shift = 0
                for field, width in zip(fields, (4, 4, 4, 3, 5, 3, 9)):
                    expected = 1 << (bit - shift) if shift <= bit < shift + width else 0
                    self.assertEqual(getattr(record, field), expected, field)
                    shift += width

    def test_declared_size_bounds_entries_even_with_trailing_bytes(self):
        data = bytearray(pack_ehp({"table": b"abc"}))
        self.assertEqual(r.parse_ehp(bytes(data) + b"padding"), {"table": b"abc"})
        for size in (0, 16, 24, 31, len(data) - 1):
            with self.subTest(size=size), self.assertRaises(r.PackError):
                struct.pack_into("<I", data, 4, size)
                r.parse_ehp(bytes(data))

    def test_offsets_cannot_point_into_the_directory(self):
        for field in (16, 20):
            data = bytearray(pack_ehp({"table": b"abc"}))
            struct.pack_into("<I", data, field, 16)
            with self.subTest(field=field), self.assertRaises(r.PackError):
                r.parse_ehp(bytes(data))

    def test_token_and_trap_use_different_nibbles(self):
        files = synthetic()
        prop = bytearray(files["CARD_Prop.bin"])
        struct.pack_into("<I", prop, 12, 0x09)
        struct.pack_into("<I", prop, 20, 0x9E)
        files["CARD_Prop.bin"] = bytes(prop)
        token, trap = r.read_database(files).records[1:]
        self.assertEqual((token.kind, token.attribute), (9, 0))
        self.assertEqual((trap.kind, trap.attribute), (14, 9))

    def test_optional_terminal_pair_is_not_a_card(self):
        files = synthetic()
        for delta in (0, 2):
            end = struct.pack("<II", len(files["CARD_Name_E.bin"]) + delta,
                              len(files["CARD_Desc_E.bin"]))
            db = r.read_database(synthetic(**{"CARD_Indx_E.bin": files["CARD_Indx_E.bin"] + end}))
            self.assertEqual(len(db.records), 3)
            self.assertEqual(bool(db.problems), bool(delta))

    def test_bad_pack_is_a_controlled_cli_error(self):
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "bad.ehp")
            with open(path, "wb") as stream:
                stream.write(b"bad")
            self.assertEqual(r.main(["reader", path]), 2)
            self.assertEqual(r.main(["reader", path + ".missing"]), 2)

    def test_unknown_stat_stays_raw(self):
        db = r.read_database(r.parse_ehp(pack_ehp(synthetic())))
        self.assertEqual(db.records[2].atk_raw, r.UNKNOWN_STAT)
        self.assertEqual(db.records[2].def_raw, 0)

    def test_index_beyond_the_table_is_a_problem_not_a_read(self):
        bad = synthetic(**{"CARD_IntID.bin": struct.pack("<H", 0) * 7 + struct.pack("<HH", 1, 99)})
        db = r.read_database(r.parse_ehp(pack_ehp(bad)))
        self.assertTrue(any("outside" in p for p in db.problems))
        self.assertNotIn(4008, db.id_to_index)

    def test_id_mismatch_is_reported(self):
        bad = synthetic(**{"CARD_IntID.bin": struct.pack("<H", 0) * 7 + struct.pack("<HH", 2, 1)})
        db = r.read_database(r.parse_ehp(pack_ehp(bad)))
        self.assertEqual(db.id_to_index, {})
        self.assertTrue(any("says id" in p for p in db.problems))

    def test_text_offset_out_of_range_and_unterminated(self):
        idx = b"".join(struct.pack("<II", a, 0) for a in (0, 9999, 0))
        db = r.read_database(r.parse_ehp(pack_ehp(synthetic(**{"CARD_Indx_E.bin": idx}))))
        self.assertTrue(any("outside the text table" in p for p in db.problems))
        db = r.read_database(r.parse_ehp(pack_ehp(synthetic(**{"CARD_Name_E.bin": b"A\0B\0"}))))
        self.assertTrue(any("not terminated" in p or "outside" in p for p in db.problems))

    def test_missing_and_short_tables_raise(self):
        files = synthetic()
        del files["CARD_Pass.bin"]
        with self.assertRaises(r.PackError):
            r.read_database(files)
        with self.assertRaises(r.PackError):
            r.read_database(synthetic(**{"CARD_Pass.bin": b"\0" * 4}))

    def test_container_errors(self):
        good = pack_ehp(synthetic())
        for bad in (b"", b"XYZ\x03" + b"\0" * 20, good[:20], good[:-5]):
            with self.assertRaises(r.PackError):
                r.parse_ehp(bad)

    def test_entry_count_beyond_file_is_rejected(self):
        data = bytearray(pack_ehp(synthetic()))
        struct.pack_into("<I", data, 12, 0x7FFFFFFF)
        with self.assertRaises(r.PackError):
            r.parse_ehp(bytes(data))

    def test_odd_prop_length_is_reported(self):
        db = r.read_database(r.parse_ehp(pack_ehp(synthetic(**{"CARD_Prop.bin": synthetic()["CARD_Prop.bin"] + b"\0"}))))
        self.assertTrue(any("multiple of 8" in p for p in db.problems))

    def test_file_reader_does_not_modify_the_file(self):
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "cardinfo_e.ehp")
            blob = pack_ehp(synthetic())
            with open(path, "wb") as fh:
                fh.write(blob)
            before = os.stat(path).st_mtime_ns
            self.assertEqual(r.read_file(path).problems, [])
            with open(path, "rb") as fh:
                self.assertEqual(fh.read(), blob)
            self.assertEqual(os.stat(path).st_mtime_ns, before)
            self.assertEqual(r.main(["x", path]), 0)
            self.assertEqual(r.main(["x"]), 2)


if __name__ == "__main__":
    unittest.main()
