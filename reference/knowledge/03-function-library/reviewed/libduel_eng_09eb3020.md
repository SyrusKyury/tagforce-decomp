# FindCandidateByRank

`libduel_eng:09eb3020` | `0x47820` | historical_original_mips

## Observed contract

Scan candidate metadata high byte for requested ordinal. Return descriptor pointer of first match; on miss return pointer one past counted entries.

## ABI

a0 requested ordinal; r2 descriptor pointer

## Writes and side effects

Reads count 0x10D8E8 and metadata 0x10E0EC.

## Counterexamples and limits

Miss is NOT NULL; rank zero can match unset metadata; duplicate rank selects first. Caller establishes rank/count validity.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SELECTION_OPERANDS_AND_FIFO.md`, lines 9–26 (## 188 — ranked selection getter:90 cases).
- Source SHA-256: `0033657e52b98b5df4e2741451b3b3813f5ae2b138234bd5bf554eca058c2185`.
- Historical tests: tests/test_native_g1_selection_getter_mips.py (90 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
