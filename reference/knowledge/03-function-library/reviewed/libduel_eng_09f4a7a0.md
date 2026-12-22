# FindGraveyardByPhysicalReference

`libduel_eng:09f4a7a0` | `0xDEFA0` | historical_original_mips

## Observed behavior
Scans counted graveyard descriptors; reference combines bit13 with bits22–29.

## ABI and scope
Owner and nine-bit physical reference; first matching index or 0xFFFFFFFF.

## Counterexamples and limits
Older six-bit interpretation was corrected by actual replay; not an ID lookup.

## Dependencies
Not enumerated in this pass.

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_COMMAND29_SOURCE_REORDER.md`, lines 15–35.
- Original report SHA-256: `c6ff6d410d5c7797bbaf4f920fddd1f9a99333be1fdcd4388c63b7e577f675c7`.
- Historical tests: tests/test_native_g1_command29_index_queries_mips.py.
- US–EU match: `STRONG_EQUIVALENT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
