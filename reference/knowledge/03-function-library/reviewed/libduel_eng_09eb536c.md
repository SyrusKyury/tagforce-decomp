# IsResolverExecutionDeferred

`libduel_eng:09eb536c` | `0x49B6C` | historical_original_mips

## Observed behavior
Returns zero if global 111C7C is zero, else compares current side against context side XOR context byte3 bit6.

## ABI and scope
EffectContext pointer; Boolean result.

## Counterexamples and limits
Does not serialize a command; transport meaning not proven.

## Dependencies
Not enumerated in this pass.

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_CONTINUATIONS.md`, lines 40–56.
- Original report SHA-256: `5439a6ad5f30a3965f6a1ffb07c8225b398df21c30fc8e3b4895fdc5344bf7f9`.
- Historical tests: tests/test_native_resolver_frame_mips.py.
- US–EU match: `PROBABLE`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
