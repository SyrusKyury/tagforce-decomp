# CloseNativeNotificationBatch

`libduel_eng:09f2c210` | `0xC0A10` | historical_original_mips

## Observed contract

Decrement native batch depth or serialize deferred command10 close.

## ABI

No public arguments established here.

## Writes and side effects

Depth 0x10CFA8 or deferred transport.

## Counterexamples and limits

Unmatched close underflows to 0xFFFFFFFF; closing alone does not scan or resolve Group1.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_PHASED_BANISHED_PROCEDURE.md`, lines 54–69 (## Batch and notification boundaries).
- Source SHA-256: `878e20e21e537f6412f8c192c4667da99fd20780c24b0f85cfc796e520c6d756`.
- Historical tests: tests/test_native_batch_boundaries_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
