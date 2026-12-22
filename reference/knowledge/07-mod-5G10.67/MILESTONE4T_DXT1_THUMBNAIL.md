# TF1Effects — Milestone 4T: independent DXT1 thumbnail (EXPERIMENTAL)

## User-observed regression and change

4Q is the confirmed-good runtime base. 4S changed the source of textures via
scene-local native libehsys bind hooks; the user observed severe GPU corruption
of both cardh/cardm when direct thumbnails were enabled. 4S.1 disabled those
hooks and restored normal graphics. This 4T experiment retains the hook sites
but removes the **RGBA8888 -> 32x32** runtime conversion. Instead it loads a
**single-frame canonical 32x32 DXT1 GIM (640 bytes)**, matching the proven
cardh/cardm native texture compression. The source image remains **22x30** and
is padded to 32x32 by the offline PNG converter, not the plugin or an atlas.

The PRX retains the game's native 4Q high/medium artwork path, uses independent
GIM memory, and aligns all external artwork buffers explicitly to 16 bytes.
The original seven-frame cis_all.gim and its RAM image are never modified.
On a missing/invalid thumbnail, the existing 4007 fallback applies.

## Install

**Required:** use the thumbnail.gim bundled in this archive (640 bytes); the
old 4S 22x30 RGBA8888 thumbnail.gim (2784 bytes) is deliberately rejected.
Copy thumbnail.gim to the same `PSP/PLUGINS/TF1Effects/cards/4661/` folder as
cardh.gim and cardm.gim. The other GIMs are unchanged.

Build from this directory (run one full clean build; keep PADDING_SIZE):

```sh
make clean && make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

For another thumbnail, use a 22x30 PNG (Pillow required):

```sh
python3 tools/thumbnail_gim.py --png /path/to/thumbnail.png --out-gim cards/4661/thumbnail.gim
```

## PPSSPP validation

- Close PPSSPP fully before installing the rebuilt PRX and replacing the GIM.
- Check the 4661 high and medium cards first, then the thumbnail in Deck,
  Rent, Deck Swap and Recipes.
- Expected log: `external art preflight card=4661 kind=2 status=0 bytes=640`
  and `external art staged mask=7`.
- If any corruption returns, restore the **4Q** PRX or compile the included
  project with `THUMB_DIRECT_GIM=0`; do **not** overwrite the original assets.

## Verification status

- PASS: native GIM validation, 640-byte copy/strict error handling, call-site
  signatures on all 4 original scene modules, original EBOOT NID mapping.
- PASS: donor fallback test and safe-format metadata consistency.
- NOT VERIFIED: full PSPDEV linking and live PPSSPP rendering. This is a new
  hypothesis-based graphics fix, not a confirmed working milestone. If direct
  substitution itself causes GPU state corruption, we must isolate/restore
  the native renderer state instead of further changing the picture data.
