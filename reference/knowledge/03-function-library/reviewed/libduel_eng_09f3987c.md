# PumpNativeActionQueue

`libduel_eng:09f3987c` | `0xCE07C` | historical_original_mips

## Observed contract

Run native staged fetch, dispatch, completion handshake. Compact pending packets after copying first to active storage; retain active command while busy.

## ABI

Native global state; mode0 path documented.

## Writes and side effects

Queue, active packet 0x10D0C0, phase 0x111CF4, flags and auxiliary phase.

## Counterexamples and limits

Alternate transport and real UI/copy imports controlled. Completion stage does not fetch another packet in same invocation.

## Dependencies

`libduel_eng:09f390c4`, `libduel_eng:09f62e50`, `libduel_eng:09f62dd0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_COMMAND_QUEUE_LIFECYCLE.md`, lines 33–62 (## Pump stages and native handshake).
- Source SHA-256: `bb2cf7e8090d4d4871bfc999eef843d7c5afb319ee41715c9957d1b365abacc2`.
- Historical tests: tests/test_native_command_queue_lifecycle_mips.py

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
