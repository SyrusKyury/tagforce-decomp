# TF1Effects — New Cards: milestone 1 (2026-10-28)

## Baseline

Derived from user's `TF1Effects_v0.4` recovered from the file library.  This
is intentionally separate from any later changes the user may have made. No
original Tag Force files, EHP, CIP, or GIM files were modified.

## What was added

- `include/tf1_new_card.h`: one authoring descriptor (`Tf1NewCard`): Card ID,
  properties, name/description, all 34 persistent Genre tags, optional
  `Tf1Effect` callbacks, Fusion and Ritual recipe arrays, and 3 embedded GIMs.
- `src/tf1_new_card.c`: validated custom lookup, image / Fusion / Ritual
  resolvers, `CARD_Prop`/Ritual binary packers; missing IDs return NULL.
- Integration with pre-existing effect registration: `TF1_CARD_FLAG_NEW_CARD`
  permits a normal monster with zero effect callbacks. Existing vanilla
  overrides continue to require effects. Legacy card builds are unchanged.
- `tools/prepare_new_card_list.py` and `ACTIVE_NEW_CARD_IDS`: strict opt-in.
- `tools/embed_new_card_gim.py`: generator to embed 3 GIMs into the PRX at
  compilation, with no runtime dependency on sidecar files or modification of
  game content. Header-only GIM validation is NOT render validation.
- `src/new_cards/card_4661.c`: a complete authoring *example*. The generated
  image header currently contains three copies of one user-provided 4,224-byte
  GIM strictly as a placeholder to test compilation. This is not correct
  per-size original artwork and needs user images before PSP testing.
- `tests/test_new_card.c` and fixture: packer, lookup, flags, invalid input,
  Fusion/Ritual validation and effectless registration.

## Verified

- `make prepare-metadata ACTIVE_NEW_CARD_IDS=4661`: PASS.
- Host C syntax with `TF1_ENABLE_NEW_CARDS` for registry, candidate registry,
  new registry and sample card: PASS.
- `make host-test`: PASS, including new-card tests and preexisting test suite.
- 34 persistent Genre categories defined as bits 1..34: confirmed.

## NOT implemented or proven

- No native EBOOT database hook, deck enumeration/save hook, three image hook,
  or Fusion/Ritual native recipe hook. Therefore new ID 4661 is NOT yet
  discoverable or playable inside the game.
- No PSPDEV Docker environment was available, so no newly built PRX was
  generated or tested on PPSSPP. Native image compatibility also unproven.
- Do not install the example card as a playable-card release; it is a source
  and registry validation milestone.

## Next bounded implementation

1. Guarded hooks on ORIGINAL EU EBOOT image resolution (high+medium), and on
   atlas/tile selection in `libdeck`/`libselect_card`, with strict vanilla
   fallback; no disk file mutations.
2. Guarded EBOOT data lookup and deck/card enumeration to expose ID 4661.
3. Verify save/reload, duel, fallback on PPSSPP (separate verified statuses).
4. Hook native Fusion/Ritual recipe resolution while preserving vanilla.

See `docs/NEW_CARDS_RUNTIME_ROADMAP.md` for offsets and research references.
