# DispatchEffectFeasibility

`libduel_eng:09eb46d0` | `0x48ED0` | historical_static_abi

## Observed contract

Dispatch feasibility callback; zero rejects, one requires ordinary candidate validation, values at least two bypass ordinary enumeration in the matcher.

## ABI

Arguments: context, query argument; default result 1.

## Writes and side effects

Callback may mutate native state; wrapper is not a pure function by default.

## Counterexamples and limits

Operational slot name (slot2), not an original symbol. Callback return is not the outer scheduler state.

## Dependencies

`libduel_eng:09eb4574`

## Evidence

- `roba.zip!docs/TF1_EFFECT_ABI.md`, lines 61–87 (## Callback wrappers).
- Source SHA-256: `d27bf1e4432f252a3bfbc6378c3837af2731a45035f7bf54bc037db31e3cd8f9`.
- Historical tests: Static ABI evidence only in this card.

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
