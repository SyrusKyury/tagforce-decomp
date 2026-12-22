# ReadNativeSetupKey

`libduel_eng:09eb3d08` | `0x48508` | historical_original_mips

## Observed behavior
Reads word storage for keys below 53; higher observed keys use packed bits indexed by key-54.

## ABI and scope
Key index; word or bit result for observed keys.

## Counterexamples and limits
Key 53 and arbitrary indices not characterized here.

## Dependencies
Not enumerated in this pass.

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md`, lines 35–40.
- Original report SHA-256: `324fe70b9972387c2e87e0dfe82a24b6c9d93dca9cea20c8422694314d9e675a`.
- Historical tests: tests/test_native_resolver_setup_mips.py.
- US–EU match: `PROBABLE`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
