# AdvanceDuelRandomState

`libduel_eng:09eb3084` | `0x47884` | historical_original_mips

## Observed contract

Update seed=(seed*0x343FD+0x269EC3) modulo 2^32; return bits 16–30.

## ABI

Global seed; r2 15-bit result.

## Writes and side effects

0x111C58 RNG seed.

## Counterexamples and limits

Not a pure read; no random-uniformity claim.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_DECK_SHUFFLE_CONSUMER.md`, lines 10–35 (## Verified chain and fields).
- Source SHA-256: `10022251bde8ebedc2086ab70768ae0827efb779262e45ab294429472785dc53`.
- Historical tests: tests/test_native_shuffle_consumer_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
