# CountOccupiedMonsterRecords

`libduel_eng:09f4db54` | `0xE2354` | historical_original_mips

## Observed contract

Count nonzero 13-bit IDs in five monster slots; no activation, classifier or global exclusion filters.

## ABI

player; return occupied count.

## Writes and side effects

No writes described.

## Counterexamples and limits

Not a legal summon capacity check; ignores occupied S/T/field slots.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 90–98 (## 135 — E2354 counts occupied Monster records without activation filters).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_occupied_count_mips.py (128 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
