# BuildNativeSummonAction

`libduel_eng:09e8d1d8` | `0x219D8` | historical_original_mips

## Observed contract

Find native destination slot; reject before writes if unavailable; build 28-byte action record with card ID, key, flags and face/policy state and forward to submission.

## ABI

Shared constructor; register contract in source/fixture; 21BE4 selects policy2.

## Writes and side effects

Action record at 0x10D0A4; downstream submission.

## Counterexamples and limits

213DC controlled in isolated test; origin flags and source zone are not a definitive summon-method classification.

## Dependencies

`libduel_eng:09f4e500`, `libduel_eng:09f4c704`, `libduel_eng:09f4a214`, `libduel_eng:09e8cbdc`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`, lines 91–116 (## 143 — original constructor with original slot/locator/field-rule query).
- Source SHA-256: `e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d`.
- Historical tests: tests/native_constructor_cases.py (66 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
