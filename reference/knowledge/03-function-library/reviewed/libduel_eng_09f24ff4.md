# CollectOtherSummonObservers

`libduel_eng:09f24ff4` | `0xB97F4` | historical_static_abi

## Observed contract

Scan both players and five monster positions; skip summoned subject coordinate; query native observer example 4172 and queue eligible requests.

## ABI

a0 subject player; a1 subject position (observed Normal/Flip callsites).

## Writes and side effects

May queue effects via 49E40.

## Counterexamples and limits

Called by both Normal and Flip paths. Originating caller is required to distinguish the event; not generic observer admission.

## Dependencies

`libduel_eng:09f4c238`, `libduel_eng:09eb5640`

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/NATIVE_RE_MAP.md`, lines 18–23 (## Group 1 native engine).
- Source SHA-256: `ffd77d6c863601d50829cb4cdfca166e50526b334abca136cec6963a650a7ddb`.
- Historical tests: Static ABI evidence only in this card.

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
