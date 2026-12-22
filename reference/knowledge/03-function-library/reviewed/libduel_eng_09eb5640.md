# AdmitAndQueueEffectRequest

`libduel_eng:09eb5640` | `0x49E40` | historical_original_mips

## Observed contract

Normalize low-halfword serial 0/1 when needed, evaluate admission, insert only if admitted, and return Boolean 1/0.

## ABI

a0 packed request; a1 serial parameter; a2 opaque payload; r2 Boolean

## Writes and side effects

May insert into pending queue via 49BB0.

## Counterexamples and limits

Not a completion receipt; invalid high bits can bypass normalization but truncate to nine bits. Alternate routing and real allocator not covered by the bounded tests.

## Dependencies

`libduel_eng:09f4a5a4`, `libduel_eng:09ed12e0`, `libduel_eng:09eb53b0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_REGISTRY_LOOKUP_AND_DRAW_QUEUE.md`, lines 38–74 (## Admission to actual pending queue).
- Source SHA-256: `4d5441da395dec89ebcf5b05b6114a8a9a19c735023a0378f67cd2e6f26ed728`.
- Historical tests: tests/test_native_watapon_queue_insertion_mips.py; tests/test_native_serial_normalization_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
