# AdvanceNativeEffectFrame

`libduel_eng:09eb7248` | `0x4BA48` | historical_original_mips

## Observed behavior
Stage 6 invokes gate then resolver, stores the exact 32-bit phase; zero advances stage to 7, nonzero stays at 6. Stage 5 initialization sets phase 80 (hex in report).

## ABI and scope
Stage-6 path derives current and previous frame from native depth; outer return 1.

## Counterexamples and limits
Only selected paths of this large function executed; full stages 0–5, cleanup and nested scheduling not established. Outer 1 is not completion.

## Dependencies
0x49B6C, 0x49744

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RESOLVER_CONTINUATIONS.md`, lines 7–56.
- Original report SHA-256: `5439a6ad5f30a3965f6a1ffb07c8225b398df21c30fc8e3b4895fdc5344bf7f9`.
- Historical tests: tests/test_native_resolver_frame_mips.py.
- US–EU match: `PROBABLE`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
