# HasFieldRecordOfRuleAndTag

`libduel_eng:09f4679c` | `0xDAF9C` | historical_original_mips

## Observed contract

Read 16-bit list head from slot and call DAB1C with head, requested rule ID and tag; normalize pointer to Boolean.

## ABI

player, position, requested rule and tag (observed forwarding).

## Writes and side effects

No writes described.

## Counterexamples and limits

Standalone fixture stub can return nonzero even for head0; real traversal tested separately.

## Dependencies

`libduel_eng:09f4631c`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 80–89 (## 134 — DAF9C forwards a field record head to its filter).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_position_filter_mips.py (60 cases); record query integration

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
