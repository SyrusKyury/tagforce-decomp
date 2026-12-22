# FindCandidateEnumeratorIndex

`libduel_eng:09f24358` | `0xB8B58` | historical_original_mips

## Observed contract

Lower-bound search of the sorted eight-byte enumerator table; return the matching row index. Native search also checks position 364, whose 0xFFFF sentinel returns 364.

## ABI

Card ID; r2 index or -1 on miss

## Writes and side effects

Reads table 0x10B018.

## Counterexamples and limits

364 ordinary rows do not imply sentinel lookup fails. Sentinel callback not executed.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_G1_CONDITION_QUERIES.md`, lines 25–36 (## 181 — original callback lookup, 366 cases).
- Source SHA-256: `a667856391b8d4f0c67c283ac98d84b090ddd6d4850adf44cd871ccc7e9ed344`.
- Historical tests: tests/test_native_g1_condition_lookup_mips.py (366 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
