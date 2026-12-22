# FindBanishedByPhysicalReference

`libduel_eng:09f4a814` | `0xDF014` | historical_original_mips

## Observed behavior
Scans counted banished descriptors using full nine-bit key.

## ABI and scope
Owner and nine-bit physical reference; first matching index or 0xFFFFFFFF.

## Counterexamples and limits
Distinct same-ID cards differing only at bit29 must not alias.

## Dependencies
Not enumerated in this pass.

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_COMMAND29_SOURCE_REORDER.md`, lines 15–35.
- Original report SHA-256: `c6ff6d410d5c7797bbaf4f920fddd1f9a99333be1fdcd4388c63b7e577f675c7`.
- Historical tests: tests/test_native_g1_command29_index_queries_mips.py.
- US–EU match: `STRONG_EQUIVALENT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
