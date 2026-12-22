# PublishNativeNotification

`libduel_eng:09f15694` | `0xA9E94` | historical_original_mips

## Observed contract

If active route2, submit deferred six-byte code/payload before local block check. Ordinary mode appends or replaces the pending notification and updates scheduler state.

## ABI

a0 code; a1 opaque 32-bit payload

## Writes and side effects

Pending code/payload, count, epoch and routing words; deferred submission via EFA80.

## Counterexamples and limits

Buffered saturation overwrites slot 31; replay command9 re-enters publisher. External transport controlled.

## Dependencies

`libduel_eng:09f5b280`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_NOTIFICATION_ELIGIBILITY.md`, lines 35–60 (## A9E94 publication contract).
- Source SHA-256: `f88c184b21a2cf0b750079ce435a5a3abff4fce1abf6cfea36bb1249852702d7`.
- Historical tests: tests/test_notification_buffer_mips.py (86 publisher calls; 8 replay fragments)

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
