# FindLinkedRuleRecordByTag

`libduel_eng:09f4631c` | `0xDAB1C` | historical_original_mips

## Observed contract

Follow eight-byte linked records by 16-bit head/next index; match rule ID and low-nibble tag <6; return first pointer or zero.

## ABI

head, rule ID, tag; r2 pointer or zero.

## Writes and side effects

No writes described.

## Counterexamples and limits

High tag nibble ignored. No cycle detection, arbitrary-head safety or allocation bounds established.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 125–136 (## 138 — DAB1C traverses linked eight-byte records).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_record_query_mips.py (201 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
