# CheckSourceFrameAdmission

`libduel_eng:09ed13f0` | `0x65BF0` | historical_original_mips

## Observed behavior
Checks context flags, slot0 existence, classification and, for tested ordinary classification-2 path, full nine-bit physical signature against field descriptor.

## ABI and scope
EffectContext pointer; Boolean admission result.

## Counterexamples and limits
Category imports controlled; not every exceptional ID branch exercised. Not an effect predicate or summon method.

## Dependencies
0x49808, 0xFC108

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_COMMAND_REPLAY.md`, lines 79–99.
- Original report SHA-256: `21c310c90d30885440c18146e48bf878bf5c64f29b7cc9618feb43e904541df2`.
- Historical tests: Original MIPS execution reported in cited document; individual test pointer not resolved in this pass..
- US–EU match: `EXACT_LAYOUT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
