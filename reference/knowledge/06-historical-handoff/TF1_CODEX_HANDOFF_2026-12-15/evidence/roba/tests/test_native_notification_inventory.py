#!/usr/bin/env python3
"""Static notification producers/consumer anchors, not custom trigger tests."""
from pathlib import Path
import struct
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts/codex'))
from inventory_native_notifications import notifications
from inventory_native_queue import inventory, text_section
from inventory_event_coverage import census, command_dispatch_sites
b=(ROOT/'originals/gmodule/libduel_eng.prx').read_bytes()
p=notifications(b);rows={r['callsite']:r for r in p['calls']}
assert p['direct_calls']==43
assert sum(r['notification_code'] is None for r in p['calls'])==9
for site,code in [('0xC29D4',0xB),('0xC2398',0xC),('0x35FB0',0xD),
                  ('0xBE4DC',0x19),('0xC43D0',0x1A),('0xC9D1C',0x1B),
                  ('0xBF270',0x1C),('0xC0158',0x1E),('0xC3AF4',0x1E)]:
    assert rows[site]['notification_code']==code,site
assert rows['0x117C']['notification_code'] is None
# The event-aware native helper is not called by every G1 producer.
callers=inventory(b,0x49ECC)
assert [r['address'] for r in callers['calls']]==['0x2FB60','0x2FC5C','0x2FDB8']
# Context event is rebuilt from buffered event bytes, feasibility precedes insert.
for a,w in {0x49FCC:0x904305D8,0x4A004:0x0C012548,0x4A008:0xAFA2002C,
            0x4A094:0x8E470000,0x4A0A0:0x0C0126EC,
            0xA9F2C:0x2CC10021,0xA9F38:0x24060020,
            0xA9F8C:0xA064CFB8,0xA9F9C:0xAC65CFD8}.items():
    got=struct.unpack_from('<I',b,a+0x60)[0];assert got==w,(hex(a),hex(got),hex(w))
print('PASS static notifications:43 direct sites,34 code-resolved,9 unknown,native feasibility-before-insert')

# Direct append coverage includes the distinct draw adapter one call upstream.
append_sites = {
    0xE8EFC: ['0xD4C68', '0xE0878'],
    0xE8FA0: ['0xD4C78', '0xE088C'],
    0xE9E0C: ['0xDFAF8', '0xE089C'],
    0xDFAD0: ['0xD4E1C'],
}

base, offset, size = text_section(b)
tail_jumps = {target: [] for target in append_sites}
for index, (word,) in enumerate(struct.iter_unpack('<I', b[offset:offset + size])):
    target = (word & 0x03FFFFFF) << 2
    if word >> 26 == 2 and target in tail_jumps:
        tail_jumps[target].append(base + index * 4)
for target, expected in append_sites.items():
    assert [row['address'] for row in inventory(b, target)['calls']] == expected
    assert not tail_jumps[target], (hex(target), tail_jumps[target])
print('PASS static hand, Graveyard and banished direct append inventory')

placement_sites = ['0xCC760', '0xCF800', '0xD0030', '0xD051C', '0xD2784',
                   '0xD2FB8', '0xD360C', '0xD3BFC', '0xD54A4', '0xD69DC']
assert [row['address'] for row in inventory(b, 0xE07F8)['calls']] == placement_sites
sections_at = struct.unpack_from('<I', b, 32)[0]
section_count = struct.unpack_from('<H', b, 48)[0]
allocated_file_words = set()
for index in range(section_count):
    _, kind, flags, _, section_offset, section_size, *_ = struct.unpack_from(
        '<10I', b, sections_at + index * 40)
    if flags & 2 and kind != 8:
        aligned = (-section_offset) % 4
        allocated_file_words.update(word for (word,) in struct.iter_unpack(
            '<I', b[section_offset + aligned:
                      section_offset + section_size - (section_offset + section_size) % 4]))
assert not (set(append_sites) | {0xE07F8}) & allocated_file_words
assert struct.unpack_from('<6I', b, 0x10A418 + 0x60) == (
    0xE089C, 0xE0840, 0xE0850, 0xE0878, 0xE0888, 0xE08EC)
print('PASS shared placement callers, destination jump table and literal pointer audit')

removal_sites = ['0xCC730', '0xCF7B8', '0xCFF9C', '0xD04EC', '0xD2750',
                 '0xD2F90', '0xD35D4', '0xD3B74', '0xD5470', '0xD69B4',
                 '0xD7084', '0xD7474']
