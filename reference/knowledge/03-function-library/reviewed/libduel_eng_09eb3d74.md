# WriteNativeSetupKey

`libduel_eng:09eb3d74` | `0x48574` | historical_original_mips

## Observed behavior
Writes corresponding word or sets/clears packed bit.

## ABI and scope
Key and value on observed paths.

## Counterexamples and limits
Not a validated arbitrary-index public setter.

## Dependencies
Not enumerated in this pass.

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md`, lines 35–40.
- Original report SHA-256: `324fe70b9972387c2e87e0dfe82a24b6c9d93dca9cea20c8422694314d9e675a`.
- Historical tests: tests/test_native_resolver_setup_mips.py.
- US–EU match: `PROBABLE`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
