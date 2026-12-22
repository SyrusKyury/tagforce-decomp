# AppendNativeCandidate

`libduel_eng:09f240b4` | `0xB88B4` | historical_original_mips

## Observed contract

Append full descriptor and location metadata for the candidate. On the observed graveyard route, store location 14. Increment count only below 511.

## ABI

a0 player; a1 location; a2 index

## Writes and side effects

Descriptor 0x10D8EC+4*count; metadata 0x10E0EC+2*count; count 0x10D8E8.

## Counterexamples and limits

Slot 511 can be overwritten repeatedly at saturation; not a bounds-safe generic API.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_G1_CONDITION_QUERIES.md`, lines 37–65 (## 182 — candidate delta and original GY enumeration, 96 cases).
- Source SHA-256: `a667856391b8d4f0c67c283ac98d84b090ddd6d4850adf44cd871ccc7e9ed344`.
- Historical tests: tests/test_native_g1_condition_candidates_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
