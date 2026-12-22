# RotateGraveyardReferenceToEnd

`libduel_eng:09f549c0` | `0xE91C0` | historical_original_mips

## Observed behavior
Searches backward and moves selected descriptor to last counted position, preserving count; missing/empty no-op.

## ABI and scope
Owner and physical reference on tested paths.

## Counterexamples and limits
Uses scratch index=count; not a deletion or capacity-safe general interface. Duplicate-key behavior not established.

## Dependencies
0xDE650, 0xDE644

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_COMMAND29_SOURCE_REORDER.md`, lines 36–53.
- Original report SHA-256: `c6ff6d410d5c7797bbaf4f920fddd1f9a99333be1fdcd4388c63b7e577f675c7`.
- Historical tests: tests/test_native_g1_command29_reorder_arrays_mips.py.
- US–EU match: `UNPAIRED`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
