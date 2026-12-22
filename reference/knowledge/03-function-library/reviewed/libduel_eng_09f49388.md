# BuildContextSideMask

`libduel_eng:09f49388` | `0xDDB88` | historical_original_mips

## Observed contract

Decode target operands and OR owner/opposite-side bits for position 14, with native ID-specific overrides.

## ABI

Effect context; return mask.

## Writes and side effects

No general write set established.

## Counterexamples and limits

Mask is not physical identity. Other positions and override IDs must retain original branches.

## Dependencies

`libduel_eng:09f0e8ac`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md`, lines 99–112 (## 136 — DDB88 derives a two-bit mask, then native ID branches may override it).
- Source SHA-256: `15f32652e9901e619832194208dc7a6211ab0b1007d8b8d3d333fd811474fcbd`.
- Historical tests: tests/test_native_query_context_mask_mips.py (36 cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
