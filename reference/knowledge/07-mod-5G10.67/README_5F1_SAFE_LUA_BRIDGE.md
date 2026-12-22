# TF1Effects 5F.1 — Worker-only Lua bridge (experimental, 2026-11-01)

## Baseline and the actual scope

This branch is a minimal additive change **on the PSP-verified 5F.0.1 heap-capped Lua build**, NOT on 5E dynamic-effect-loader experiments. The user successfully launched TF1 and three consecutive duels with 5F.0.1. Keep the working 5F.0.1 TF1Effects.prx backed up. All custom TOML, GIM, native Fusion/Ritual paths and the `PSP_HEAP_SIZE_KB(2048)` setting remain in place.

**NO native effect callbacks are registered by 5F.1.** No new MIPS hook or target-selection logic was added. The `on_fusion_summoned` Lua callback is not called by the PSP game in 5F.1. `tf1_lua_observe_fusion()` is an explicitly worker-only, C-to-Lua entry point that is exercised by host integration tests; wiring it to verified native events is future 5F.2 work. It returns *intent* (boolean), not a gameplay action. Do not use it from MIPS hook callbacks.

## New Lua features

Each loaded card gets `tf1.bridge_version=1`, `tf1.card_id`, `tf1.log(string)`, `tf1.duel_active()` and `tf1.duel_generation()`. These expose scalars only, never native pointers, MIPS addresses, function pointers, engine objects or mutable game state.

`on_duel_start(event)` and `on_duel_end(event)` run on the existing plugin worker, with `event.card_id`, `event.generation`, and `event.kind` set to `on_duel_start`/`on_duel_end`. At start, `tf1.duel_active()` is true; at end it is false (before calling the end observer). Script tables remain resident in the same Lua VM across duels.

The next-stage C `tf1_lua_observe_fusion(card_id, controller)` (called only by host tests so far) validates `controller` as 0 or 1, requires a live duel, and invokes the matching script's `on_fusion_summoned(event)` with `event.kind='fusion_summoned'`, `event.card_id`, `event.generation`, `event.controller`. This callback MUST return a boolean. It is a request/decision only. It does not select a target, return cards to hand, or cause in-game changes.

Budgeted execution, 1 MiB Lua VM allocator, 2 MiB PSP newlib heap, maximum script size (16 KiB) and maximum 24 scripts are retained. Script errors and wrong return types disable only that script. The `io`, `os`, `package`, `debug` and loader functions remain unavailable to card scripts.

## Startup diagnostic improvement

The 5F.0.1 PPSSPP grep showed the VM initialized and loaded duel modules, but the attached filtered log **did not prove** that `cards/6830/effect.lua` loaded. In 5F.1 the worker always prints:

```
[TF1M] 5F1 vm ready lua=Lua 5.4 heap=1048576 bridge=1
[TF1M] 5F1 script scan discovered=... loaded=... missing=... errors=...
```

If no script is loaded it prints a WARNING. Successful sample manifest displays `5F1 card=6830 lua loaded size=...` and `5F1 lua: 6830 script loaded; bridge v1`.

## Compiling and installing

From project root, run:

```
make lua-bridge-host-test
make LUA_ENGINE=1 ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

This process downloads the SHA-256-pinned official Lua 5.4.9 source if not already present. Compile through your local Docker PSPDEV image; PSPDEV compilation was not available in the preparation environment. Do not add `ACTIVE_NEW_CARD_IDS=6830`; the TOML card is discovered dynamically. The main plugin only, not individual card PRXs, is compiled.

Close PPSSPP and back up the working `TF1Effects.prx` before installing the newly generated `release/PSP/PLUGINS/TF1Effects/TF1Effects.prx`. **Do not replace your customized `cards/6830/card.toml` or GIM files**. To install the 5F.1 example, copy `examples/5F1_6830/effect.lua` to `~/.var/app/org.ppsspp.PPSSPP/PSP/PLUGINS/TF1Effects/cards/6830/effect.lua`. Individual `cards/6830/effect.prx` is NOT loaded by this branch and should remain disabled.

Before launching duels, confirm a fresh log shows `script scan ... loaded=1` (or greater) and a `card=6830 lua loaded` line. If the script is missing, the game will still run but you are not testing Lua script callbacks.

Run 3 sequential duels in one PPSSPP session and use:

```
grep -inE '5F1|duel LOADED|duel unloaded|hook install=|MEMBLOCK_ALLOC_FAILED|Invalid memory|Exception|Fatal' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -150
```

Expect `on_duel_start OK gen=1..3` and `on_duel_end OK gen=1..3`, and the sample's `6830 duel start/end #1..3` log entries. This proves lifecycle callback dispatch only, not that the Fusion effect is implemented.

## Tests and verification level

- `python3 tests/test_5f1_bridge.py`: **PASS** (real `src/tf1_lua_engine.c` compiled and run with host Lua 5.4). Covers 3 duels, scalar API, event payloads, positive/negative boolean, wrong type, infinite loop, isolation, invalid state, missing ID.
- `python3 tests/test_5f0_lua.py`: **PASS** (existing engine regression).
- Focused 5D.3 regression scripts: `run_dynamic_5a1.sh`, `run_dynamic_5a2.sh`, `run_archetypes_5d2.sh`, `run_rental_persist.sh`, `run_toml_v2.sh`: **PASS** (some pre-existing host warnings).
- PSPDEV PRX compilation and PPSSPP runtime of **this** new 5F.1 version: **not yet verified**.

## Next technical milestone

5F.2 should capture the game's real Fusion Summon event using a **single resident C callback/trampoline**, translate engine handles to scalar IDs, and queue a bounded event for the Lua worker (NOT invoke Lua inside the native callback). It must validate module UID/generation at every duel, handle unload/reset and queue overflow, and keep game effects disabled until event observation is proven. Native targeting and return-to-hand follow after a stable 3-duel observation. Do not infer native event structure from Lua alone.
