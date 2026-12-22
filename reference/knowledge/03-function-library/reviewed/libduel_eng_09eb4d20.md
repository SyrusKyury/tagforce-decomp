# MatchEffectFeasibility

`libduel_eng:09eb4d20` | `0x49520` | historical_static_abi

## Observed contract

Resolve the effect record, evaluate slot2, and when necessary enumerate two players and 11 positions through slot1. No record or absent candidate predicate allows the path.

## ABI

a0: effect context; r2: allow/deny

## Writes and side effects

Indirect callbacks; effects of individual callbacks not established.

## Counterexamples and limits

Slot2 result >=2 bypasses ordinary enumeration; the 11 positions are not all monster slots.

## Dependencies

`libduel_eng:09eb4574`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_EVENT_REQUEST_AUDIT.md`, lines 117–149 (## Registry dispatch and feasibility follow-up).
- Source SHA-256: `de7e2354b554384a1555726b4a6af2bdc9ac98a66381650f954b578bf9b69a1d`.
- Historical tests: Static ABI evidence only in this card.

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
