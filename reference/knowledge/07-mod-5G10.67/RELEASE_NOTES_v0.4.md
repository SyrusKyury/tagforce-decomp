# TF1Effects v0.4 — generic four-phase authoring of existing Spells

**Scope:** existing Yu-Gi-Oh! GX Tag Force 1 EU Spell Card IDs only.

Changes from v0.3:

- Single `TF1_SPELL_REGISTER(ID, NAME, SELECTION, CONDITIONS, COST, SELECT, RESOLVE)`.
- Selection topology defined once via `TF1_SPELL_TARGETS_NONE/FIELD/OFFFIELD`.
- `NO_SELECTION` effects with no slot1, slot4 or off-field enumerator.
- Optional condition/cost callbacks bound from non-NULL function pointers,
  without duplicated enable flags.
- Explicit `accept_any` for an unrestricted off-field candidate list (no
  dangerous implicit broad selection from a missing filter).
- Native main group is recovered at build time from the original effect
  mapping, without asking the card author to identify its group or subtype.
  429 mapped Spell IDs have a unique group; 47 have multiple main groups and
  30 have none, and are intentionally rejected by the one-group authoring API.
- All 7 test-carrier Spells migrated without changing backend callbacks.
- Host test: no-target composed draw+LP effect, unfiltered Deck selection,
  existing seven-card registry, cost handling and physical target revalidation.
- Build-time conservative verification that every compiled card ID corresponds
  to an existing Spell in the supplied EU research map.
- Inventory of 506 mapped existing Spell IDs, including group/secondary refs,
  with a reproducible audit script.
- Native registry/hook/relocation backend unchanged from v0.3.

**Evidence:** host tests PASS with `-Werror`; no PSPDEV/PPSSPP validation
performed on this revision. This is not full effect coverage: continuous,
equip, Quick-Play, Ritual and secondary registrations still require native
work. The four authored function signatures are intentionally stable.
