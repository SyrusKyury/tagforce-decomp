# SelectFieldTargetCoroutine

`libduel_eng:09f0fb30` | `0xA4330` | historical_static_abi

## Observed contract

Delegate field-target selection for native slot4 callbacks; preserve native wait/re-entry and completion result.

## ABI

slot4 current/previous context.

## Writes and side effects

Native selector state and persisted operand.

## Counterexamples and limits

Not the same framework as modal off-field modes. Do not assume all card IDs use the same selection constraints.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/STORICO/NOTE_DI_VERSIONE.md`, lines 4607–4609 (- `slot4` delegates directly to the **original TF1 selection coroutine** (`A4330` via `select_target()`); return 0 means wait/re-enter and return 1 means selection complete. It never rejects on external operand counts or a `s_field_request` state flag.).
- Source SHA-256: `8a72821cda85cd63efd54ea70737ee678f1199e79cabc7bf928b933d54a284c5`.
- Historical tests: Static ABI evidence only in this card.

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
