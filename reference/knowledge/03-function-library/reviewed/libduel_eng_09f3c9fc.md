# ConsumeFieldFaceToggleCommand

`libduel_eng:09f3c9fc` | `0xD11FC` | historical_original_mips

## Observed contract

In documented command 0x35 phase2, wait for ready state, toggle face halfword when packet flag zero; on newly covered monster invoke cleanup.

## ABI

Active native packet/state.

## Writes and side effects

Face state and conditional record list cleanup.

## Counterexamples and limits

Reverse transition does not recreate records. Only documented phase/flag branches; actual UI pending.

## Dependencies

`libduel_eng:09f44f30`, `libduel_eng:09f62dd0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_6550_BONUS_READER.md`, lines 46–74 (## 5G10.202 — Copertura tramite il comando originale).
- Source SHA-256: `33e62de04662672e578cc13ff9b72fe6b359eb7166d93c2836430abd7381f338`.
- Historical tests: tests/test_native_g1_cover_bonus_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
