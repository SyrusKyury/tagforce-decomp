# HasNativeResolverCallback

`libduel_eng:09eb5008` | `0x49808` | historical_original_mips

## Observed behavior
Uses 48D74 and tests whether row+4 (slot0) is present.

## ABI and scope
EffectContext pointer; Boolean.

## Counterexamples and limits
Does not call resolver or check effect feasibility; evidence from bounded admission path.

## Dependencies
0x48D74

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_COMMAND_REPLAY.md`, lines 79–99.
- Original report SHA-256: `21c310c90d30885440c18146e48bf878bf5c64f29b7cc9618feb43e904541df2`.
- Historical tests: Original MIPS execution reported in cited document; individual test pointer not resolved in this pass..
- US–EU match: `EXACT_LAYOUT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
