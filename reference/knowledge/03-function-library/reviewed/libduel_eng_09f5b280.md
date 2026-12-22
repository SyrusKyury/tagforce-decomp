# EncodeDeferredCommand

`libduel_eng:09f5b280` | `0xEFA80` | historical_original_mips

## Observed behavior
Packs 16-bit command, optional 16-bit argument omitted for -1, then payload; 24/48 frame bytes become 26/50 command bytes in tested completion path.

## ABI and scope
Command, optional second argument, payload pointer and length (observed completion producer).

## Counterexamples and limits
Not evidence of durable storage; exact other call shapes require review.

## Dependencies
0xF7650, 0xF68AC

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_COMMAND_REPLAY.md`, lines 32–44.
- Original report SHA-256: `21c310c90d30885440c18146e48bf878bf5c64f29b7cc9618feb43e904541df2`.
- Historical tests: Original MIPS execution reported in cited document; individual test pointer not resolved in this pass..
- US–EU match: `EXACT_LAYOUT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
