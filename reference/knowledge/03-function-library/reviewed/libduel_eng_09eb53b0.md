# InsertEffectContext

`libduel_eng:09eb53b0` | `0x49BB0` | historical_original_mips

## Observed contract

For mode 0, append a zeroed 24-byte pending context, preserve packed fields, physical key and opaque payload, and increment pending count.

## ABI

a0 mode; a1 packed request; a2 key; a3 payload (mode 0 observed)

## Writes and side effects

Pending base 0x10C9E0, count 0x10CE70; active count unchanged in mode 0.

## Counterexamples and limits

Mode 1, deferred transport, malformed capacity and full scheduler require separate review. Serial normalization may run again.

## Dependencies

`libduel_eng:09f4a5a4`, `libduel_eng:09f62e44`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_REGISTRY_LOOKUP_AND_DRAW_QUEUE.md`, lines 38–74 (## Admission to actual pending queue).
- Source SHA-256: `4d5441da395dec89ebcf5b05b6114a8a9a19c735023a0378f67cd2e6f26ed728`.
- Historical tests: tests/test_native_watapon_queue_insertion_mips.py; tests/test_native_serial_normalization_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
