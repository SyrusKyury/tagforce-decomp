# Milestone 4V — per-request thumbnail texture handoff (experimental)

## Root cause grounded in 4U logs and original libselect_card.prx

`coord=12 bind=0 mask=2 gim=092808F0` shows coordinate wrapper received ID 4661.
`bind=0` did NOT show that the texture binder had never run: the old
binder counted hits only if `lhu 0(s2)==4661`. In the original
`modselect_card` at 0x1BD4, **a3 is set from t1**, and the caller preserved
**s2 from the outer function's a3** at 0x1BC8. The original card descriptor
is not guaranteed at 0(s2), so the custom branch could never fire.

## Change

Coordinate hook resets a per-module one-shot marker on every invocation and
sets it only when it receives 4661, module mask is enabled and the native GIM
pointer is ready. Binder at call_off + 0x24 consumes that marker, substitutes
only a1 (GIM) and a2 (frame 0), then tail-calls the original relocated import.
The request marker is cleared BEFORE the binder returns and is module-scoped;
ordinary cards always use the original atlas. No GIM/CIP/CPM changes.

The previous 4U DXT1 32x32 thumbnail native GIM and 4Q cardh/cardm routines
remain unchanged. `PADDING_SIZE=0x400000` remains mandatory.

## Diagnostics

`thumb direct hits coord=N bind=M bindall=T mask=X gim=...`:
- coord: 4661 coordinate requests;
- bind: times custom GIM was actually selected;
- bindall: all visits to patched texture-binding calls;
- mask: installed module bitmask;
- gim: pointer to validated thumbnail GIM.

The only runtime confirmation is a full PPSSPP test. The source and assembly
are not a substitute. Keep the user's confirmed 4S.1 `THUMB_DIRECT_GIM=0`
PRX as fallback if the 4V produces a graphical regression.

Build:

```sh
make clean && make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```
