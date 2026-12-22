# Milestone 4S — Direct external thumbnail GIM (EXPERIMENTAL)

**This version bypasses atlas lookup for custom thumbnails. It does not patch, synthesize, or distribute cis_all.gim.** The 4Q runtime-direct cardh/cardm path is intentionally retained without logic changes.

## Native ABI confirmed against original ULES00600

All four relevant scene PRXs call the same libehsys export, NID `0x1673F2B1`, at EBOOT text+`0x30D34`. That native function takes a command/context argument, **a pointer to the complete in-memory GIM**, and a frame index. It parses the GIM and binds native texture data. This is the missing hook that permits an **independent texture** instead of atlas surgery.

| Native scene | Coordinate JAL | Texture-binding JAL | Original imported stub |
|---|---:|---:|---:|
| moddeck | `0x123D8` | `0x123FC` | `0x1BC7C` |
| modselect_card | `0x01BE0` | `0x01C04` | `0x141D4` |
| moddeck_swap | `0x0F4EC` | `0x0F510` | `0x12D94` |
| modrecipe_viewer | `0x0109C` | `0x010C0` | `0x07CDC` |

Only **custom card ID 4661** is routed differently. In the custom path:

1. The existing preflight reads `ms0:/PSP/PLUGINS/TF1Effects/cards/4661/thumbnail.gim` once from the worker.
2. Strict GIM validation accepts **22×30 RGBA8888, one-frame, unswizzled**.
3. The image is padded to **32×32** inside the PRX's own static memory (transparent right/bottom), ensuring power-of-two texture dimensions. Its visible sprite rectangle remains 22×30. Nothing is inserted into cis_all.
4. The original coordinate helper is bypassed for this ID, and frame/U/V are set to zero.
5. The texture binding call is redirected so native libehsys reads the **private padded GIM**, not the scene atlas. The scene's existing draw commands, alpha/color, positioning and clipping continue to be used.
6. Missing/invalid GIM or failed hook validation leaves the proven donor 4007 fallback intact.

**No file I/O in drawing hooks; no modifications to card DB identity, original GIM/CIP/PRX/EBOOT or ISO.** The patch validates **both** call sites before changing either and restores both if post-patch verification fails. Runtime addresses come from the scene module loader; no hardcoded scene bases. Each dynamically loaded module receives its own matched pair of hooks.

## Build

```sh
make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

`GRAPHICS_DECODE_TRACE=1` can be added if further debugging of high/medium art is needed; not required for thumbnails.

## Install and test

Keep the 4Q working PRX as backup. Install the new 4S PRX and copy the separate `cards/4661/thumbnail.gim` to the **same memory stick directory** containing `cardh.gim` and `cardm.gim`:

`ms0:/PSP/PLUGINS/TF1Effects/cards/4661/thumbnail.gim`

The provided demo thumbnail is produced from the user's `cardm.gim` and can be replaced with any properly generated 22×30 image using:

```sh
python3 tools/thumbnail_gim.py --png /path/to/22x30.png --out-gim cards/4661/thumbnail.gim
```

The script's old `--atlas` option is not needed or used by 4S. The renderer expects only `thumbnail.gim`.

Close/restart PPSSPP after copying. Test Deck Editor, selection/rental, Deck Swap, and Recipes; the large and medium custom art must still work. Look for:

- `external art preflight card=4661 kind=2 status=0 bytes=2784`
- `external art staged mask=7`
- `thumb direct GIM module=moddeck install=0 target=4661`, and equivalent logs for the other scene modules when loaded

On error or missing thumbnails, fallback to 4007 is expected; the high/medium artwork must continue to work.

## Verification status

- **PASS**: original EBOOT export table maps libehsys NID `0x1673F2B1` to EBOOT+`0x30D34`.
- **PASS**: four original scene PRXs, relocated-JAL targets, adjacent instructions and NID import mappings.
- **PASS**: pure C GIM conversion 22×30→32×32 and padded-row integrity, malformed-input rejection.
- **PASS**: guarded coordinate and native texture-call patch-planning tests.
- **PASS**: MIPS wrapper assembled for `mipsel-none-elf`, both direct and original donor modes.
- **PASS**: existing 4Q/direct-GIM, thumbnail, and external cardh/cardm tests on original EU binaries.
- **NOT RUN**: full PSPDEV build and PPSSPP visual runtime, unavailable in this environment. This is a **playable experiment, not yet a user-verified milestone**. If it fails, revert only the PRX to 4Q and keep the external GIMs on disk.

Padding **`PADDING_SIZE=0x400000` is mandatory**.
