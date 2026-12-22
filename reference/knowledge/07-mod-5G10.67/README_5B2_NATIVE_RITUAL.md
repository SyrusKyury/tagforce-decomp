# TF1Effects 5B.2 — Native Ritual Table (test release)

## Ground truth

**5B.1 Fusion is user-confirmed in PPSSPP:** ID 6830 was successfully Fusion Summoned with Polymerization and material IDs 6105 + 6106. This release retains 5B.1 Fusion's native-table technique and the three native Fusion patch sites **unchanged**.

**Ritual is experimental** until verified in the game. The original EU `libduel_eng.prx` (SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`) has 26 packed 32-bit Ritual recipes + a zero terminator at text-relative offset `0x10AFAC`. Each word stores monster (bits 0–12), spell (bits 13–25), required level (bits 26–31). In the vanilla table the original Ritual Spell **6617** maps to **6612** and **6613**, both level 8.

5B.2 keeps all 26 original entries, appends custom recipe(s), appends a terminating zero, and safely redirects the 12 validated native `LUI/ADDIU` address pairs to the plugin-owned table **in RAM**. We do not modify the native Ritual code or any game files. Added guards reject duplicate recipes, invalid kind/level or original-range collisions. Log includes the exact new table size and decoded recipes.

## Example card

`examples/5B2_ritual_6832/` is a **self-contained test example** containing `card.toml` and three **placeholder** external GIMs copied from the 4661 demonstration. These are not new artwork. Copy the whole folder to `cards/6832/` or to your PPSSPP plugin's external `cards/6832/` location as appropriate for your workflow. Avoid overwriting your working `cards/6830/` and do not install other competing 6832 folders.

`kind=4` is a non-effect Ritual Monster; `kind=5` is a Ritual Effect Monster (effects not implemented here). The TOML block:

```toml
[properties]
kind = 4
attribute = 2
type = 1
level = 8
icon = 0
rarity = 0
atk = 2500
def = 2100

[[ritual.recipes]]
spell = 6617
required_level = 8
```

Spell **6617** must be a *vanilla* working Ritual Spell, in the player's Deck. Ritual Monster 6832 belongs in the **main Deck/hand**, not the Fusion Extra Deck; prepare hand and/or field monsters whose total Levels fulfill the native Ritual Spell requirement. The existing native spell behavior controls activation, selection and summoning. The patch does not create a new Ritual Spell effect.

## Build

Retain your *working* 5B.1 build flags and append `NATIVE_RECIPES=1` (already enabled for 5B.1). Example:

```sh
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Use a backup copy of PRX and saves. Fully restart PPSSPP; **do not load a save state**. Keep the saved-game baseline and working 5B.1 PRX available.

## Expected diagnostics

```text
[TF1M] 5Bdiag preflight OK fusion=1 ritual=1; no-recipes=0
[TF1M] 5B1 native Fusion table count=95 custom=1 ptr=...
[TF1M] 5B2 native Ritual table count=27 custom=1 ptr=...
[TF1M] 5B2 Ritual recipe monster=6832 spell=6617 level=8
[TF1M] native Fusion/Ritual recipes install=0 (optional)
```

The `fusion=1` and `count=95` lines apply only if you also have the working Fusion 6830 enabled in the test. With only 6832, `fusion=0`, and no `5B1 native Fusion table` line is expected.

## Test matrix

1. Check 6830 Fusion still works normally (same Level 3+Level 5 materials), original Fusion unaffected.
2. Add 6832 and original Ritual Spell 6617 to the *main Deck*. Add monsters that can be tributed to satisfy the Level-8 requirement. Confirm both ritual card and spell become available.
3. Summon 6832 with 6617, verify tribute/consumption, graveyard, normal duel progression and card graphics.
4. Verify that 6617 can still Ritual Summon original compatible monsters 6612 or 6613 in an isolated test.
5. Save, quit and cold-start, load an ordinary in-game save (not PPSSPP save-state), repeat a duel.

For logging on Fedora Flatpak PPSSPP:

```sh
grep -inE '5B2|5B1 native Fusion|5Bdiag preflight|native Fusion/Ritual recipes install|6832' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -120 > ritual_5b2_log.txt
```

If the log says `install=-...`, or shows fewer than 27 Ritual recipes, **do not retry with changed native constants**; send the log and revert to 5B.1.

## Verification vs. unknowns

- Verified statically on the original EU binary: original 26 packed recipes, 12 address references, two original `6617` associations, data format, source SHA.
- The accompanying Linux host-test copies the original table and checks all 12 pointer redirects and a strict write-site allowlist in **two scenarios** (Fusion+Ritual, Ritual-only). It does not execute the PSP duel.
- **Not verified in PPSSPP or compiled with PSPDEV in this environment**. The native 6617 spell may impose additional conditions; only an in-game summon can confirm compatibility for custom 6832.
