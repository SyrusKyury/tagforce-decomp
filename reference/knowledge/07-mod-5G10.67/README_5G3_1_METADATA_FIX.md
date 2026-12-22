# 5G.3.1 — Lua native empty-card metadata build fix

Fixes a build-only regression in 5G.3: when `LUA_NATIVE_V2=1` and `ACTIVE_CARD_IDS=` is empty, host-side `prepare-metadata` deliberately creates a **zero-byte** `build/tf1_cards.inc`. Previously Makefile.psp demanded the file be nonempty (`test -s`), aborting with `Run host prepare-metadata first`.

The Makefile now requires only that the file **exist** in Lua Native V2 mode (`test -f`), retaining the original nonempty test for other modes. There is no runtime engine, registry or Lua behavior change; PSPDEV and PPSSPP validation remain pending.

Build as for 5G.3:

```sh
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Keep the working 5G.2.2 PRX as rollback. Validate only Dian Keto `cards/4348/effect.lua` with `gain_lp(1900)` in the first runtime test. This package is source-only, PSPDEV build not performed here.
