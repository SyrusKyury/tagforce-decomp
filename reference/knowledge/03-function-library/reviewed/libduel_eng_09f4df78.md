# CheckZoneRestrictionRecords

`libduel_eng:09f4df78` | `0xE2778` | historical_original_mips

## Observed contract

Scan both sides for native linked tag6 restrictions; tested original IDs 6126/5170 can inhibit destination mask under eligible source state.

## ABI

destination player/slot in observed E2AC4 path.

## Writes and side effects

No general write set established.

## Counterexamples and limits

Only bounded monster path; S/T branch and other inhibition paths not verified.

## Dependencies

`libduel_eng:09f4abf0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`, lines 36–55 (## 140 — slot availability includes native reservations and ongoing effects).
- Source SHA-256: `e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d`.
- Historical tests: tests/native_constructor_cases.py (110 combined gate cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
