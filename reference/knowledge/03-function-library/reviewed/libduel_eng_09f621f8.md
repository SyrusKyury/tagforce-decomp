# ReadDeferredCommandSnapshot

`libduel_eng:09f621f8` | `0xF69F8` | historical_static_abi

## Observed behavior
Copies four imported 260-byte snapshots, selects one via F66C8, copies its length and payload to caller.

## ABI and scope
Output buffer; selected snapshot length or zero on negative slot selection (bounded static model).

## Counterexamples and limits
Four readback slots do not prove queue capacity. Native imported provider is not reconstructed.

## Dependencies
0xFC868, 0xF66C8

## Evidence
- `roba.zip!docs/CODEX_HANDOFF/NATIVE_DEFERRED_COMMAND_STORAGE.md`, lines 23–30.
- Original report SHA-256: `65f77fc9cd69ae39b3166f5538192fa84be32cacbb710650d44c58ddcdfc733f`.
- Historical tests: tests/test_deferred_command_storage.py.
- US–EU match: `STRONG_EQUIVALENT`; automated classification, not a byte match.

Independent EU source review; original tests not rerun. Bounded paths only; proposed descriptive name.
