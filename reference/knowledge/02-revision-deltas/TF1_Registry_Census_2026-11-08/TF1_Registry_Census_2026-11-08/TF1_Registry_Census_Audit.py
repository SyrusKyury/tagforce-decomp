#!/usr/bin/env python3
"""Read-only TF1 EU registration census. Python stdlib only.

With no binary, verifies the archival CSV and documented boundaries.
With the exact original libduel_eng.prx ELF, independently verifies row bytes,
R_MIPS_32 relocation sites and scans for further ID->callback arrays.
No patches, no modification of the game or PRX.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import struct
from collections import Counter, defaultdict
from pathlib import Path

EXPECTED_SHA256 = '6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
MAIN_BASES = [0x100644, 0x104DFC, 0x1078A4, 0x108924]
MAIN_COUNTS = [765, 455, 176, 214]
SEC_BASES = [0xFE1C0, 0xFE9C8, 0xFEC78, 0xFEE60, 0xFF410, 0xFF430, 0xFF458, 0xFFC70]
SEC_COUNTS = [257, 86, 61, 182, 4, 5, 259, 87]
OTHER_TABLES = [('candidate_enumerator', 0x10B018, 364, 8),
                ('fusion_recipes', 0x10ACB4, 94, 8),
                ('ritual_recipes_plus_terminator', 0x10AFAC, 27, 4),
                ('record_class_dispatch', 0x10A578, 14, 4)]
TABLES = ([('main_%d' % i, b, n, 24) for i, (b, n) in enumerate(zip(MAIN_BASES, MAIN_COUNTS))]
          + [('secondary_%d' % i, b, n, 8) for i, (b, n) in enumerate(zip(SEC_BASES, SEC_COUNTS))]
          + OTHER_TABLES)


def U16(b, off): return struct.unpack_from('<H', b, off)[0]
def U32(b, off): return struct.unpack_from('<I', b, off)[0]


def read_elf(path):
    b = path.read_bytes()
    digest = hashlib.sha256(b).hexdigest()
    if digest != EXPECTED_SHA256:
        raise ValueError('Original EU module SHA-256 mismatch: ' + digest)
    if b[:6] != b'\x7fELF\x01\x01':
        raise ValueError('Not a little-endian ELF32 file')
    p_off, p_entsz, p_num = U32(b, 0x1C), U16(b, 0x2A), U16(b, 0x2C)
    loads = []
    for i in range(p_num):
        o = p_off + i * p_entsz
        typ, fo, va, _, fs, ms = struct.unpack_from('<6I', b, o)
        if typ == 1: loads.append((fo, va, fs, ms))
    s_off, s_entsz, s_num, s_stridx = U32(b, 0x20), U16(b, 0x2E), U16(b, 0x30), U16(b, 0x32)
    sh = [struct.unpack_from('<10I', b, s_off + i * s_entsz) for i in range(s_num)]
    strs = b[sh[s_stridx][4]:sh[s_stridx][4] + sh[s_stridx][5]]
    rel = defaultdict(list)
    for h in sh:
        name = strs[h[0]:strs.find(b'\x00', h[0])].decode('ascii', errors='replace')
        if name.startswith('.rel.'):
            for off in range(h[4], h[4] + h[5], 8):
                va, info = struct.unpack_from('<II', b, off)
                rel[va].append(info & 255)
    return b, loads, rel, digest


def file_offset(loads, va):
    for fo, start, fs, _ in loads:
        if start <= va < start + fs: return fo + va - start
    raise ValueError('Virtual address not file-backed: 0x%X' % va)


def validate_csv(path):
    with path.open(encoding='utf-8-sig', newline='') as f: rows = list(csv.DictReader(f))
    by = defaultdict(list)
    for r in rows: by[(r['family'], int(r['table_group']))].append(r)
    expected = {('main', i): (b, n, 24) for i, (b, n) in enumerate(zip(MAIN_BASES, MAIN_COUNTS))}
    expected.update({('secondary', i): (b, n, 8) for i, (b, n) in enumerate(zip(SEC_BASES, SEC_COUNTS))})
    if set(by) != set(expected): raise ValueError('Unexpected/missing family or group in CSV')
    result = []
    for key in sorted(expected):
        base, count, stride = expected[key]
        entries = by[key]
        if len(entries) != count or [int(r['table_index']) for r in entries] != list(range(count)):
            raise ValueError('Missing/reordered/duplicated rows in ' + repr(key))
        ids = [int(r['card_id']) for r in entries]
        if not all(1 <= i <= 65535 for i in ids): raise ValueError('Invalid Card ID in ' + repr(key))
        if key[0] == 'main' and (ids != sorted(set(ids))):
            raise ValueError('Main IDs not strictly sorted in ' + repr(key))
        offsets = [int(r['file_offset'], 0) for r in entries]
        if any(offsets[i + 1] - offsets[i] != stride for i in range(len(offsets)-1)):
            raise ValueError('Noncontiguous row file offsets in ' + repr(key))
        fields = [f'slot{i}' for i in range(5)] if key[0] == 'main' else ['secondary_handler']
        result.append({'family': key[0], 'group': key[1], 'address': '0x%X' % base,
                       'count': count, 'stride': stride, 'distinct_card_ids': len(set(ids)),
                       'repeated_ids_within_group': count - len(set(ids)),
                       'sorted_by_card_id': ids == sorted(ids),
                       'non_null_callback_slots': sum(bool(int(r[field], 0)) for r in entries for field in fields)})
    if len(rows) != 2551: raise ValueError('Expected 2551 records, got %d' % len(rows))
    intervals = sorted([(b, b+n*stride, label) for label, b, n, stride in TABLES])
    for (_, e, prev), (b, _, name) in zip(intervals, intervals[1:]):
        if e > b: raise ValueError('Overlapping tables: %s and %s' % (prev, name))
    return rows, result


def check_original_table_rows(rows, b, loads, rel):
    checked = 0
    for r in rows:
        fam, g, idx = r['family'], int(r['table_group']), int(r['table_index'])
        base = (MAIN_BASES if fam == 'main' else SEC_BASES)[g]
        stride = 24 if fam == 'main' else 8
        addr = base + idx * stride
        fo = file_offset(loads, addr)
        if fo != int(r['file_offset'], 0): raise ValueError('CSV offset mismatch at 0x%X' % addr)
        native = struct.unpack_from('<6I' if fam == 'main' else '<2I', b, fo)
        expected = ([int(r['card_id'])] + [int(r['slot%d' % i], 0) for i in range(5)]
                    if fam == 'main' else [int(r['card_id']), int(r['secondary_handler'], 0)])
        if list(native) != expected: raise ValueError('Binary row mismatch at 0x%X' % addr)
        for i, pointer in enumerate(expected[1:], 1):
            kinds = rel.get(addr + 4*i, [])
            if pointer:
                if kinds != [2]: raise ValueError('No single R_MIPS_32 for pointer 0x%X' % (addr+4*i))
                file_offset(loads, pointer)
            elif kinds: raise ValueError('Relocation on zero slot at 0x%X' % (addr+4*i))
        checked += 1
    return checked


def check_candidate_table(b, loads, rel):
    entries = []
    for i in range(364):
        addr = 0x10B018 + i*8
        cid, cb = struct.unpack_from('<II', b, file_offset(loads, addr))
        if cb == 0 or rel.get(addr + 4, []) != [2]:
            raise ValueError('Candidate enumerator callback invalid at index %d' % i)
        file_offset(loads, cb)
        entries.append(cid)
    if entries != sorted(set(entries)) or 0xFFFE not in entries:
        raise ValueError('Candidate enumerator IDs not strict-sorted or missing system sentinel')
    return len(entries)


def scan_extra_id_callback_arrays(b, loads, rel, known):
    """Heuristic ONLY: finds contiguous little-endian u32 card ID + relocated callbacks.
    Misses non-card-keyed and pointer-free/encoded tables. Unknown hits require disassembly.
    """
    rel32 = {va for va, kinds in rel.items() if kinds == [2]}
    def valid(va, stride):
        try:
            fo = file_offset(loads, va)
            if fo + stride > len(b): return False
            card = U32(b, fo)
            if not (4000 <= card <= 7100 or card == 0xFFFE): return False
            seen = False
            for at in range(4, stride, 4):
                ptr = U32(b, fo + at)
                if ptr:
                    if va+at not in rel32: return False
                    file_offset(loads, ptr)
                    seen = True
                elif va+at in rel32: return False
            return seen
        except (ValueError, struct.error): return False
    candidates = []
    for stride in (8, 12, 16, 20, 24, 28, 32):
        possible = set()
        for ra in rel32:
            for at in range(4, stride, 4):
                start = ra-at
                if start >= 0 and valid(start, stride): possible.add(start)
        seen = set()
        for va in sorted(possible):
            if va in seen: continue
            start = va
            while start-stride in possible: start -= stride
            end = start
            while end in possible:
                seen.add(end); end += stride
            count = (end-start)//stride
            if count < 4: continue
            overlap = [name for name, base, n, s in known if max(start,base)<min(end,base+n*s)]
            if overlap: continue
            candidates.append({'start': '0x%X'%start, 'end_exclusive': '0x%X'%end,
                               'stride': stride, 'count': count,
                               'status': 'HEURISTIC_ONLY: inspect callers and row meaning'})
    return sorted(candidates, key=lambda x:(-x['count'], x['start']))


def scan_packed_ids_and_pointer_only(b, loads, rel, known):
    """Secondary, deliberately overinclusive scans: packed u16 IDs and pointer vectors."""
    r32 = {va for va, kinds in rel.items() if kinds == [2]}
    result = []
    covered = lambda addr, end: any(max(addr, base) < min(end, base+count*stride)
                                    for _, base, count, stride in known)
    # u16 CardID, u16 flags, u32 relocated callback. Allows arbitrary flags.
    eligible = set()
    for ptr_va in r32:
        va = ptr_va - 4
        try:
            fo = file_offset(loads, va)
            cid = U16(b, fo)
            ptr = U32(b, fo+4)
            if 4000 <= cid <= 7100 and ptr and ptr_va in r32:
                file_offset(loads, ptr)
                eligible.add(va)
        except (struct.error, ValueError): pass
    seen = set()
    for v in sorted(eligible):
        if v in seen: continue
        start = v
        while start-8 in eligible: start -= 8
        end = start
        while end in eligible: seen.add(end); end += 8
        if (end-start)//8 >= 4 and not covered(start,end):
            result.append({'shape':'u16_card_id__u16_flags__u32_pointer',
                           'start':hex(start),'count':(end-start)//8,
                           'status':'HEURISTIC_ONLY'})
    # Pointer-only vectors: could be vtables, imports or jump tables, NOT automatically effects.
    seen = set()
    for v in sorted(r32):
        if v in seen: continue
        start = v
        while start-4 in r32: start -= 4
        end = start
        while end in r32: seen.add(end);end += 4
        if (end-start)//4 >= 4 and not covered(start,end):
            result.append({'shape':'contiguous_R_MIPS_32_pointer_vector',
                           'start':hex(start), 'count':(end-start)//4,
                           'status':'HEURISTIC_ONLY: NOT NECESSARILY CARD/EVT DISPATCH'})
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--csv', type=Path, required=True, help='research/registration_records_tf1_eu.csv')
    parser.add_argument('--module', type=Path, help='Original EU libduel_eng.prx (ELF32), exact SHA-256 enforced')
    parser.add_argument('--json-out', type=Path, help='write machine-readable report')
    args = parser.parse_args()
    rows, census = validate_csv(args.csv)
    report = {'source': args.csv.name, 'archival_rows_verified': len(rows),
              'main_rows': 1610, 'secondary_rows': 941,
              'archival_tables': census,
              'other_documented_tables_not_part_of_2551': [
                  {'name': name, 'address': hex(base), 'rows': n, 'stride': s}
                  for name, base, n, s in OTHER_TABLES],
              'binary_reaudit': 'NOT_PERFORMED: exact original module not supplied',
              'additional_candidates': None,
              'additional_secondary_heuristics': None,
              'scope': 'Only known EU libduel_eng.prx card-keyed callback arrays; no proof of completeness across other modules or encoded/implicit dispatch'}
    if args.module:
        b, loads, rel, digest = read_elf(args.module)
        count = check_original_table_rows(rows, b, loads, rel)
        candidate = check_candidate_table(b, loads, rel)
        extra = scan_extra_id_callback_arrays(b, loads, rel, TABLES)
        secondary_hypotheses = scan_packed_ids_and_pointer_only(b, loads, rel, TABLES)
        report.update(binary_reaudit={'status':'EXACT_BINARY_REAUDIT_PASS', 'sha256':digest,
                                      'verified_main_secondary_rows':count,
                                      'verified_candidate_rows':candidate,
                                      'relocations_total':sum(len(v) for v in rel.values())},
                      additional_candidates=extra, additional_secondary_heuristics=secondary_hypotheses)
    txt = json.dumps(report, indent=2, ensure_ascii=False)
    if args.json_out:
        args.json_out.parent.mkdir(parents=True,exist_ok=True)
        args.json_out.write_text(txt+'\n',encoding='utf-8')
    print('Archival registration rows:', len(rows))
    print('Main:', sum(x['count'] for x in census if x['family']=='main'), 'Secondary:',sum(x['count'] for x in census if x['family']=='secondary'))
    for x in census:
        print('%-11s g=%d addr=%-9s rows=%3d distinct=%3d repeats=%2d callbacks=%4d' %
              (x['family'],x['group'],x['address'],x['count'],x['distinct_card_ids'],x['repeated_ids_within_group'],x['non_null_callback_slots']))
    print('Original binary:',report['binary_reaudit'])
    if args.module:
        print('Additional ID->callback heuristic candidates:',len(report['additional_candidates']))
        print('Additional packed-ID/pointer-vector suspects:',len(report['additional_secondary_heuristics']))
    print('Result: historical data internally consistent; exhaustive discovery NOT certified')

if __name__ == '__main__': main()
