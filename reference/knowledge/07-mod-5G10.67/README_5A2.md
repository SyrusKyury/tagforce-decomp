# TF1Effects — Milestone 5A.2.1: multi-card registry, art and rental candidate (ID collision correction)

**Correction: use free ID 4665, not 4662. See `README_5A2_1.md` for original EHP evidence and safe migration.**

**Status: PSP runtime verification pending.** This is not a declared stable release.
Base: the user-verified 5A.1 single-card TOML loader, itself based on the 4V graphics path.
**No `effect.prx` loading.** No ISO or EBOOT file changes.

## What changed from 5A.1

- The `count > 1` startup stop is replaced by a **capability gate**: the complete H/M + thumbnail hooks are mandatory when 2+ dynamic TOMLs are installed. No unsafe bypass flag.
- The card discovery/`card.toml` registry, 24-card bound, CardInfo multi-record builder, owned per-card restriction states and deterministic internal slots from 5A.1 are reused untouched.
- `tf1_image_probe_id` uses the dynamic registry, **not an explicit `4661` check**. Missing art for one card falls back to vanilla donor 4007 without affecting others.
- External GIM staging is done once, before CardInfo publication; buffers are stored separately for each card, not in one global `s_art`. The C/MIPS renderer uses ID-specific immutable memory.
- Native CIP/CPM archive records are installed independently for each registered ID; no original record is overwritten.
- Direct thumbnail MIPS hooks now perform a bounded ID→texture-pointer lookup in an immutable table. Per-scene pending slots hold the actual GIM pointer, consumed once, rather than a boolean resolved from a single global pointer.
- Rental `modselect_card` lookup bridge checks every registered ID while preserving the original vanilla search and password gate. The original three allocations receive the adjusted `0x993 + card_count` capacity, validated against the original PRX.
- Packaging clears stale released `cards/` directories before copying currently configured card folders.

## Build (Fedora / Docker PSPDEV)

```bash
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Install `build/TF1Effects.prx` and your `cards/4661`, `cards/4665` folders in `PSP/PLUGINS/TF1Effects/`.
**Back up the previous 5A.1 and 4V PRXs, both existing card.toml files and all original personal GIM files.** The sample `cards/4665` in this ZIP has independent TOML, password and thumbnail, but uses the *same sample high/medium art as 4661* to avoid creating false artwork. Keep your own artwork if you already have it.

## Expected runtime signals

```text
[TF1M] 5A1 discovery complete count=2 added=2
[TF1M] 5A2 discovered 2 cards; native validation still required
[TF1M] 5A2 art ready count=2
[TF1M] 5A1 CardInfo RAM overlay attached count=2
[TF1M] 5A2 CardInfo id=4661 slot=2480 kind=0
[TF1M] 5A2 CardInfo id=4665 slot=2481 kind=0
[TF1M] rental index hook install=0 ... capacity=2453 cards=2
```

The discovery order does not determine the CardInfo slots. The example prints both ID mappings when CardInfo is published; the exact line order may differ.

## PSP manual acceptance test

1. Run PPSSPP with *only* 4661 first and check the original 5A.1 behavior (Deck, Rent, Swap, Recipes, H/M/thumbnail).
2. Install 4665 as well, restart PPSSPP. In Deck Editor verify both names and independent stats (4661: 1800/1200; sample 4665: 2100/1400).
3. Confirm both passwords (4661 `22222222`, sample 4665 `22222223`) and their independent unlock/restriction state. Check rental lists, recipes and deck swap.
4. Check 4661 thumbnail and the *differently tinted* sample 4665 thumbnail. High and medium sample assets are deliberately identical unless replaced with your personal 4665 GIMs.
5. Restart, reenter scenes, save and load a deck containing both IDs. Then temporarily remove 4665 and check that 4661 and all original cards still work. Reintroduce 4665 and confirm its identity hasn't changed.
6. Check rendering in a duel **without requiring any custom effects**. Test all the scenes separately; cards with special summon requirements need their own native integration.
7. If crash, absent IDs, cross-card images or rental corruption occurs, revert to the known-good 5A.1/4V PRX and provide the log.

Collect logs:

```bash
grep -E '\[TF1M\].*(5A1|5A2|art|thumb|rental|CardInfo|graphics)' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -n 180 > tf1m_5a2.txt
```

## Host checks completed

- `./tests/run_dynamic_5a2.sh`: 5A.1 parser + scanner + six-language multi-record CardInfo; 5A.2 two-card external graphics, separate pointers and thumbnail IDs; a missing medium image for card 4665 isolated from 4661; original donor 4007 unchanged.
- Clang `-target mipsel-unknown-elf` assembly: generic thumbnail and rental bridges compile.
- `test_rental_select_index_native.py`: verified original `libselect_card.prx` offsets and the three original allocation sizes.
- `test_psp_build_config.py`, `test_ownership_guard_static.py` and native 4665 thumbnail validation: pass.
- The full legacy host suite is very large and was terminated by the execution budget before completion; **do not report it as passed**.
- **PSPDEV build and actual game test cannot run in this environment.** No runtime stability assertion is made.

## Scope limits

This changes the **card insertion path**, not behavior. Fusion/Ritual TOML recipes are parsed and validated but **not yet connected to native material and summon lookup**. Special summons, effects, scripts, inherent procedures, save migration and every original card type remain pending game verification. Never claim stable full-type support just because the six host fixture files parse.

See `docs/TRACKER_5A2.md` for remaining work and release criteria.
