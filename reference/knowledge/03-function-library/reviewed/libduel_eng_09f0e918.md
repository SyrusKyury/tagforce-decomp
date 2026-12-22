# ReadPersistedOperandIdentity

`libduel_eng:09f0e918` | `0xA3118` | historical_static_abi

## Observed contract

Read persisted identity from effect context inline/overflow storage.

## ABI

Context and operand index; exact output contract requires ABI fixture review.

## Writes and side effects

No write contract established.

## Counterexamples and limits

Native getter lacks its own operand count check; validate caller bounds.

## Dependencies

Not enumerated here.

## Evidence

- `roba.zip!docs/CODEX_HANDOFF/OFFFIELD_LUA_SELECTION.md`, lines 57–64 (SDK `get_selected_off_field_card` is also fixed: native A3118 itself does not).
- Source SHA-256: `6bac57a3837e99abbcd899303dbd7c59f5fe1bceb98bf089f8f474fa8f6aa4c6`.
- Historical tests: Static ABI evidence only in this card.

Source contract reviewed in this session; native tests not re-executed. Proposed name, not an original symbol. Review before publishing.
