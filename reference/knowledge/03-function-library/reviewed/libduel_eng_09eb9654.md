# PromotePendingEffectContexts

`libduel_eng:09eb9654` | `0x4DE54` | historical_original_mips

## Observed contract

Copy up to sixteen 24-byte pending records to active storage and update scheduler fields. At n>=16, compaction starts at original index 15, retaining the last copied record.

## ABI

Native global queue; no public arguments established here.

## Writes and side effects

Active 0x10CCE0, pending 0x10C9E0, active count 0x10CE60; scheduling 0x10CF78 and 0x10CF7C.

## Counterexamples and limits

Do not fix the observed retention as a presumed bug. Copy helper controlled; full scheduler meaning unresolved.

## Dependencies

`libduel_eng:09f62e50`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SERIAL_NORMALIZATION.md`, lines 83–103 (## Actual pending promotion: bounded extension).
- Source SHA-256: `f61db6b32b51dc052009b678602dd322625f3ac352aced0f52c07e6b7a914531`.
- Historical tests: tests/test_native_serial_normalization_mips.py (7 promotion boundary cases)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
