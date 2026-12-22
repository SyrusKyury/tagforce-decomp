#!/usr/bin/env python3
"""Replay the local CMD 09 producer, immediate flag write and FIFO receiver."""
from native_after_move_cases import call, drain, enable, f, setup

FLAGS = 0x110444
PENDING = 0x10D8C8
ACTIVE = 0x10D8CC
PACKET = 0x10D0C0
PRODUCER = 0xC0A94
SETTER = 0xD7F84


def run():
    enable(SETTER, 0xCD700)
    f.EXTRA_CODE_RANGES += ((PRODUCER, 0xC0AF4), (SETTER, 0xD7FD0),
                            (0xD5CCC, 0xD5D50))
    f.EXTRA_ENDPOINTS[0xF7468] = 0
    assert f.word(0x10A21C + 4 * 9) == 0xCD98C

    for bit in (0, 1):
        for value in (0, 1):
            mask = 1 << bit
            base = 0x84
            before, after = base | ((1 - value) * mask), base | (value * mask)
            packet = f.struct.pack("<4H", 9, bit, value, 0)
            for fifo_full in (False, True):
                setup()
                f.EXTRA_WRITE_RANGES += ((FLAGS, FLAGS + 4),)
                f.put(FLAGS, before)
                f.put(PENDING, 256 if fifo_full else 0)
                call(PRODUCER, (bit, value))
                assert {0xC0AC4, 0xC0AD8} <= f.executed
                assert f.word(FLAGS) == after
                assert f.word(PENDING) == (256 if fifo_full else 1)
                if not fifo_full:
                    assert bytes(f.u.mem_read(PACKET + 8, 8)) == packet
                call(PRODUCER, (bit, value))
                assert 0xC0AC4 not in f.executed and 0xC0AD8 not in f.executed
                if not fifo_full:
                    drain()
                    assert f.word(FLAGS) == after and f.word(PENDING) == 0

            for initial in (before, after):
                setup()
                f.EXTRA_WRITE_RANGES += ((FLAGS, FLAGS + 4),)
                f.put(FLAGS, initial)
                f.put(ACTIVE, 1)
                f.u.mem_write(PACKET, packet)
                call(0xCD8C4, ())
                assert 0xD5CCC in f.executed
                assert f.word(FLAGS) == after and f.word(ACTIVE) == 0
                assert [args for pc, args in f.calls if pc == 0xF7588] == [(0x24, 0, 0, 0)]
    print("PASS CMD09: local immediate writes, full FIFO, idempotent repeats and eight dispatcher contrasts")


def check_direct_flag_writes():
    f.EXTRA_CODE_RANGES += ((0xCE624, 0xCE630), (0xCE7D0, 0xCE7DC))
    for site in (0xCE628, 0xCE7D4):
        for initial in (0x84, 0x86):
            setup()
            f.EXTRA_WRITE_RANGES += ((FLAGS, FLAGS + 4),)
            f.put(FLAGS, initial)
            f.executed.clear()
            f.u.emu_start(site - 4, site + 8, count=64)
            assert f.u.reg_read(f.UC_MIPS_REG_PC) == site + 8
            assert {site, site + 4, SETTER, 0xD7FA8} <= f.executed
            assert f.word(FLAGS) == 0x86 and f.word(PENDING) == 0
    print("PASS direct battle flag writes: four native CMD19/CMD1A tails, delta and idempotence")


def check_battle_cleanup_flags():
    f.EXTRA_CODE_RANGES += ((0xCEC9C, 0xCEE44),)
    f.EXTRA_ENDPOINTS.update({0xD95C8: 0, 0xD8F5C: 0, 0xD8FE4: 0})
    for command, mask, setting in ((0x1C, 3, 0), (0x1D, 1, 1), (0x1E, 1, 0)):
        for initial in (0x84, 0x85, 0x86, 0x87):
            setup()
            f.EXTRA_WRITE_RANGES += ((FLAGS, FLAGS + 4), (0x111C9C, 0x111CA4))
            f.put(FLAGS, initial)
            f.put(ACTIVE, 1)
            f.u.mem_write(PACKET, f.struct.pack("<4H", command, 0, 0, 0))
            call(0xCD8C4, ())
            assert f.word(FLAGS) == (initial & ~mask) | setting
            assert not f.word(ACTIVE)
    print("PASS CMD1C/1D/1E: twelve native flag transitions and neighboring-bit preservation")


