# RequestSingleFieldSlotDestruction

`libduel_eng:09f359ac` | `0xCA1AC` | historical_original_mips

## Observed contract

Query E8290, forward mask for the requested slot to CA0C0, and return one when requested bit remains in result.

## ABI

player and slot on documented helper route.

## Writes and side effects

Downstream movement request.

## Counterexamples and limits

E8290 and CA0C0 controlled in initial callback replay; subsequent masked movement/consumer tests are separate.

## Dependencies

`libduel_eng:09f53a90`, `libduel_eng:09f358c0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SAKURETSU_CALLBACKS.md`, lines 1–56 (# 5G10.213–215 — Armatura Sakuretsu dal registro al bersaglio).
- Source SHA-256: `051e7f5e0906efed52d068bafa41ce35b1dd96b750fd1e2d21345e9e90d5c4e8`.
- Historical tests: tests/test_native_sakuretsu_callbacks_mips.py; tests/test_native_sakuretsu_masked_movement_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
