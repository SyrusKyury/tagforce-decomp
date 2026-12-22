# UpdateDeferredCommandAccounting

`libduel_eng:09f5b110` | `0xEF910` | historical_original_mips

## Observed behavior
Increments on send and decrements on receive for listed commands, modulo 16 in field mask 0x00078000; preserves unrelated bits.

## ABI and scope
Command and direction on observed paths.

## Counterexamples and limits
Not a durable-storage receipt or confirmed network counter; preserve command whitelist.

## Dependencies
Not enumerated in this pass.

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_COMMAND_REPLAY.md`, lines 32–44.
- Original report SHA-256: `21c310c90d30885440c18146e48bf878bf5c64f29b7cc9618feb43e904541df2`.
- Historical tests: Original MIPS execution reported in cited document; individual test pointer not resolved in this pass..
- US–EU match: `PROBABLE`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