def check_ui_flag_64():
    enable(0x48574, 0x48508)
    f.EXTRA_CODE_RANGES += ((0xD626C, 0xD6304),)
    for side in (0, 1):
        for arg in (0, 1, 0xFFFF):
            setup()
            f.EXTRA_WRITE_RANGES += ((0x10C380, 0x10C384),)
            f.put(0x10C380, 0)
            f.put(ACTIVE, 1)
            f.put(0x10D8D0, 0)
            f.u.mem_write(PACKET, f.struct.pack("<4H", side << 15 | 0x5E, arg, 0, 0))
            call(0xCD8C4, ())
            assert [args for pc, args in f.calls if pc == 0xF7588] == [(0x39, side, arg, 0)]
            assert f.word(0x10D8D0) == 1 and f.word(ACTIVE) == 1
            assert call(0x48508, (64,)) == 0
            f.snapshot_queries[0xF75D0] = 1
            call(0xCD8C4, ())
            assert f.word(ACTIVE) == 1 and 0x48574 not in f.executed
            f.snapshot_queries[0xF75D0] = 0
            call(0xCD8C4, ())
            assert f.word(ACTIVE) == 0 and (0x48574 in f.executed) == bool(arg)
            assert call(0x48508, (64,)) == bool(arg)
    print("PASS CMD5E: six UI completion contrasts verified through native key 64 setter and reader")


def check_battle_entry_cleanup():
    f.EXTRA_CODE_RANGES += ((0xCE900, 0xCEAFC),)
    f.EXTRA_ENDPOINTS.update({0xD8F5C: 0, 0xE2354: 0, 0xE0A38: 0, 0xE4E0C: 0})
    from unicorn.mips_const import UC_MIPS_REG_S0

    f.EXTRA_CODE_RANGES += ((0x329AC, 0x329F4),)
    f.NATIVE_HELPERS.discard(0xCD700)
    f.EXTRA_ENDPOINTS[0xCD700] = 0
    for side in (0, 1):
        setup()
        f.u.reg_write(UC_MIPS_REG_S0, side)
        f.calls.clear()
        f.u.emu_start(0x329AC, 0x329F4, count=64)
        assert f.u.reg_read(f.UC_MIPS_REG_PC) == 0x329F4
        assert [args for pc, args in f.calls if pc == 0xCD700] == [
            (0x18 | side << 15, 1, 0, 0), (0x0F | side << 15, 0, 0, 0)]
    for side in (0, 1):
        for optional in (0, 1):
            setup()
            slot = 4
            state = f.BASE + side * 0xFAC
            other = f.BASE + (side ^ 1) * 0xFAC
            f.EXTRA_WRITE_RANGES += ((state + 0x30, state + 0x94), (0x111C6C, 0x111C70),
                                     (0x10C5C8, 0x10C5CC))
            for position in range(5):
                qid = 6310 if position == 0 else 6092
                f.snapshot_queries[(0xDF3F0, (side, position))] = qid
                f.put(state + 0x40 + position * 20, 0x00C00040)
                f.put(other + 0x40 + position * 20, 0x00C00080)
            f.u.mem_write(state + 0x3A, f.struct.pack("<H", 7))
            f.snapshot_queries[0xE2354] = optional
            f.EXTRA_ENDPOINTS[0xE0A38] = lambda uc, args: int(args[:3] == (side, slot, 6777))
            f.EXTRA_ENDPOINTS[0xE4E0C] = 1
            f.put(state + 0x34 + slot * 20, 0)
            f.put(state + 0x3C + slot * 20, 0)
            f.put(0x111C6C, 2)
            f.put(0x10C5C8, 99)
            f.put(ACTIVE, 1)
            f.u.mem_write(PACKET, f.struct.pack("<4H", side << 15 | 0x18, 1, 0, 0))
            call(0xCD8C4, ())
            assert all(f.word(state + 0x40 + i * 20) == 0x40 for i in range(5))
            assert all(f.word(other + 0x40 + i * 20) == 0x00C00080 for i in range(5))
            assert [args[:3] for pc, args in f.calls if pc == 0xD8F5C] == [(7, 6310, 1)]
            assert f.word(state + 0x3C + slot * 20) == optional
            assert f.word(0x111C6C) == 2 and f.word(0x10C5C8) == 0 and not f.word(ACTIVE)
    print("PASS CMD18: four Battle entry cleanup cases, side isolation and temporary phase restore")


