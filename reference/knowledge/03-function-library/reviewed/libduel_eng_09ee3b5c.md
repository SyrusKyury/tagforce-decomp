# ResolveThroughSharedTargetHelper

`libduel_eng:09ee3b5c` | `0x7835C` | historical_original_mips

## Observed contract

Invoke 780D8 and return zero. In documented Sakuretsu case the helper revalidates the target before requesting destruction.

## ABI

slot0 current, previous context.

## Writes and side effects

Via called helper.

## Counterexamples and limits

Shared callback: do not name it only for Sakuretsu or assert the same card behavior for all registered IDs.

## Dependencies

`libduel_eng:09ee38d8`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SAKURETSU_CALLBACKS.md`, lines 1–56 (# 5G10.213–215 — Armatura Sakuretsu dal registro al bersaglio).
- Source SHA-256: `051e7f5e0906efed52d068bafa41ce35b1dd96b750fd1e2d21345e9e90d5c4e8`.
- Historical tests: tests/test_native_sakuretsu_callbacks_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