assert [row['address'] for row in inventory(b, 0xE0650)['calls']] == removal_sites
commit_sites = {
    **append_sites,
    0xE0650: removal_sites,
    0xE07F8: placement_sites,
    0xE9ED8: ['0xE0710'],
    0xDF9F4: ['0xD5754', '0xE06D0'],
    0xE9118: ['0xE06E0'],
    0xDFB10: ['0xE06C0'],
    0xE96C0: ['0xE97D0'],
    0xDF730: ['0xD4C48', '0xE0840', '0xE9E9C'],
    0xDF624: ['0xD4C58', '0xD5778', '0xE0868'],
    0xDF6CC: ['0xD5768', '0xE0858'],
}
coverage = list(census(b))
command_sites = dict(command_dispatch_sites(b, offset, base))
assert sorted(command_sites.values()) == list(range(1, 0x68))
assert len({row[0] for row in coverage}) == len(coverage)
coverage_by_site = {int(row[0], 16): row for row in coverage}
assert 0xCDF7C not in command_sites
for site, command in command_sites.items():
    row = coverage_by_site[site]
    assert row[1] == "JAL"
    assert row[8].endswith(f"CMD 0x{command:02X}")
for site in (0xCDC1C, 0xCDD5C, 0xCDE9C):
    assert coverage_by_site[site][7] == "partial"
assert coverage_by_site[0xCDE4C][3] == "draw-command-consumer"
assert coverage_by_site[0xCD90C][7] == "excluded"
for address, opcode in {
    0xD5B38: 0x0C01215D,  # Reset uses the statistic writer.
    0xD5B3C: 0x00002821,
    0x48594: 0xAC650000,  # Indexed word store, not an LP commit.
    0xCCFF4: 0x0C0121A2,  # Both damage categories add to the same statistic.
    0xCD1E0: 0x0C0121A2,
    0xD402C: 0xACA30000,  # CMD 0x2E writes player state, unlike UI-only CMD 0x2F.
}.items():
    assert struct.unpack_from("<I", b, offset + address - base)[0] == opcode
for command in (0x02, 0x06, 0x08, 0x0A, 0x13, 0x2F, 0x5F, 0x62):
    site = next(site for site, value in command_sites.items() if value == command)
    assert coverage_by_site[site][6:8] == ("", "excluded")
for site in (0xCD94C, 0xCDB2C):
    assert coverage_by_site[site][6:8] == ("", "partial")
    assert "on_duel_result" in coverage_by_site[site][8]
assert coverage_by_site[0xCDBAC][6] == "CARD_REVEAL_REQUESTED"
assert coverage_by_site[0xCDBDC][7] == "unknown"
print('PASS local command denominator: 103 unique handlers, reset excluded, shared rows deduplicated')
for target, sites in commit_sites.items():
    assert [row['address'] for row in inventory(b, target)['calls']] == sites
    assert [row[0] for row in coverage if row[2] == f"0x{target:X}"] == sites
print('PASS twelve direct removal calls to E0650')
assert [row['address'] for row in inventory(b, 0xE9ED8)['calls']] == ['0xE0710']
assert 0xE9ED8 not in allocated_file_words
assert not any(word >> 26 == 2 and (word & 0x03FFFFFF) << 2 == 0xE9ED8
               for (word,) in struct.iter_unpack('<I', b[offset:offset + size]))
print('PASS hand removal: one direct call, no direct tail jump or literal pointer')
assert [row['address'] for row in inventory(b, 0xDF9F4)['calls']] == ['0xD5754', '0xE06D0']
assert 0xDF9F4 not in allocated_file_words
print('PASS Deck descriptor removal: shared transfer and separate reorder')
for target, site in ((0xE9118, '0xE06E0'), (0xE9078, '0xE9188')):
    assert [row['address'] for row in inventory(b, target)['calls']] == [site]
    assert target not in allocated_file_words
print('PASS Graveyard descriptor removal: shared transfer then index removal')
assert [row['address'] for row in inventory(b, 0xDFB10)['calls']] == ['0xE06C0']
assert 0xDFB10 not in allocated_file_words
print('PASS Fusion Deck descriptor removal: one direct transfer call')
for target, site in ((0xE9770, '0xE06F8'), (0xE96C0, '0xE97D0')):
    assert [row['address'] for row in inventory(b, target)['calls']] == [site]
    assert target not in allocated_file_words
print('PASS banished descriptor removal: shared transfer then index removal')


# Alternate movement consumers reach the same placement helper via distinct commands.
for command, dispatch, consumer, remove, place, delay in (
    (0x32, 0xCDC1C, 0xD28F4, 0xD2F90, 0xD2FB8, 0x24E7D8D8),
    (0x46, 0xCDD5C, 0xD3124, 0xD35D4, 0xD360C, 0x24E7D8D8),
    (0x5A, 0xCDE9C, 0xD680C, 0xD69B4, 0xD69DC, 0x00023602),
):
    assert struct.unpack_from('<I', b, 0x10A21C + 4*command + 0x60)[0] == dispatch
    assert struct.unpack_from('<II', b, dispatch + 0x60) == (0x0C000000 | consumer >> 2, 0)
    assert struct.unpack_from('<I', b, remove + 0x60)[0] == 0x0C038194
    assert struct.unpack_from('<II', b, place + 0x60) == (0x0C0381FE, delay)
print('PASS alternate placement consumers CMD 0x32, 0x46 and 0x5A')
