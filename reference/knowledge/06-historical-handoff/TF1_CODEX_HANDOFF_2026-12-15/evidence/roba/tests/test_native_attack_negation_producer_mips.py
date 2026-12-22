#!/usr/bin/env python3
"""Original resolve callbacks and the native command 0x20 producer."""
import native_after_move_cases as native

f = native.f
CONTEXT = 0x201400


def run():
    f.EXTRA_CODE_RANGES += ((0x85064, 0x85224),)
    cases = 0
    for side in (0, 1):
        for slot in (0, 4):
            for card in (5124, 5994, 4992):
                for mode in ('valid', 'inactive', 'blocked', 'stale'):
                    native.setup()
                    f.EXTRA_ENDPOINTS.update({
                        0xA3174: int(mode != 'stale'), 0xA30AC: side | (slot << 8),
                        0xE7FD8: int(mode == 'blocked'), 0xCD700: 0,
                        0xEEA04: 1200, 0xBD388: 0, 0xBE1CC: 0,
                    })
                    f.put(0x110444, 2)
                    f.put(CONTEXT, card | ((1 - side) << 16))
                    record = f.BASE + side * 0xFAC + slot * 20
                    f.u.mem_write(record + 0x38, f.struct.pack('<H', int(mode != 'inactive')))
                    assert native.call(0x85064, (CONTEXT,)) == 0
                    queued = [args for addr, args in f.calls if addr == 0xCD700]
                    expected = [(0x20 | (side << 15), slot, 0, 0)]
                    assert queued == (expected if card != 4992 and mode == 'valid' else [])
                    cases += 1
    print(f'PASS 5G10.417: {cases} original attack response resolve cases')


def run_consumer():
    f.EXTRA_CODE_RANGES += ((0xCDAFC, 0xCDB04), (0xCEE7C, 0xCEF30),
                            (0xE7400, 0xE74F4))
    assert f.word(0x10A21C + 0x20 * 4) == 0xCDAFC
    for side in (0, 1):
        for slot in (0, 4):
            for status in (0, 1 << 22, 1 << 21):
                native.setup()
                record = f.BASE + side * 0xFAC + slot * 20
                f.EXTRA_WRITE_RANGES += ((record + 0x40, record + 0x44),
                                         (0x111C9C, 0x111CA4), (0x110444, 0x110448),
                                         (0x10D8CC, 0x10D8D0))
                f.EXTRA_ENDPOINTS.update({0xDF3F0: 6123, 0xF7588: 0})
                f.put(0x10D0C0, 0x20 | (side << 15) | (slot << 16))
                f.put(0x111C7C, 0)
                f.put(0x110444, 3)
                f.put(0x10D8CC, 1)
                f.put(record + 0x40, status)
                native.call(0xCEE7C, ())
                expected = status | (1 << 21) | (1 << (23 if status & (1 << 22) else 22))
                assert f.word(record + 0x40) == expected
                assert f.word(0x111C9C) == 11 and f.word(0x111CA0) == 0
                assert f.word(0x110444) == 1 and f.word(0x10D8CC) == 0
                assert any(pc == 0xDF3F0 and args[:2] == (side, slot) for pc, args in f.calls)
    print('PASS 5G10.418: 12 original command 0x20 consumer cases')


def run_alternate_consumer():
    f.EXTRA_CODE_RANGES += ((0xCEAFC, 0xCEC70),)
    assert f.word(0x10A21C + 0x1B * 4) == 0xCDAAC
    assert f.word(0xCDAAC) == 0x0C033ABF
    for side in (0, 1):
        for slot in (0, 4):
            for mode in (0, 1, 2):
                native.setup()
                record = f.BASE + side * 0xFAC + slot * 20
                f.EXTRA_WRITE_RANGES += ((record + 0x40, record + 0x44),
                                         (0x10D8CC, 0x10D8D0))
                f.EXTRA_ENDPOINTS[0xDF3F0] = 6123
                f.put(0x10D0C0, 0x1B | (side << 15) | (slot << 16))
                f.put(0x10D0C4, mode)
                f.put(0x10D8CC, 1)
                f.put(record + 0x40, 1 << 22)
                native.call(0xCEAFC, ())
                assert f.word(record + 0x40) == (0 if not mode else 7 << 21)
                assert (0xE7400 in f.executed) == bool(mode)
                assert f.word(0x10D8CC) == 0
    print('PASS 5G10.420: 12 original command 0x1B marking and clearing cases')


if __name__ == '__main__':
    run()
    run_consumer()
    run_alternate_consumer()
