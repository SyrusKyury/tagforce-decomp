# SubmitDeferredCommandEnvelope

`libduel_eng:09f620ac` | `0xF68AC` | historical_static_abi

## Observed behavior
Builds a 256-byte local staging envelope, type 6, stores length and copies input; submits via FC858 with length input+12.

## ABI and scope
Input pointer and byte length; returns 0 on a routing branch, otherwise 1 after submission.

## Counterexamples and limits
A return of 1 is not an acknowledgement; no arbitrary-length safety or provider semantics established.

## Dependencies
0xF04C8, 0xFC858

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_DEFERRED_COMMAND_STORAGE.md`, lines 9–22.
- Original report SHA-256: `65f77fc9cd69ae39b3166f5538192fa84be32cacbb710650d44c58ddcdfc733f`.
- Historical tests: tests/test_deferred_command_storage.py.
- US–EU match: `EXACT_LAYOUT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
