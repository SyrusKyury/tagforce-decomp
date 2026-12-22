# ResolveAndValidateFieldOperand

`libduel_eng:09f0e974` | `0xA3174` | historical_original_mips

## Observed contract

On the documented path, read persisted operand and compare physical key and metadata with current field slot before accepting.

## ABI

Effect context, operand index, optional output coordinate (historical selector report).

## Writes and side effects

Optional output coordinate; exact global write set not frozen.

## Counterexamples and limits

Same printed ID is insufficient; changed metadata or empty slot rejects. No universal stale-reference safety promise.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SAKURETSU_CALLBACKS.md`, lines 1–56 (# 5G10.213–215 — Armatura Sakuretsu dal registro al bersaglio).
- Source SHA-256: `051e7f5e0906efed52d068bafa41ce35b1dd96b750fd1e2d21345e9e90d5c4e8`.
- Historical tests: tests/test_native_sakuretsu_callbacks_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
