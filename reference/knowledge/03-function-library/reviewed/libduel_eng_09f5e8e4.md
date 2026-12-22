# ResolveElectrumBanishedReturn

`libduel_eng:09f5e8e4` | `0xF30E4` | historical_original_mips

## Observed contract

Native phased resolver: open batch, process last banished descriptor for each player, shuffle each nonempty processed deck, advance side and close batch.

## ABI

Slot0 context ABI; uses native active player and phase globals.

## Writes and side effects

Phase/side scratch, batch and queued movement/shuffle.

## Counterexamples and limits

Repeating phase 0x7E without applying movement re-emits same key; movement completion modeled in isolated tests.

## Dependencies

`libduel_eng:09f2c0c4`, `libduel_eng:09f2f9b0`, `libduel_eng:09f2bdf8`, `libduel_eng:09f2c210`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_PHASED_BANISHED_PROCEDURE.md`, lines 33–53 (## Original protocol).
- Source SHA-256: `878e20e21e537f6412f8c192c4667da99fd20780c24b0f85cfc796e520c6d756`.
- Historical tests: tests/test_native_banished_procedure_mips.py (8 complete controlled scenarios)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
