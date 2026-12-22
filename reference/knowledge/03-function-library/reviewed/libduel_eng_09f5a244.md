# ReadCalculatedDefense

`libduel_eng:09f5a244` | `0xEEA44` | historical_original_mips

## Observed contract

Call original EB5A8 into stack output buffer and return calculated DEF.

## ABI

player, slot; return selected statistic.

## Writes and side effects

Callee may read/write native state; stack output buffer.

## Counterexamples and limits

Not proven pure in every path; rule/provider assumptions from full calculation remain.

## Dependencies

`libduel_eng:09f56da8`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STAT_OUTPUT.md`, lines 54–94 (## 5G10.205 — Calcolo dall'ingresso al ritorno).
- Source SHA-256: `336aed43f39527ff507d7b737a13072ea32f1e0d62ffef1259d05a34e9748d04`.
- Historical tests: tests/test_native_g1_stat_entry_mips.py (36 getter calls)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
