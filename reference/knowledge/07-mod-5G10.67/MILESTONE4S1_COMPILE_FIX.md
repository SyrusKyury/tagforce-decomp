# TF1Effects 4S.1 — compilation fix for safe 4Q-compatible fallback

This repairs a missing unconditional `if (status==0)` in
`src/tf1_thumbnail_alias.c` that made `THUMB_DIRECT_GIM=0` fail with
`else without a previous if` and undeclared variables. The change does
not claim to repair the experimental direct thumbnail rendering.

## Recommended safe build

From this project directory, **clean first** to avoid reusing object
files compiled with `THUMB_DIRECT_GIM=1`:

```sh
make clean && make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=0 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

- This keeps the **4Q-confirmed `cardh.gim` and `cardm.gim`** path and
  the **4007 donor thumbnail** path.
- `thumbnail.gim` is optional and not used for rendering in this build.
- Do NOT enable `THUMB_DIRECT_GIM=1` to fix the compilation issue: the
  user observed graphic corruption of both `cardh` and `cardm` with 4S.
- Retain the known-good 4Q PRX as rollback.

## Verification

- The changed `tf1_thumbnail_alias.c` passes host syntax checking under
  both `-DTF1_THUMBNAIL_DONOR` and
  `-DTF1_THUMBNAIL_DONOR -DTF1_THUMB_DIRECT_GIM`.
- Host regression tests of the donor hook and thumbnail format passed.
- A full PSPDEV package build and actual PPSSPP rendering have not
  been run in this environment. The direct thumbnail hook remains unsafe.
