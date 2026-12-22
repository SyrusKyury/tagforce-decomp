# DispatchNativeActionPacket

`libduel_eng:09f390c4` | `0xCD8C4` | historical_original_mips

## Observed contract

Mask active command to 12 bits, check against 104-entry dispatch bound, invoke corresponding consumer or clear active flag on tested invalid command.

## ABI

Active native packet/state.

## Writes and side effects

Consumer-dependent; active flag cleared on invalid path.

## Counterexamples and limits

Do not conflate active command with producer or guaranteed operation completion.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_COMMAND_QUEUE_LIFECYCLE.md`, lines 33–62 (## Pump stages and native handshake).
- Source SHA-256: `bb2cf7e8090d4d4871bfc999eef843d7c5afb319ee41715c9957d1b365abacc2`.
- Historical tests: tests/test_native_command_queue_lifecycle_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
