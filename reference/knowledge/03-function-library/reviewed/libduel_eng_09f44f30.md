# CleanCoveredMonsterRecordClasses

`libduel_eng:09f44f30` | `0xD9730` | historical_original_mips

## Observed contract

Walk record list of occupied slot, selecting types 2,3,7,9 for D8AE0 unlink.

## ABI

Field player/slot in documented path.

## Writes and side effects

Record list via unlink.

## Counterexamples and limits

Duration and every removal reason not established; initial direct cleanup tested with leaf controlled, later native unlink tested.

## Dependencies

`libduel_eng:09f442e0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_6550_BONUS_READER.md`, lines 1–45 (# 5G10.199–200 — Accumulatore ATK e selezione per la pulizia).
- Source SHA-256: `33e62de04662672e578cc13ff9b72fe6b359eb7166d93c2836430abd7381f338`.
- Historical tests: tests/test_native_g1_bonus_reader_mips.py; tests/test_native_g1_bonus_unlink_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
