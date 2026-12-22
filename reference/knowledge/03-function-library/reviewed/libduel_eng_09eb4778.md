# RevalidateCandidatePredicate

`libduel_eng:09eb4778` | `0x48F78` | historical_original_mips

## Observed contract

Reinvoke the registry candidate predicate at resolution-time on the documented selected-target path.

## ABI

context, player, position (slot1 ABI).

## Writes and side effects

Global revalidation marker behavior requires historical selector cross-check; predicate may write.

## Counterexamples and limits

Call occurs only after operand authentication on Sakuretsu path. Do not treat callback as pure.

## Dependencies

`libduel_eng:09eb4574`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SAKURETSU_CALLBACKS.md`, lines 1–56 (# 5G10.213–215 — Armatura Sakuretsu dal registro al bersaglio).
- Source SHA-256: `051e7f5e0906efed52d068bafa41ce35b1dd96b750fd1e2d21345e9e90d5c4e8`.
- Historical tests: tests/test_native_sakuretsu_callbacks_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
