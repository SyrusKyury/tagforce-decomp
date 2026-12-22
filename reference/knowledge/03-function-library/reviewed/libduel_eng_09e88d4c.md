# IsSideInversionPolicyCard

`libduel_eng:09e88d4c` | `0x1D54C` | historical_original_mips

## Observed contract

Return one for IDs 6802, 6644, 5738, 5496 and zero for other tested 13-bit IDs.

## ABI

card ID; Boolean return.

## Writes and side effects

None described.

## Counterexamples and limits

This is a specific submission policy, not Fusion/Ritual/revival classification.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md`, lines 117–124 (## 144 — original four-ID side-inversion predicate).
- Source SHA-256: `e399c14d03c5abf8cd889a71519ba88238b108e4ef5a70088065328adc396e4d`.
- Historical tests: tests/native_constructor_cases.py (8,192 exhaustive IDs)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
