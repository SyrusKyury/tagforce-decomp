# ApplyResolverSetupCounters

`libduel_eng:09eb3efc` | `0x486FC` | historical_original_mips

## Observed behavior
Checks side gate, queries original classification imports and updates native keys 31–34, 57–58 according to branches.

## ABI and scope
EffectContext on observed path; full external return contract unspecified.

## Counterexamples and limits
Not idempotent: repeat adds again; 32-bit counters wrap. Numeric classification values not renamed.

## Dependencies
0x48508, 0x48574, 0x48688, 0xFC0F0, 0xFC108

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md`, lines 7–46.
- Original report SHA-256: `324fe70b9972387c2e87e0dfe82a24b6c9d93dca9cea20c8422694314d9e675a`.
- Historical tests: tests/test_native_resolver_setup_mips.py.
- US–EU match: `EXACT_LAYOUT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
