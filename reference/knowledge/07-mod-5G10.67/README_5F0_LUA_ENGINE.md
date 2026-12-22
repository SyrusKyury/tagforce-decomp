# TF1Effects 5F.0 — Resident Lua Engine (experimental, 2026-11-01)

## Scope and baseline

Forked from the user-confirmed working **5D.3 Symbolic TOML v2**, **not** the experimental 5E effect-loader branch. `LUA_ENGINE=0` retains the 5D.3 execution path. `LUA_ENGINE=1` links **one Lua 5.4.9 interpreter into TF1Effects.prx** and loads any `cards/<ID>/effect.lua` belonging to a validated, discovered TOML card.

This milestone **does not hook or activate custom effects**, and **does not implement Fusion Summon triggers**, targeting or returning to hand. The example `on_fusion_summoned` function is parsed/stored but NOT invoked. No `effect.prx` is loaded or supported by the 5F.0 path. Observer functions `on_duel_start(event)` and `on_duel_end(event)` execute only on the plugin worker, never inside the duel engine.

## Reproducible vendoring

On Fedora with internet access, `make lua-setup` downloads the official Lua 5.4.9 source once and verifies SHA-256 `2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6`. Files are placed in `vendor/lua54/` and statically compiled by PSPDEV; no Lua installation is required on the PSP. For an offline build, put the exact `https://www.lua.org/ftp/lua-5.4.9.tar.gz` at `vendor/lua-5.4.9.tar.gz`, then run `make lua-setup`.

Upstream: https://www.lua.org/ftp/ (MIT License, https://www.lua.org/license.html). Source files are **not** embedded in this ZIP; the checksum-verified fetch is required once. The host unit integration test uses the official vendored Lua sources if present; without vendored sources it can fall back to the system liblua5.4.so.0 (not a substitute for a PSP build).

## Build with the original proven 5D.3 flags

One-line commands from the project root:

```
make lua-host-test
make LUA_ENGINE=1 ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

`make ... package` automatically runs `lua-setup` before Docker PSPDEV. If you have any stale `.o` from older builds, `make clean` first; the build configuration stamp already detects flag changes. **This repository has not been compiled with PSPDEV or run in PPSSPP in the author's environment.**

Copy **only** `release/PSP/PLUGINS/TF1Effects/TF1Effects.prx` to the installed plugin and the sample script `examples/5F0_6830/effect.lua` to the pre-existing `cards/6830/effect.lua`. Do **not** copy any bundled `card.toml` or GIM files over the user's own cards. Keep a copy of the known-good 5D.3 PRX. For this version, move aside or disable `cards/6830/effect.prx` to avoid confusion (the 5F.0 plugin itself never loads it).

## Lua script contract (5F.0)

```
-- cards/6830/effect.lua
return { card_id = 6830, on_fusion_summoned = function(event) return false end }
```

Lua source code must return a table containing `card_id` equal to its TOML folder ID. Optional `on_fusion_summoned` must be a function; it is **stored only, not dispatched** until a later milestone. Optional `on_duel_start(event)` and `on_duel_end(event)` run on the plugin worker, with `event.generation` and `event.card_id` (no native pointers). Their failures disable callbacks for that script for the rest of the game session. Files must be nonempty and at most 16 KiB. Only validated TOML IDs are scanned; an `effect.lua` in a folder without valid `card.toml` is ignored.

Per-script environment exposes `tf1.card_id`, `tf1.log(string)`, selected base functions, and math/string/table/utf8. No `os`, `io`, `debug`, `package`, `require`, `loadfile` or `dofile`. `luaL_loadbufferx` uses text-only (`"t"`) mode. The plugin worker runs the interpreter, never native MIPS duel callbacks. Global VM heap is capped at 1 MiB; initial chunk execution and each lifecycle observer have separate budgets of 200,000 Lua VM instructions. Errors disable only the affected script. Script C API pointer addresses are never exposed. VM persists across duels.

This is a constrained authoring API, not a security boundary against adversarial native code. The interpreter runs only on the worker; lifecycle observers are allowed, but native duel effect triggers are not dispatched.

## Expected PSP log

```
[TF1M] 5F0 vm ready lua=Lua 5.4 heap=1048576 bytes
[TF1M] 5F0 lua: Sparking Wingman Lua manifest parsed
[TF1M] 5F0 card=6830 lua loaded size=...
[TF1M] 5F0 duel begin gen=1 text=... scripts=1
[TF1M] 5F0 duel end gen=1 text=...
[TF1M] 5F0 duel begin gen=2 text=... scripts=1
```

`gen` increases across duels within the same game session. Memory addresses may differ. Missing script is not an error. Script error prints one bounded line and leaves the rest of the mod running.

For testing, start PPSSPP **from a cold launch**, open three duels in the same emulator session, exit each normally, and inspect:

```
grep -inE '5F0|duel LOADED|duel unloaded|hook install=|Invalid memory|Exception|Fatal' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -140
```

If duels hang, restore the known-good 5D.3 PRX and retain the complete log. **Do not use this build to test an effect's gameplay**: it deliberately has no effect dispatch yet.

## Validated here

- `python3 tests/test_5f0_lua.py`: builds the actual engine C code against host Lua 5.4 runtime and verifies valid manifest, invalid manifest, sandbox, duplicate IDs, infinite-loop budgets (load and observer), OOM budget, syntax error, VM restart and 3 duel lifecycle generations.
- Focused 5D.3 regressions: `run_dynamic_5a1.sh`, `run_dynamic_5a2.sh`, `run_archetypes_5d2.sh`, `run_rental_persist.sh`, `run_toml_v2.sh` passed.
- Full `tests/run_host_tests.sh` has a lengthy supplemental tail and was stopped by the tool timeout after reporting `all host tests: OK`; **do not claim a full suite pass**.
- No official Lua 5.4.9 upstream source tarball can be fetched from the analysis environment (outbound DNS unavailable). The PSP build's vendoring step and the resulting PSP PRX remain **unverified**.

Next milestone: `5F.1` exposes a limited native C API to Lua, followed by `5F.2` native effect callback bridge after lifecycle stability is proven in PPSSPP.
