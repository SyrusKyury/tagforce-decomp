# CountCandidateDelta

`libduel_eng:09f24428` | `0xB8C28` | historical_original_mips

## Observed contract

Lookup and invoke native candidate callback; return count delta and restore saved count.

## ABI

Requesting player, effect ID (low 16 bits), parameter (registry ABI).

## Writes and side effects

Writes candidate arrays even when saved count is restored.

## Counterexamples and limits

Not a pure query. At saturation callback can overwrite slot 511 without increasing count.

## Dependencies

`libduel_eng:09f24358`, `libduel_eng:09f240b4`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_G1_CONDITION_QUERIES.md`, lines 37–65 (## 182 — candidate delta and original GY enumeration, 96 cases).
- Source SHA-256: `a667856391b8d4f0c67c283ac98d84b090ddd6d4850adf44cd871ccc7e9ed344`.
- Historical tests: tests/test_native_g1_condition_candidates_mips.py (96 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