def check_chain_depth_presentation():
    enable(0x48508, 0x48574, 0x48640)
    f.EXTRA_CODE_RANGES += ((0xD5F60, 0xD5FF4), (0x4B5C4, 0x4B60C), (0x48640, 0x48688))
    f.NATIVE_HELPERS.discard(0xCD700)
    f.EXTRA_ENDPOINTS[0xCD700] = 0
    assert f.word(0x10A21C + 4 * 0x12) == 0xCDA1C
    for side in (0, 1):
        for old in (0, 3, 5):
            setup()
            key37 = 0x10C2AC + 4 * 37
            f.EXTRA_WRITE_RANGES += ((key37, key37 + 4),)
            f.put(key37, old)
            slot = 4
            f.u.mem_write(0x10CCE2, bytes((slot << 1 | side,)))
            f.u.reg_write(f.UC_MIPS_REG_V0, 0)
            f.u.reg_write(f.UC_MIPS_REG_A2, 2)
            f.calls.clear()
            f.u.emu_start(0x4B5C4, 0x4B60C, count=64)
            assert f.u.reg_read(f.UC_MIPS_REG_PC) == 0x4B60C
            packet = [(0x12 | side << 15, slot, 3, 0)]
            assert [args for pc, args in f.calls if pc == 0xCD700] == packet
            f.u.mem_write(PACKET, f.struct.pack("<4H", *packet[0]))
            f.put(ACTIVE, 1)
            f.put(0x10D8D0, 0)
            call(0xCD8C4, ())
            assert [args for pc, args in f.calls if pc == 0xF7588] == [(0x2E, side, slot, 3)]
            assert f.word(key37) == max(old, 3)
            assert (0x4866C in f.executed) == (old < 3)
            for busy in (1, 0):
                f.snapshot_queries[0xF75D0] = busy
                call(0xCD8C4, ())
                assert f.word(ACTIVE) == busy and 0x48640 not in f.executed
                assert not any(pc == 0xF7588 for pc, _ in f.calls)
    print("PASS CMD12: six native chain-depth presentation and maximum-counter contrasts")


def check_field_environment():
    f.EXTRA_CODE_RANGES += ((0xD5E68, 0xD5EE8), (0xE411C, 0xE415C))
    for card in (0, 4340, 5387):
        setup()
        f.EXTRA_WRITE_RANGES += ((0x110450, 0x110454),)
        f.put(0x110450, 0)
        f.put(ACTIVE, 1)
        f.put(0x10D8D0, 0)
        f.u.mem_write(PACKET, f.struct.pack("<4H", 0x14, card, 1, 0))
        call(0xCD8C4, ())
        assert {0xCDA3C, 0xD5E88} <= f.executed
        assert f.word(0x110450) == card
        assert [args for pc, args in f.calls if pc == 0xF7588] == [(6, card, 0, 0)]
        assert call(0xE411C, (4340,)) == (card != 0)
        assert call(0xE411C, (5387,)) == (card == 5387)
        for busy in (1, 0):
            f.snapshot_queries[0xF75D0] = busy
            call(0xCD8C4, ())
            assert f.word(ACTIVE) == busy
            assert f.word(0x110450) == card
            assert [args for pc, args in f.calls if pc == 0xF7588] == (
                [] if busy else [(0x24, 0, 0, 0)])
    print("PASS CMD14: environment clear, Umi and Legendary Ocean alias with native lookup")


