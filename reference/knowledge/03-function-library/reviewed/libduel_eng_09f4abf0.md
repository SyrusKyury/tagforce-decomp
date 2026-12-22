# ReadEffectiveFieldCardId

`libduel_eng:09f4abf0` | `0xDF3F0` | historical_original_mips

## Observed contract

Read low13 descriptor ID, with monster-slot exceptions and inherited ID lookup for specific original IDs.

## ABI

player, position; return effective ID.

## Writes and side effects

No writes described.

## Counterexamples and limits

Not always printed ID; DB098/E42EC were controlled in isolated cases; positions >=5 bypass monster identity exceptions.

## Dependencies

`libduel_eng:09f46898`, `libduel_eng:09f4faec`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 113–124 (## 137 — DF3F0 is an effective-ID getter, not always the printed ID).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_effective_id_mips.py (130 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
