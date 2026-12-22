# Milestone 4M — Thumbnail donor hook (EU ULES00600)

## Scope and baseline

This is an **experimental source build**, derived from Milestone 4L (user-confirmed functional in PPSSPP). Only thumbnail coordinate resolution is modified by the new flag `THUMBNAIL_DONOR=1`. The verified 4L `cardh`/`cardm` RAM index alias, CardInfo overlay, rental, password, six European languages, vanilla effects, and **PADDING_SIZE=0x400000** are preserved.

The current fallback uses Custom Dragon external ID 4661 and visual donor 4007 (native internal/atlas slot 1). No GIM files are required for this test. The external GIM reader remains groundwork only: it is **not** wired to the game's texture renderer.

## What changed

- New `src/tf1_thumbnail_alias.c` and `src/tf1_thumbnail_alias_bridge.S`, with a small header.
- Three opt-in `JAL` hooks, one each in EU `moddeck`, `modselect_card`, and `moddeck_swap`, placed at the unique call to each module's thumbnail atlas coordinate helper. Rather than replacing the card ID in CardInfo, the bridge substitutes a read-only, two-`uint16_t` descriptor `{4007, 1}` **only when descriptor[0] == 4661**. The native coordinate routine executes unchanged and returns to the original call site.
- Hook installation checks PRX-specific instruction signatures, module text bounds, same MIPS jump region, and the native original target. The loader applies an `R_MIPS_26` relocation to these JALs, so runtime signatures are based on `module_text_base + helper_offset`, **not the unrelocated file bytes**. Failed patch verification restores the correctly relocated native call.
- Loader polling is gated by CardInfo readiness and original ownership guard, and has bounded logging. Other cards do not receive a substituted descriptor.

Native original SHA-256 fingerprints:
- libdeck.prx: `ce86d254681028383e8f63f492f735cc84b74a9fb71d4b0436f317fc051aa7d6`
- libselect_card.prx: `677a7ef62dcf1b5805036e7a8ddeddc5feafa710be87240837e0c2a1fb07f64a`
- libdeck_swap.prx: `a1acb6c3ee3d8e683d96d54000e215970403c39820ce107433751ea8183cdb14`

## Build for PPSSPP

From this project's root, with Docker/PSPDEV set up:

```sh
make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 PADDING_SIZE=0x400000 package
```

Artifact: `release/PSP/PLUGINS/TF1Effects/TF1Effects.prx`. Back up the previously confirmed 4L PRX before replacing it. **Do not place the original EBOOT or PRXs in the game's plugin directory.** Do not modify ISO/CIP/GIM/EHP or original PRXs.

## PPSSPP verification checklist

1. Start the game; verify card 4661 is present and all large/medium artwork, CardInfo text and rental behavior from 4L still work.
2. In the Deck Editor, select 4661. Check whether the **small thumbnail** changes from the card back to the donor's thumbnail. Verify nearby vanilla thumbnails are unchanged.
3. In the rental screen, select 4661. Check whether the **small thumbnail** changes from Final Insect LV3 to the donor's. Confirm ability to rent.
4. Check deck editing, switching, full card Details, and duel remain stable. Do not assume every scene uses one of these three calls.
5. In the PPSSPP log, look for lines such as:
   `[TF1M] thumb atlas donor hook module=moddeck install=0 target=4661 donor=4007`
   and the equivalent `modselect_card` / `moddeck_swap` lines **when that module is loaded**. `install=0` confirms installation, **not** that the thumbnail render was reached.
6. If an installer logs a negative status, or thumbnails are unchanged, save the log and screenshot and return to the known-good 4L PRX. Negative statuses must not be treated as successful patches.

## Tests / limits

- `make thumbnail-test EBOOT_ORIGINAL=/path/to/TF1_EBOOT_ORIGINAL_VERIFIED.elf CIP_ORIGINAL_ZIP=/path/to/original_assets.zip` — passing original binary checksums, R_MIPS_26 relocations, helper/atlas site signatures, donor index and host installer tests.
- `make graphics-test EBOOT_ORIGINAL=... CIP_ORIGINAL_ZIP=...` — passing Milestone 4L RAM alias tests, unchanged in this release.
- Assembly of the two MIPS thunks checked with `clang --target=mipsel-unknown-linux-gnu` and inspected with `llvm-objdump -dr` (HI16/LO16 relocations present).
- Complete host regression shell script was attempted but exceeded available execution time; this release is **not** a runtime-validated PRX. PSPDEV and PPSSPP were unavailable here.

## Next step if this experiment works

Keep the proven descriptor mapping and replace the temporary donor sprite with the user's external `cards/<id>/thumbnail.gim`. That will require a separate path into the atlas renderer/cache, not merely a file reader.
