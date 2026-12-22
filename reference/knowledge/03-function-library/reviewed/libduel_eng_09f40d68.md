# ConsumeDeckShuffleCommand

`libduel_eng:09f40d68` | `0xD5568` | historical_original_mips

## Observed contract

Read player bit and seed halves, request UI in phase0 for decks with >=2 cards, wait for ready phase1, install seed, permute deck and clear active flag.

## ABI

Active command 0x54; global state.

## Writes and side effects

Deck descriptors, RNG seed 0x111C58, active flag and phase.

## Counterexamples and limits

Phase1 remains 1; direct replay repeats shuffle. UI endpoints controlled; no random-uniformity claim.

## Dependencies

`libduel_eng:09f4af94`, `libduel_eng:09f62d88`, `libduel_eng:09f62dd0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_DECK_SHUFFLE_CONSUMER.md`, lines 10–35 (## Verified chain and fields).
- Source SHA-256: `10022251bde8ebedc2086ab70768ae0827efb779262e45ab294429472785dc53`.
- Historical tests: tests/test_native_shuffle_consumer_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
