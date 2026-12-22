# PumpDeferredCommandReadback

`libduel_eng:09f5b31c` | `0xEFB1C` | historical_original_mips

## Observed behavior
Reads via F69F8 unless blocked, updates accounting, dispatches through table. 0x18 prepares indexed frame; 0x19 clears phase and copies frame data according to active count on tested paths.

## ABI and scope
Bounded dispatch for deferred command 0x18/0x19; full function has multiple entries.

## Counterexamples and limits
F01FC/F0328 are interior handlers, not separate swap starts. Short lengths can still clear phase or copy staging bytes; malformed transport acceptance not proven.

## Dependencies
0xF69F8, 0xEF910, 0x65BF0, 0x486FC

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_COMMAND_REPLAY.md`, lines 7–99.
- Original report SHA-256: `21c310c90d30885440c18146e48bf878bf5c64f29b7cc9618feb43e904541df2`.
- Historical tests: Original MIPS execution reported in cited document; individual test pointer not resolved in this pass..
- US–EU match: `STRONG_EQUIVALENT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
