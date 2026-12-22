# EnumerateOppositeGraveyardFor6550

`libduel_eng:09f21cdc` | `0xB64DC` | historical_original_mips

## Observed contract

Enumerate opposite player graveyard entries whose imported classification equals 22; append coordinates using B88B4.

## ABI

Enumerator callback: requesting player, effect ID, parameter.

## Writes and side effects

Candidate storage via B88B4.

## Counterexamples and limits

Classification provider FC0F0 was controlled; literal 22 is not generalized to every selector.

## Dependencies

`libduel_eng:09f240b4`, `libduel_eng:09f678f0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_G1_CONDITION_QUERIES.md`, lines 37–65 (## 182 — candidate delta and original GY enumeration, 96 cases).
- Source SHA-256: `a667856391b8d4f0c67c283ac98d84b090ddd6d4850adf44cd871ccc7e9ed344`.
- Historical tests: tests/test_native_g1_condition_candidates_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
