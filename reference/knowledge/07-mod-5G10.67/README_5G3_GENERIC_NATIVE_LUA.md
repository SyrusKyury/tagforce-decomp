# 5G.3 — Generic native Lua plan registry (experimental)

**Baseline:** forked exclusively from **5G.2.2 Lua-only Boot Fix**, which the user confirmed at +1500 LP and +1900 LP in PPSSPP. The **5G.2.2 ZIP remains the recovery baseline**. This is an opt-in source upgrade; it is *not PSP runtime-proven* until the user tests it.

## What this milestone does

- Eliminates the card-specific C registration for ID 4348 **in `LUA_NATIVE_V2=1` mode**: `ACTIVE_CARD_IDS` must be empty; no card source is compiled.
- At plugin worker startup, reads directory names under `ms0:/PSP/PLUGINS/TF1Effects/cards`. An existing original card with **exactly one verified mapping to one original main group** and a valid `<ID>/effect.lua` produces one immutable native program (maximum 24 scripts, maximum 8 operations each).
- The existing PSPModBase lookup hook and 5G.2.2 Lua-only startup path remain. The registry publishes a normal sorted native group entry and shares **one** resolver callback across all selected original IDs. Lua runs only in the worker, never from native callbacks.
- Supported authoring operations in this milestone: `gain_lp(N)` where 1 <= N <= 16000 and `draw(N)` where 1 <= N <= 5. They may be composed in a sequence. These are *synchronous* native operations, **not** a general asynchronous selection protocol.
- Unsupported `cost`, `select`, `check`, `optional`, filters, secondary registries, multi-group effects and all other DSL features are explicitly rejected, with no override. Invalid or missing scripts leave vanilla effects intact.
- Existing cards need only `effect.lua`, no `card.toml`. The script's `card_id` must match the numbered folder. Original effect *timing, activation, limits and secondary policies* are **not guaranteed** for every ID merely because a main group is mapped. Mapping is not proof of full compatibility; initially test **only 4348**.

### First in-game smoke test — **one card, one operation**

Leave *only* `cards/4348/effect.lua` installed, with:

```lua
return effect {
    card_id = 4348,
    resolve = {
        gain_lp(1900)
    }
}
```

For in-game validation, do NOT install `examples/5G3_4348/effect_multi_host.lua`. Multi-step native sequencing has passed host tests but not the PSP gameplay test. Also leave the Fusion 6830 folder out while isolating the test.

Build from the new extracted folder (PSPDEV via Docker):

```bash
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

**Do not use `ACTIVE_CARD_IDS=4348` or `CARD_DIR=src/cards_lua` in this mode**: that is the older per-card C pipeline. `ACTIVE_CARD_IDS=` must be empty.

Before installing, back up the working 5G.2.2 PRX. Exit PPSSPP before replacing the PRX; rerun PPSSPP to reload the Lua script. Record whether the duel starts and whether Dian Keto awards +1900 LP. New log markers:

- `5G2.2 Lua-only mode (no custom card.toml); starting effect worker`
- `5G3 plan READY card=4348 group=0 ops=1`
- `5G3 original script scan plans=1`
- `registry groups=1,0,0,0`
- `5G3 native registry active programs=1`

Read only filtered log lines, since PPSSPP can produce gigantic logs:

```bash
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aF '[TF1M]' "$LOG" | tail -n 70
```

## Host validation (completed; PSPDEV and PPSSPP not available in author's environment)

```bash
make lua-native-v2-host-test
python3 tests/test_5f1_bridge.py
python3 tests/test_5g2_minimal.py
```

Checks cover original group map, two distinct original IDs, sequential actions, fallback, invalid operations, `card_id` validation, directory scanning, registry publication, loading across three consecutive simulated duels and no plan left after VM shutdown.

## Subsequent expansion

Add `cost`, `select`, `optional`, target persistence and other previously reverse-engineered primitive adapters to the **same** shared native program and native scheduler contract. Do not expose implementation offsets, slot numbers or thread scheduling to card authors. Complex effects must not be approximated with immediate C actions inside `resolve`.
