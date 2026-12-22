# TF1Effects Milestone 4Q — Native in-memory GIM records (experimental)

## What changed relative to the confirmed-working 4O.2

4P/4P.1 attempted to swap the argument at `EBOOT+0x4DE58` but no custom art
was seen during testing. The majority of the donor's on-disc resource path can
be scheduled through `EBOOT+0x4E14C` and will not necessarily visit that JAL.
The 4P argument-swapping hook is deliberately **not included** in this 4Q
source. It is based on the user's confirmed working 4O.2.

4Q instead reuses the existing original 4L interception of the archive index
getter `EBOOT+0x4E2E0` and the existing 4O2 image-request ID hook. For the
verified EU ULES00600 EBOOT, original instructions show that a nonzero
archive record first word (without bit 31) and second word >=17 select the
**already-resident payload** branch: no asynchronous disk read is scheduled.

When a complete external GIM has been validated and staged, 4Q places an
in-memory record only at ID 4661 in the corresponding RAM archive index:

- `record[0] = 1` (nonzero, no disk-sector high bit)
- `record[1] = (uint32_t) staged_payload_ptr` (32-bit aligned memory pointer)

The original 4007 record is NEVER changed. The existing donor fallback is
preserved when a GIM is absent/invalid or an unknown original record exists.
Before the real archive lookup, the image ID hook keeps 4661 (instead of
rewriting to 4007) only when its matching asset is ready.

The source data passed through the native game's existing decoder:
- **High:** the whole 4224-byte validated PSP GIM. The original on-disc cardh
  slot was truncated to 4096 bytes, but the complete external 128-byte trailer
  is retained for in-memory native decoding.
- **Medium:** 2048-byte raw DXT1 payload extracted from the validated 2176-byte
  one-frame PSP GIM, matching the original medium slot.
- **Thumbnail:** **unchanged**. The proven 4O.2 donor thumbnail hook continues
  to operate in Deck Editor, Rental, Deck Swap, and Recipes.

## Build

Start from an extracted source ZIP, within the project directory:

```sh
make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 \
  IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 \
  EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 GRAPHICS_DECODE_TRACE=1 \
  PADDING_SIZE=0x400000 package
```

The project ZIP includes the *two GIMs supplied by the user* in
`cards/4661/`. The `make package` target copies them, separately from the PRX,
into `release/PSP/PLUGINS/TF1Effects/cards/4661/`.

In PPSSPP, install under:

```
ms0:/PSP/PLUGINS/TF1Effects/TF1Effects.prx
ms0:/PSP/PLUGINS/TF1Effects/cards/4661/cardh.gim
ms0:/PSP/PLUGINS/TF1Effects/cards/4661/cardm.gim
```

## Logs / testing

Expected once-per-archive records, if the new source path is reached:

```
[TF1M] external art preflight card=4661 kind=0 status=0 bytes=4224
[TF1M] external art preflight card=4661 kind=1 status=0 bytes=2176
[TF1M] external art staged mask=3 ...
[TF1M] direct cardh RAM 4661 source installed
[TF1M] direct cardm RAM 4661 source installed
```

If a direct-record line appears, the game's index has been modified; this
**does not alone prove the final texture rendered correctly**. Check visually.
For runtime issues, restore the confirmed-working 4O.2 PRX immediately.

## Verification and limitations

PASS: original EBOOT SHA-256 and 12 precise instructions on both relevant
branches, RAM record tests including 4007 immutability, custom ID selection
with per-kind fallback, 4 thumbnail callsite signatures, 10 original archive
index checks, original native GIM conversion tests, PSP-facing C syntax checks.

This is still an **experimental** integration. PSPDEV compilation and actual
PPSSPP display have not been performed in this execution environment.
No ISO, EBOOT, original PRX/CIP/GIM or game save is modified. The required
`PADDING_SIZE=0x400000` remains enabled. Vanilla card effects are unaffected.
