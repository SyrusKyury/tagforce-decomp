# ResetAndEnumerateCandidates

`libduel_eng:09f243c8` | `0xB8BC8` | historical_original_mips

## Observed contract

Reset candidate count to zero and dispatch original enumerator, keeping the resulting count.

## ABI

Requesting player, effect ID, effect-specific parameter (registry ABI).

## Writes and side effects

Count 0x10D8E8 and candidate storage via callback.

## Counterexamples and limits

Different from B8C28 save/delta/restore; callback-specific legality not generalized.

## Dependencies

`libduel_eng:09f24358`, `libduel_eng:09f240b4`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SELECTION_OPERANDS_AND_FIFO.md`, lines 71–92 (## 191 — actual initializer and catalog callback:12 cases).
- Source SHA-256: `0033657e52b98b5df4e2741451b3b3813f5ae2b138234bd5bf554eca058c2185`.
- Historical tests: tests/test_native_g1_selection_initializer_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
