# Milestone 4N — External artwork staging (NOT renderer injection)

## Confirmed stable base

This source is derived from Milestone 4M, confirmed in PPSSPP by the user: **the three visual appearances of card 4661 correctly use donor 4007**. The original 4L cardh/cardm RAM alias and 4M thumbnail hooks are intentionally unchanged. CardInfo, passwords, rental, all vanilla effects and the mandatory 4 MiB padding remain unchanged.

## What was newly implemented

- `tf1_graphics_native.c` converts a user-provided standard DXT1 `cardh.gim` (128x64) into the original 4096-byte game archive slot; it handles the original TF1 truncated GIM slot explicitly, not by assuming that all GIM files are 4096 bytes.
- The same module extracts 2048-byte raw DXT1 pixels from a 64x64 `cardm.gim`. **The game's cardm payload is not a GIM**; passing a complete GIM to the native read path would be wrong.
- The optional `EXTERNAL_GIM_PREFLIGHT=1` PSP worker loads `cards/4661/{cardh,cardm,thumbnail}.gim` through the existing bounded `sceIo` adapter, converts/stages large and medium assets in immutable static storage, and stores the thumbnail unmodified for a future atlas adapter. Missing or invalid assets cause no modification of the proven native donor mapping.
- All I/O is performed once from the existing worker, never from a render callback. No newlib malloc or extra PRX modules. The source organization is ready for additional custom IDs when the renderer adapter is implemented; this phase intentionally uses only verified card 4661.

**Important: The native renderer is NOT connected to the staged buffers in this version. 4N is NOT a playable custom-graphics replacement.** The 4M donor remains visible even if external GIM files are present. The requested full integration still needs proof of native buffer lifecycle and a separate atlas-thumbnail adapter. Do not test 4N for visible changes: none are expected.

## Paths

`ms0:/PSP/PLUGINS/TF1Effects/cards/4661/cardh.gim`
`ms0:/PSP/PLUGINS/TF1Effects/cards/4661/cardm.gim`
`ms0:/PSP/PLUGINS/TF1Effects/cards/4661/thumbnail.gim`

## PSP compile (optional only for validating GIM file I/O, not graphics display)

```sh
make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 EXTERNAL_GIM_PREFLIGHT=1 PADDING_SIZE=0x400000 package
```

Staged records will appear in logs as `[TF1M] external art preflight card=4661 kind=0/1/2 status=...` and `staged mask=...`. These lines report successful data read/staging only and must not be confused with a texture actually displayed.

If no preflight is desired, omit `EXTERNAL_GIM_PREFLIGHT=1`, in which case the exact 4M rendering path is preserved.

## Evidence and limitations

- `make graphics-test EBOOT_ORIGINAL=... CIP_ORIGINAL_ZIP=...`: PASS, 10 original CIP/CPM indexes.
- `make thumbnail-test EBOOT_ORIGINAL=... CIP_ORIGINAL_ZIP=...`: PASS, three exact PRX callsites and donor descriptor.
- `make external-gim-test CIP_ORIGINAL_ZIP=...`: PASS, exact 4096/2048-byte native payload results against the user's original EU CIP/CPM.
- `cc -fsyntax-only` PSP preflight adapter with API declaration stub: PASS; this is **not** PSPDEV PRX compilation.
- Full host regression suite was attempted but did not complete within tool timeout; do not claim a complete pass.
- PSPDEV linking and PPSSPP runtime of 4N: NOT executed.

The 4M version remains the recommended playing/testing build until an external artwork integration can be validated in PPSSPP.
