# SelectSakuretsuBattleOperand

`libduel_eng:09f10188` | `0xA4988` | historical_original_mips

## Observed contract

Pass battle player and slot to native A2EAC for persistence of selected physical target.

## ABI

slot4 callback ABI.

## Writes and side effects

Operand context and selected-operand command via downstream helpers.

## Counterexamples and limits

This is a specific native callback path, not universal target selection.

## Dependencies

`libduel_eng:09f0e6ac`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SAKURETSU_CALLBACKS.md`, lines 1–56 (# 5G10.213–215 — Armatura Sakuretsu dal registro al bersaglio).
- Source SHA-256: `051e7f5e0906efed52d068bafa41ce35b1dd96b750fd1e2d21345e9e90d5c4e8`.
- Historical tests: tests/test_native_sakuretsu_callbacks_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