def check_card_local_counter():
    enable(0xDF1D4)
    f.EXTRA_CODE_RANGES += ((0xD466C, 0xD487C), (0xDF1D4, 0xDF294))
    f.EXTRA_ENDPOINTS.update({0xFC1F0: 1, 0xDEDA4: 2})
    for side in (0, 1):
        for increment, reveal_index, expected in ((0, 0, 0), (1, 0, 8), (1, 2, 7)):
            setup()
            slot = 4
            field = f.BASE + side * 0xFAC + 0x30 + slot * 20
            f.put(field, f.descriptor(258 + side))
            f.put(field + 12, 7)
            f.put(field - 20, f.descriptor(260 + side))
            f.put(field - 8, 41)
            f.EXTRA_WRITE_RANGES += ((field, field + 20),)
            f.snapshot_queries[(0xDF3F0, (side, slot))] = 6092
            f.u.mem_write(PACKET, f.struct.pack("<4H", side << 15 | 0x3B, slot,
                                                 increment, reveal_index))
            f.put(ACTIVE, 1)
            f.put(0x10D8D0, 0)
            call(0xCD8C4, ())
            assert f.word(field + 12) == expected
            assert f.word(field - 8) == 41
            assert (0xD47A4 in f.executed) == (expected == 8)
            assert (0xD4840 in f.executed) == (expected == 0)
            if reveal_index:
                assert [args for pc, args in f.calls if pc == 0xF7588] == [(0x23, 0x1000 | side, 2, 2)]
            if increment:
                f.snapshot_queries[0xF75D0] = 0
                call(0xCD8C4, ())
                assert f.word(field + 12) == expected and not f.word(ACTIVE)
    print("PASS CMD3B: six increment, reset and off-field UI contrasts with same-ID neighbor")


def check_card_local_counter_expiry():
    from unicorn.mips_const import UC_MIPS_REG_S0, UC_MIPS_REG_S1, UC_MIPS_REG_S2

    f.EXTRA_CODE_RANGES += ((0x3DB14, 0x3DB5C), (0x3DB78, 0x3DBBC), (0xC4EBC, 0xC4F70))
    f.NATIVE_HELPERS.discard(0xCD700)
    f.EXTRA_ENDPOINTS.update({0xCD700: 0, 0xCA12C: 0, 0xFC1F0: 1})
    for side in (0, 1):
        for start, stop, threshold in ((0x3DB14, 0x3DB5C, 3), (0x3DB78, 0x3DBBC, 2)):
            for before in (threshold - 2, threshold - 1, threshold):
                setup()
                slot = 4
                field = f.BASE + side * 0xFAC + 0x30 + slot * 20
                f.put(field, f.descriptor(258))
                f.put(field + 12, before)
                f.EXTRA_WRITE_RANGES += ((field, field + 20),)
                f.snapshot_queries[(0xDF3F0, (side, slot))] = 6092
                f.u.reg_write(f.UC_MIPS_REG_SP, f.STACK)
                f.u.reg_write(UC_MIPS_REG_S0, side)
                f.u.reg_write(f.UC_MIPS_REG_A0, side)
                f.u.reg_write(UC_MIPS_REG_S1, 0)
                f.u.reg_write(UC_MIPS_REG_S2, slot)
                f.calls.clear()
                f.u.emu_start(start, stop, count=500)
                assert f.u.reg_read(f.UC_MIPS_REG_PC) == stop
                enqueue = [args for pc, args in f.calls if pc == 0xCD700]
                assert enqueue == [(0x3B | side << 15, slot, 1, 0)]
                assert [args for pc, args in f.calls if pc == 0xCA12C] == (
                    [(side, slot, 0, 0)] if before + 1 == threshold else [])
                assert f.word(field + 12) == before

                replacement = f.descriptor(511)
                f.put(field, replacement)
                f.put(field + 12, 9)
                f.u.mem_write(PACKET, f.struct.pack("<4H", *enqueue[0]))
                f.put(ACTIVE, 1)
                f.put(0x10D8D0, 0)
                call(0xCD8C4, ())
                assert f.word(field) == replacement and f.word(field + 12) == 10
    print("PASS CMD3B: twelve End Phase threshold and replacement-instance contrasts")


if __name__ == "__main__":
    run()
    check_direct_flag_writes()
    check_battle_cleanup_flags()
    check_ui_flag_64()
    check_battle_entry_cleanup()
    check_chain_depth_presentation()
    check_field_environment()
    check_card_local_counter()
    check_card_local_counter_expiry()
