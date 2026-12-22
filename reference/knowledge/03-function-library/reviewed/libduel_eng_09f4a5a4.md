# FindSerialByCardId

`libduel_eng:09f4a5a4` | `0xDEDA4` | historical_original_mips

## Observed contract

Scan the 512-entry ID table by preferred parity first, then the opposite parity. Return smallest matching serial within preferred parity; return zero on miss.

## ABI

preferred player, comparison card ID; r2 serial

## Writes and side effects

No zone reads in the documented algorithm.

## Counterexamples and limits

Stored ID masked to 13 bits, input comparison ID is not. Zero may be both a miss and an index-zero match; not physical liveness or exact instance selection.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_SERIAL_NORMALIZATION.md`, lines 10–33 (## Actual DEDA4 algorithm).
- Source SHA-256: `f61db6b32b51dc052009b678602dd322625f3ac352aced0f52c07e6b7a914531`.
- Historical tests: tests/test_native_serial_normalization_mips.py (1,024 direct searches)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
