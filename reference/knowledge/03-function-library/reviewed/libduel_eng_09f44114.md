# Check6550SideRuleGate

`libduel_eng:09f44114` | `0xD8914` | historical_original_mips

## Observed contract

For the observed 6550 caller, reject if E0C90 finds 5248 on the opposite side; allow if E0F04 finds no 5533; otherwise require E0C90 for 5515 on the saved second-argument side.

## ABI

a0 owner; a1 separately saved side

## Writes and side effects

No independent write contract established.

## Counterexamples and limits

16 tested gate combinations with leaf queries controlled; not generic Special Summon legality.

## Dependencies

`libduel_eng:09f4c490`, `libduel_eng:09f4c704`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_G1_CONDITION_QUERIES.md`, lines 9–24 (## 180 — side/rule gate, 16 cases).
- Source SHA-256: `a667856391b8d4f0c67c283ac98d84b090ddd6d4850adf44cd871ccc7e9ed344`.
- Historical tests: tests/test_native_g1_condition_side_gate_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
