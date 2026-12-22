# BoundedDuelRandom

`libduel_eng:09eb30b8` | `0x478B8` | historical_original_mips

## Observed contract

Return (bound * next random value) >>15 using low32-bit product.

## ABI

a0 bound; r2 scaled value.

## Writes and side effects

RNG state via 47884.

## Counterexamples and limits

Tested bounds <=80; do not generalize overflow behavior.

## Dependencies

`libduel_eng:09eb3084`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_DECK_SHUFFLE_CONSUMER.md`, lines 10–35 (## Verified chain and fields).
- Source SHA-256: `10022251bde8ebedc2086ab70768ae0827efb779262e45ab294429472785dc53`.
- Historical tests: tests/test_native_shuffle_consumer_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
