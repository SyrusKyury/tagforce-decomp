# TF1Effects 5G.2 — first Lua-described effect (experimental)

## Goal / baseline

Start from **5F.1 SafeLuaBridge** (the last version confirmed in PPSSPP for consecutive duels). No field polling, new MIPS hook, additional effect PRX or native summon trigger is introduced. This is a **single, existing vanilla Spell card** test: Dian Keto, EU original external **Card ID 4348**. It intentionally does **not** involve custom 6830 or the Fusion system.

The **human-facing Lua syntax** is:

```lua
return effect {
    card_id = 4348,
    resolve = { gain_lp(1500) }
}
```

The ordinary Dian Keto resolves for +1000 LP. The deliberately non-vanilla **+1500 LP** distinguishes a working Lua-driven override from silent vanilla fallback. You can change the amount in the Lua file (1..16000) and restart PPSSPP to reload, without recompiling the PRX; this first version intentionally supports **only one gain_lp operation** for this one existing card. Unsupported steps/fields must fail closed, NOT be ignored.

## What is actually connected

1. The original worker starts the existing resident 5F.1 Lua VM.
2. At startup it reads `ms0:/PSP/PLUGINS/TF1Effects/cards/4348/effect.lua` when `LUA_MINIMAL_TEST=1` was used at build time.
3. Lua runs **only during startup in the worker** and returns an author-friendly table. The compiled scalar plan is validated and published to the native code.
4. `tf1_registry_bind()` uses the existing main-effect registry (exact original card group). With no valid plan, **the 4348 override is omitted**, so the lookup falls through to vanilla. There is no Lua execution in a duel callback.
5. The native `resolve` function reads the scalar plan and calls the previously reverse-engineered **`effect_gain_lifepoints(ctx, amount)`**, with normal native scheduler completion. The original `src/cards/card_4348.c` is unchanged: the opt-in probe uses `src/cards_lua/card_4348.c`.

## Required host validation

```bash
make lua-minimal-host-test
```

This compiles and exercises the **actual 5F.1 Lua engine with the new typed plan**, tests invalid programs, 3 simulated duel lifecycles and script-driven +1500/+2000 amounts, then builds the actual registry with the C callback and checks fail-closed vanilla fallback. Host uses a system Lua 5.4 shared library where the pinned vendor sources have not been fetched. Neither host success nor a C syntax check implies PSP runtime success.

## Build

From this project root, using Fedora + Docker PSPDEV, run the following exact command. `lua-setup` fetches verified vanilla Lua 5.4.9 before compilation, exactly as in 5F.1. Stop PPSSPP before swapping plugins.

```bash
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 CARD_DIR=src/cards_lua ACTIVE_CARD_IDS=4348 ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

The opt-in build validates `ACTIVE_CARD_IDS=4348`, `CARD_DIR=src/cards_lua` and `LUA_ENGINE=1`; otherwise the build fails. **Do not combine with any other active compiled Spell card in this probe.** The dynamic TOML/graphics settings remain unchanged from your verified 5F.1 configuration.

Back up the installed, proven **5F.1** `TF1Effects.prx` before replacing it with the newly generated PRX from `release/` (see the build output for the exact path). Put `examples/5G2_4348/effect.lua` at `ms0:/PSP/PLUGINS/TF1Effects/cards/4348/effect.lua` in the PPSSPP PSP user directory. The `cards/6830` TOML, GIM files and Lua script may remain in place.

## Controlled PPSSPP validation

1. Start PPSSPP **cold**, load TF1 and check the menu comes up.
2. Check in the debug log for `5G2 plan READY card=4348 op=gain_lp amount=1500` and `5G2 original card=4348 lua status=1 ready=1`.
3. Start **one duel** (not three yet). Activate the **existing original Dian Keto** (4348). It should grant **1500 LP, not 1000**, and not require a target.
4. If this succeeds, end the duel and start a **second** duel. Confirm the same effect works after the module UID changes.
5. If the game hangs before the first duel or the effect does not change, **revert to saved 5F.1**, retain the failed 5G.2 log, and do not add other changes. The code is not yet runtime proven.

Useful focused log extraction (for a log containing older test sessions, inspect only the last current session):

```bash
grep -inE '5G2|5F1 vm|duel LOADED|duel unloaded|hook install|registry bind|MEMBLOCK_ALLOC_FAILED|Invalid memory|Exception|Fatal' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -100
```

Expected when Lua is **missing or invalid**: `5G2 original card=4348 lua status=0/-7 ready=0`. The published effect group must not contain the 4348 override. This is intentionally NOT reported as an in-duel Lua error.

## Evidence/limitations

- Host Lua parser and registry/callback tests: local verification; see `tests/test_5g2_minimal.c` and `tests/test_5g2_registry.c`.
- PSPDEV native compilation: **not available/verified in this environment**.
- PPSSPP runtime, including plugin relocation and module layout: **not yet verified**.
- `effect.lua` for other cards continues to use the 5F.1 worker lifecycle API; general dynamic effect registration is **not** part of this test.
- Native group/registry path is reused unchanged, but this opt-in build still changes the main PRX binary layout. A successful host test does not rule out the relocation-sensitive startup problems seen in 5F.2.
- This milestone does not include costs, target selectors, multi-step effects, dynamic triggers, arbitrary Lua callback execution or multi-card generic registry. Those come after the first minimal runtime proof, using the existing native probe results as backend adapters.
