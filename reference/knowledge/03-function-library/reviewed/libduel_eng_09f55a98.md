# CountHandImportedPropertyMatches

`libduel_eng:09f55a98` | `0xEA298` | historical_original_mips

## Observed contract

Count hand descriptors whose imported comparison FC148 returns nonzero.

## ABI

player (masked to one bit), query (narrowed to 16 bits); return count.

## Writes and side effects

No writes described.

## Counterexamples and limits

FC148 is not proven to be simple equality; classification provider controlled.

## Dependencies

`libduel_eng:09f67948`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 70–79 (## 133 — EA298 counts successful imported comparisons in Hand).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_hand_count_mips.py (33 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
