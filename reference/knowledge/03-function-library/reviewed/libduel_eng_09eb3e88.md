# AddNativeSetupKey

`libduel_eng:09eb3e88` | `0x48688` | historical_original_mips

## Observed behavior
Reads key, adds requested value, writes via native helper; tested word wrap.

## ABI and scope
Key and increment on observed paths.

## Counterexamples and limits
Repeat is not idempotent; use only observed key classes.

## Dependencies
0x48508, 0x48574

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md`, lines 35–46.
- Original report SHA-256: `324fe70b9972387c2e87e0dfe82a24b6c9d93dca9cea20c8422694314d9e675a`.
- Historical tests: tests/test_native_resolver_setup_mips.py.
- US–EU match: `EXACT_LAYOUT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
