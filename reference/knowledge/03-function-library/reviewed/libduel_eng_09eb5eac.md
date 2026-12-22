# CheckStage7SourcePolicy

`libduel_eng:09eb5eac` | `0x4A6AC` | historical_original_mips

## Observed behavior
Group 2 rejects; byte4 bit3 accepts before imports; otherwise category and native ID exceptions decide.

## ABI and scope
EffectContext pointer; Boolean policy result.

## Counterexamples and limits
This is a stage-7 source policy, not universal type classification; later cleanup remains outside tested slice.

## Dependencies
0xFC150, 0xFC108

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md`, lines 62–78.
- Original report SHA-256: `324fe70b9972387c2e87e0dfe82a24b6c9d93dca9cea20c8422694314d9e675a`.
- Historical tests: tests/test_native_stage7_source_gate_mips.py.
- US–EU match: `EXACT_LAYOUT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
