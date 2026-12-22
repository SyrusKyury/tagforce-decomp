# ConsumeSourceReorderCommand29

`libduel_eng:09f3d580` | `0xD1D80` | historical_original_mips

## Observed behavior
Three stages reorder source, wait for presentation, optionally append packed reference to 128-entry ring for ordinal>=6, then clear active flag.

## ABI and scope
Active packet: owner opcode bit15, zone +2, key +4, ordinal +6; staged global state.

## Counterexamples and limits
Missing key may still notify. Tested GY/banish paths, not Hand path; CMD 0x29 is not destruction or banishment.

## Dependencies
0xDEFA0, 0xDF014, 0xE91C0, 0xE92B4, 0xF7588, 0xF75D0

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_COMMAND29_SOURCE_REORDER.md`, lines 54–100.
- Original report SHA-256: `c6ff6d410d5c7797bbaf4f920fddd1f9a99333be1fdcd4388c63b7e577f675c7`.
- Historical tests: tests/test_native_g1_command29_consumer_mips.py; tests/test_native_g1_command29_fifo_selection_mips.py.
- US–EU match: `PROBABLE`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
