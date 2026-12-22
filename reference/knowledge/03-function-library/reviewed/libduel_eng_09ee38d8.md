# ResolveRevalidatedFieldTarget

`libduel_eng:09ee38d8` | `0x780D8` | historical_original_mips

## Observed contract

Read first operand with A3174, dispatch registry predicate through 48F78, then call CA1AC when accepted.

## ABI

Observed resolution context.

## Writes and side effects

Downstream destruction request.

## Counterexamples and limits

Changing key, metadata or emptying slot rejects before predicate. Shared effect semantics require card-specific review.

## Dependencies

`libduel_eng:09f0e974`, `libduel_eng:09eb4778`, `libduel_eng:09f359ac`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SAKURETSU_CALLBACKS.md`, lines 1–56 (# 5G10.213–215 — Armatura Sakuretsu dal registro al bersaglio).
- Source SHA-256: `051e7f5e0906efed52d068bafa41ce35b1dd96b750fd1e2d21345e9e90d5c4e8`.
- Historical tests: tests/test_native_sakuretsu_callbacks_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
