# CountEffectiveCardIdBothSides

`libduel_eng:09f4c704` | `0xE0F04` | historical_original_mips

## Observed contract

Count matching effective card IDs in native classification-selected slots on both sides, using raw slot eligibility and exclusion mask.

## ABI

Card ID; return count, not Boolean.

## Writes and side effects

No writes described in the tested query.

## Counterexamples and limits

Halfword eligibility is bitwise, not simply face-up/active. Classifier imports controlled, effective-ID getter controlled in isolated test and original in later integration.

## Dependencies

`libduel_eng:09f67950`, `libduel_eng:09f67908`, `libduel_eng:09f4abf0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 33–50 (## 130 — E0F04 returns a count over both players).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_global_count_mips.py (530 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
