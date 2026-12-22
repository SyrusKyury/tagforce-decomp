# CalculateFieldCardStatistics

`libduel_eng:09f56da8` | `0xEB5A8` | historical_original_mips

## Observed contract

Compute card statistics using effective ID, base property imports and linked rule records. In tested 6550 cases, ATK additions affect only the targeted instance and DEF is preserved.

## ABI

player, slot, output buffer.

## Writes and side effects

Current ATK/DEF at output+0x14/+0x18; base values at +0x1C/+0x20 in documented path.

## Counterexamples and limits

The entire native formula is not characterized; provider metadata and rule responses controlled. UI/display not proven.

## Dependencies

`libduel_eng:09f4abf0`, `libduel_eng:09f56798`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STAT_OUTPUT.md`, lines 54–94 (## 5G10.205 — Calcolo dall'ingresso al ritorno).
- Source SHA-256: `336aed43f39527ff507d7b737a13072ea32f1e0d62ffef1259d05a34e9748d04`.
- Historical tests: tests/test_native_g1_stat_entry_mips.py (54 full calculations)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
