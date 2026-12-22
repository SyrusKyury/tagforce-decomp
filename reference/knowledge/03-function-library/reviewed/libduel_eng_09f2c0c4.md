# OpenNativeNotificationBatch

`libduel_eng:09f2c0c4` | `0xC08C4` | historical_original_mips

## Observed contract

Increment batch depth; first open resets pending count and scheduler field and advances epoch. Active route2 sends deferred command10 instead.

## ABI

No public arguments established here.

## Writes and side effects

Depth 0x10CFA8, pending count 0x10CFB0, epoch 0x10CFAC, scheduler 0x10D064.

## Counterexamples and limits

Local block is checked before deferred route (unlike publisher); no generic batch ownership guarantee.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_PHASED_BANISHED_PROCEDURE.md`, lines 54–69 (## Batch and notification boundaries).
- Source SHA-256: `878e20e21e537f6412f8c192c4667da99fd20780c24b0f85cfc796e520c6d756`.
- Historical tests: tests/test_native_batch_boundaries_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
