# TF1Effects 5B.0 — Native Fusion / Ritual recipe bridge (EXPERIMENTAL)

## Status and compatibility

Based **exclusively** on the source of 5A.2.1, the last runtime-proven baseline (user tested ID 6830 and save/load). This is a separate opt-in experiment. `NATIVE_RECIPES=0` (default) keeps the old path; the plugin does not need original files modified and does not inject into ISO/EBOOT.

Verified statically against the **original** EU `gmodule/libduel_eng.prx`, SHA-256:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.

- Native Fusion table: VA `.data+0x10ACB4`, 94 entries × 8 bytes; each entry is `u16 fusion_id, material_1, material_2, material_3`.
- Native Fusion lookup: `.text+0xA0454` scans 94 entries; the optional hook returns the identical vanilla record for an existing card and the TOML record for a new card. Exactly **one** standard Fusion recipe per custom Fusion is supported by this first bridge. Two or three material specifications; zero is unused.
- Native Ritual table: VA `.data+0x10AFAC`, 26 packed `u32` records + zero terminator. Bits 0–12: ritual monster, bits 13–25: Ritual Spell, bits 26–31: required level.
- Twelve accesses to the Ritual array were identified in the original `.text` and are redirected as a checked, all-or-nothing RAM-only patch. The new table has all 26 originals + custom entries + zero terminator; the original table remains untouched.
- Patch checks module address span, table fingerprints and every original LUI/ADDIU address calculation **before writing**. Failure returns a negative status and leaves the original table/lookup untouched.

## Build

Use **your working local copy of the 6830 card files and GIMs**; example files in this ZIP do not replace them. Do not overwrite your known-good PRX or savedata. Set `NATIVE_RECIPES=1` in the same flags you already successfully used for 5A.2.1. For example:

```sh
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Run on a **backup PPSSPP instance**. `examples/5B0_native_recipes/6831` and `6832` contain optional TOML templates, intentionally NOT installed in `cards/` by default. Supply your own three verified GIMs and first check their IDs/passwords against the game's original EHPs with the included `tools/check_vanilla_custom_ids.py`. Original-card recipes **must not be replaced**. No game assets or PRX binaries are bundled.

The Fusion example uses original material IDs 4148 and 4299. The Ritual example references original Spell ID 6617 with level 8; the original Ritual Spell logic can impose other conditions that still need an in-game test. Example `password` values require checking against your exact native CardInfo database.

## Tests completed in the development environment

- Read and disassembled the original EU `libduel_eng.prx` and identified 12 Ritual base-reference sites.
- Native original table hashes validated (Fusion FNV-1a 0x9e3e42fd; Ritual 0x0501a681).
- `tests/run_native_recipes.sh /path/to/original/gmodule/libduel_eng.prx`: Linux/host RAM patch dry-run passed: wrong-source refusal, all 12 Ritual redirections, Fusion custom lookup, original Fusion fallback, and a strict allowed-write-set audit.
- `tests/run_dynamic_5a2.sh`: passed existing dynamic-card tests (known legacy unsigned-size warnings only).
- Source compiled under Linux host test with `-Wall -Wextra -Werror`.

**NOT VERIFIED:** PSPDEV/PSP build or runtime game behavior. This should not replace the last known-good build until the following tests pass in PPSSPP. `NATIVE_RECIPES=0` stays the safe fallback.

## PPSSPP game acceptance matrix

1. Backup all saves and the current plugin. Boot with only card 6830 and new `NATIVE_RECIPES=1`; check log `native Fusion/Ritual recipes install=0`, and the unchanged 6830 password, artwork, deck, duel, save and load.
2. Enable the 6831 *standard* Fusion TOML and its GIMs. Check card visibility in the Fusion Deck, standard Polymerization with materials 4148 and 4299, resulting monster and normal Fusion history; check original 4021 still fuses normally.
3. Enable the 6832 *non-effect* Ritual TOML and its GIMs. Check compatibility with vanilla ritual spell 6617, tribute level, hand/field placement, proper summon restrictions; check the two original Ritual monsters using 6617 still function.
4. Test deck edits, save/load and a second duel with all cards installed.
5. Check original Fusion/Ritual cards and original spells, no crashes or screen corruption. If a log reports a negative native-recipe install code, the patch was not applied; stop the test and share the log, rather than patching native constants blindly.

This bridge registers **standard data-driven recipes only**. Contact Fusions, four-or-more material Fusion variants, Fusion exceptions, dynamic Ritual Spell **effect callbacks**, and Effect/Ritual/Fusion monster custom scripts (`effect.prx`) are **not** implemented. The Ritual Spell must already have working native behavior. After in-game confirmation, investigate remaining native recipe UI paths as needed.
