# BuildAdmissionContextAndCheck

`libduel_eng:09ed12e0` | `0x65AE0` | historical_static_abi

## Observed contract

Construct a zeroed 24-byte stack context with packed request fields and nine-bit serial, then call the admission predicate.

## ABI

packed request, serial, payload (observed call path)

## Writes and side effects

Stack context; predicate may call other native functions.

## Counterexamples and limits

Reaching this function does not guarantee admission. Individual condition and resource leaves may be controlled.

## Dependencies

`libduel_eng:09ed0cb0`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_EVENT_REQUEST_AUDIT.md`, lines 30–52 (## Queue ABI and admission order).
- Source SHA-256: `de7e2354b554384a1555726b4a6af2bdc9ac98a66381650f954b578bf9b69a1d`.
- Historical tests: Static ABI evidence only in this card.

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
