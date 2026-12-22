# EnterPolicy2SummonConstructor

`libduel_eng:09e8d3e4` | `0x21BE4` | historical_original_mips

## Observed contract

Forward caller flags and select native policy2 before entering 219D8.

## ABI

Observed a3 flags passed in t0; selects policy2.

## Writes and side effects

See 219D8 writes.

## Counterexamples and limits

Request construction, not arrival or method proof.

## Dependencies

`libduel_eng:09e8d1d8`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`, lines 91–116 (## 143 — original constructor with original slot/locator/field-rule query).
- Source SHA-256: `e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d`.
- Historical tests: tests/native_constructor_cases.py (66 constructor cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
