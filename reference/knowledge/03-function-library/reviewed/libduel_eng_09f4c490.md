# CountEffectiveCardIdOnSide

`libduel_eng:09f4c490` | `0xE0C90` | historical_original_mips

## Observed contract

Count matching eligible effective IDs on one side, using a position exclusion for monster and ordinary S/T loops.

## ABI

player, card ID, excluded index; return count.

## Writes and side effects

No writes described.

## Counterexamples and limits

Dedicated field slot10 does not check the exclusion index; count not a physical subject identity.

## Dependencies

`libduel_eng:09f4abf0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 60–69 (## 132 — E0C90 counts for one side with an index exclusion).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_player_count_mips.py (531 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
