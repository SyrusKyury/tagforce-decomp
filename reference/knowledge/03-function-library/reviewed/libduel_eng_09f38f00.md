# EnqueueNativeActionPacket

`libduel_eng:09f38f00` | `0xCD700` | historical_original_mips

## Observed contract

Unless mode3 or count >=256, write four halfwords to pending storage, call packet endpoint and increment count.

## ABI

a0 command; a1/a2/a3 packet parameters (low16 each).

## Writes and side effects

Pending queue 0x10D0C8+8*count; count 0x10D8C8.

## Counterexamples and limits

High16 truncation; mode3/full rejection does not establish a Boolean result. No synchronous consumer execution.

## Dependencies

`libduel_eng:09f62c68`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_COMMAND_QUEUE_LIFECYCLE.md`, lines 20–32 (## Admission evidence).
- Source SHA-256: `bb2cf7e8090d4d4871bfc999eef843d7c5afb319ee41715c9957d1b365abacc2`.
- Historical tests: tests/test_native_command_queue_lifecycle_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
