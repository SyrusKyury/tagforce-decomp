# SakuretsuAttackerCandidatePredicate

`libduel_eng:09ec29a0` | `0x571A0` | historical_original_mips

## Observed contract

Accept only appropriate opposing live monster slot matching battle side/slot, subject to two native helper responses.

## ABI

slot1 context, candidate player, candidate position.

## Writes and side effects

No writes described.

## Counterexamples and limits

57270 and 5728C controlled in replay; no generic trap timing or battle context creation proof.

## Dependencies

`libduel_eng:09ec2a70`, `libduel_eng:09ec2a8c`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SAKURETSU_CALLBACKS.md`, lines 1–56 (# 5G10.213–215 — Armatura Sakuretsu dal registro al bersaglio).
- Source SHA-256: `051e7f5e0906efed52d068bafa41ce35b1dd96b750fd1e2d21345e9e90d5c4e8`.
- Historical tests: tests/test_native_sakuretsu_callbacks_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
