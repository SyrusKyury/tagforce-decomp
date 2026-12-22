# Milestone 4O.2 — Recipes thumbnail donor

## Why

User confirmed Custom Dragon 4661 visuals were correct in deck editor, rental and elsewhere on 4M/4O.1, except the Recipes viewer shows the blank card back. The 4M implementation covered only `moddeck`, `modselect_card` and `moddeck_swap`.

## Verification against original PRX

- Module: `gmodule/librecipe_viewer.prx` (runtime `modrecipe_viewer`)
- SHA-256: `cf3831ee9002dc6d5a56075fc5485af63747a8e5f9c1d8b8abe71ca9dead63d2`
- Unique card descriptor-to-atlas coordinate call: `+0x109C` to helper `+0x0ED8`; exact same five-word preamble and delay-slot signature as the previously verified three hooks.
- `R_MIPS_26` relocation exists at `+0x109C`.
- Wrapper `tf1_thumb_wrapper_deck_select` already tail-jumps to the helper computed as `$ra-0x1CC`, which also matches `+0x109C -> +0x0ED8` (RA `+0x10A4`).
- No new wrapper, no CardInfo changes and no texture buffer mutation.

## Changes

- Add one entry to `tf1_thumb_sites` and increase `TF1_THUMB_MODULE_COUNT` from 3 to 4.
- Keep `moddeck_swap` using its distinct wrapper and all other modules using the existing wrapper.
- Extend host and original-PRX validations to cover the fourth module.
- Preserve all existing 4M/4O.1 runtime functionality and `PADDING_SIZE=0x400000`.

## Test in PPSSPP

Compile with the same 4O.1 flags, including `THUMBNAIL_DONOR=1`. In Recipes, open an entry that previews Custom Dragon (4661). Its thumbnail should show the 4007 donor instead of the blank card back. Verify the deck editor and rental remain correct. Expected log: `[TF1M] thumb atlas donor hook module=modrecipe_viewer install=0 target=4661 donor=4007`.

This is a source-only update; it has not been tested in PPSSPP or PSPDEV here. The external GIM file-to-renderer binding remains unimplemented.
