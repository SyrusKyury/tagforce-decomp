# PermuteDeckDescriptors

`libduel_eng:09f4af94` | `0xDF794` | historical_original_mips

## Observed contract

Mask player to one bit and iterate from count-1 down to zero, selecting bounded index and swapping full four-byte descriptors.

## ABI

a0 player

## Writes and side effects

Deck array at player base+0x3A0; RNG via 478B8.

## Counterexamples and limits

No guarantee for malformed counts; preserves identity by swapping complete descriptor.

## Dependencies

`libduel_eng:09eb30b8`, `libduel_eng:09f49e50`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_DECK_SHUFFLE_CONSUMER.md`, lines 10–35 (## Verified chain and fields).
- Source SHA-256: `10022251bde8ebedc2086ab70768ae0827efb779262e45ab294429472785dc53`.
- Historical tests: tests/test_native_shuffle_consumer_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
