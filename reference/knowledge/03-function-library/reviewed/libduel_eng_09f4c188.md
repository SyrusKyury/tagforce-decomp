# FindSpellTrapOrFieldIndex

`libduel_eng:09f4c188` | `0xE0988` | historical_original_mips

## Observed contract

Scan positions 5..10 inclusive, return first matching positive effective ID with nonzero eligibility halfword, or 0xFFFFFFFF.

## ABI

Observed player and card ID query; return position or 0xFFFFFFFF.

## Writes and side effects

No writes described.

## Counterexamples and limits

Unlike other count queries, does not consult the same exclusion mask/flag gates.

## Dependencies

`libduel_eng:09f4abf0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 51–59 (## 131 — E0988 returns first index or FFFFFFFF).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_field_index_mips.py (75 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
