# UnlinkNativeRecord

`libduel_eng:09f442e0` | `0xD8AE0` | historical_original_mips

## Observed contract

Save successor, zero record and repair head/pool links in tested field list removals.

## ABI

Record index in observed unlink path; full ABI needs fixture review.

## Writes and side effects

Eight-byte record, head and pool links.

## Counterexamples and limits

Imported zeroing and D8ED4 controlled. General allocation ownership/cycle safety not proven.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_6550_BONUS_READER.md`, lines 32–45 (## 5G10.201 — Scollegamento dalla lista).
- Source SHA-256: `33e62de04662672e578cc13ff9b72fe6b359eb7166d93c2836430abd7381f338`.
- Historical tests: tests/test_native_g1_bonus_unlink_mips.py (12 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
