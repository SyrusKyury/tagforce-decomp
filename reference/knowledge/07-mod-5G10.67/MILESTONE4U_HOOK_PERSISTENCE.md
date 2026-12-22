# TF1Effects 4U — Persisted thumbnail hook pair + diagnostics (EXPERIMENTAL)

4T logs: cardh, cardm, thumbnail all staged (mask=7), modselect_card hook
reports install=0 and then install=-2. The 4T periodic module scan clears
its `g_tf1_thumb_bind_mask` on that -2, leaving the custom coordinate and
GIM bind wrappers in donor mode even though the GIM was loaded.

4U first checks the **two exact patched JAL instructions** (coordinate
helper + GIM binder). If both still match our wrappers and module base,
maintain the enabled mask; if either differs, fail closed to donor. Never
write a partial pair. For new modules both original signature checks remain
mandatory. The build also counts custom-ID entries into both wrappers
without printing from the rendering callback. The background worker reports
`[TF1M] thumb direct hits coord=... bind=... mask=... gim=...` up to 12 times,
and when failing prints actual/expected JAL words (`thumb pair ...`).

Build clean with the same 4T flags, including THUMB_DIRECT_GIM=1 and
PADDING_SIZE=0x400000:

```sh
make clean && make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```
 Use the 640-byte 32x32 DXT1 thumbnail.gim. No atlas
modification, no GIM changes, no regression to cardh/cardm.

The hook-status diagnosis is grounded in PPSSPP logs; appearance of a custom
thumbnail remains UNVERIFIED until the user tests live. If cardh/cardm break,
restore the confirmed 4S.1 build with THUMB_DIRECT_GIM=0.

Log filter for one test after full reboot (tail 100):
```sh
grep -E '\[TF1M\].*(external art preflight|thumb direct|thumb pair)' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -n 100 > ./tf1m_thumb_4u.txt
```
