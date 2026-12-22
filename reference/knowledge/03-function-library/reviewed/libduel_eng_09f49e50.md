# SwapDescriptorWords

`libduel_eng:09f49e50` | `0xDE650` | historical_original_mips

## Observed contract

Swap two full 32-bit words via COP1 load/store, including final delay-slot store.

## ABI

a0/a1 word addresses (observed call path).

## Writes and side effects

Both addressed words.

## Counterexamples and limits

No floating-point arithmetic; use a model with FPU support. Aliasing tested; arbitrary invalid pointers not tested.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_DECK_SHUFFLE_CONSUMER.md`, lines 10–35 (## Verified chain and fields).
- Source SHA-256: `10022251bde8ebedc2086ab70768ae0827efb779262e45ab294429472785dc53`.
- Historical tests: tests/test_native_shuffle_consumer_mips.py (40 direct swap cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
