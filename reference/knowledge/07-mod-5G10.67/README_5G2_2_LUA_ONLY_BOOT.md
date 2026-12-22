# 5G.2.2 — Lua-only original card startup fix (Dian Keto 4348)

## Diagnosed regression

5G.2.1's `module_start` called `tf1_dynamic_scan_once()` while `DYNAMIC_CARDS=1`.
If `cards/4348/` contained `effect.lua` but no `card.toml`, the directory scan
correctly returned zero *new* cards; the old startup code incorrectly treated
that as a fatal condition and exited before the Lua worker was even created:

```
[TF1M] 5A1 skip id=4348 missing card.toml
[TF1M] 5A1 discovery complete count=0 added=0
[TF1M] 5A1 no valid TOML cards; vanilla untouched
```

## Fix, intentionally narrow

If discovery returns **exactly zero**, and Lua support is compiled in, start
`MainInit()` immediately after configuring the plugin's own injector base.
This creates the **existing worker** and lets the previously implemented 5G2
loader, native effect registry and 5G2.1 lookup trace run. Critically the
original-card-only route skips the EBOOT inventory, graphics and custom-card
hooks, because there are no custom cards to publish. If discovery fails with
an actual negative error, startup still stops. For builds without Lua, old
zero-card behavior is retained. Nonempty custom-card rosters still use the
same existing startup sequence.

The existing `tf1_try_install_card_db()` checks the ownership guard and is a
no-op without it. Rental index installation also checks the dynamic count.

This is **not** a fix for any unresolved native lookup-group or Dian Keto
`slot4` issue. It fixes the fatal zero-card startup and unlocks the existing
5G2.1 diagnostic evidence. The PSP build and PPSSPP gameplay are NOT verified.

## Test only original Dian Keto

Keep exactly `PSP/PLUGINS/TF1Effects/cards/4348/effect.lua` (no `card.toml`).
Do not restore the custom Fusion card during this isolation test.

Host checks:

```sh
python3 tests/test_5g2_2_boot_path.py
python3 tests/test_5g2_minimal.py
```

PSPDEV build (same flags as 5G2.1):

```sh
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 CARD_DIR=src/cards_lua ACTIVE_CARD_IDS=4348 ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Back up the last functional PRX, install the newly built PRX and restart
PPSSPP. Check that the log includes `5G2.2 Lua-only mode`, `MainInit worker`,
`5G2 plan READY`, `duel LOADED`, `hook install`, `5G2.1 lookup trace enabled`.
Then activate Dian Keto once and check 5G2.1 counters for **which stage** fails.
No claim is made that the LP change will already work.

Command, after closing PPSSPP:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aF '[TF1M]' "$LOG" | tail -n 80
```
