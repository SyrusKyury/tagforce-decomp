# CheckMonsterZoneAvailable

`libduel_eng:09f4e2c4` | `0xE2AC4` | historical_original_mips

## Observed contract

Reject occupied slot, check battle reservations, then call E2778 for native inhibition.

## ABI

player and monster slot (tested 0..4).

## Writes and side effects

No general write set established.

## Counterexamples and limits

Other slot classes, restrictions and complete summon legality not proven.

## Dependencies

`libduel_eng:09f4df78`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`, lines 36–55 (## 140 — slot availability includes native reservations and ongoing effects).
- Source SHA-256: `e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d`.
- Historical tests: tests/native_constructor_cases.py (110 cases; wrapper in report)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
