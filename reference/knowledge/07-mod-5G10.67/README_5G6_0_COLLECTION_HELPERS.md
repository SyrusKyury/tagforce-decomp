# TF1Effects 5G.6.0 — Lua collection helpers

**Base:** 5G.5.2 diagnostic sources, retaining the user's runtime-confirmed
5G.5.0 `resolve(ctx)` path. This milestone only adds pure-Lua helpers and
preserves C/native draw/LP/registry/selection code unchanged. New helper
implementation is tested on the host; **not yet compiled as a PSP PRX or
verified inside PPSSPP**.

## Ready-to-use API

Functions can be called directly (`any(...)`) or through `tf1` (`tf1.any(...)`).
All accept *dense array-style tables* with 1-based numeric indices unless noted.
Predicates receive `(value, index)`, so you can ignore the index when not needed.

| Function | Example | Result |
|---|---|---|
| `any(items [, fn])` | `any({1, 3}, function(n) return n > 2 end)` | `true` |
| `all(items [, fn])` | `all({2, 4}, function(n) return n % 2 == 0 end)` | `true` |
| `none(items [, fn])` | `none({1, 3}, function(n) return n % 2 == 0 end)` | `true` |
| `contains(items, value)` | `contains({"hero", "dragon"}, "hero")` | `true` |
| `contains(string, substring)` | `contains("elemental_hero", "hero")` | `true` (literal substring) |
| `index_of(items, value)` | `index_of({4, 8}, 8)` | `2`; `nil` if missing |
| `find(items, fn)` | `find({4, 8}, function(n) return n > 5 end)` | `8, 2` (value, index) |
| `count(items [, fn])` | `count({4, 8}, function(n) return n > 5 end)` | `1` |
| `filter(items, fn)` | `filter({1, 2, 3}, function(n) return n > 1 end)` | `{2, 3}` |
| `map(items, fn)` | `map({1, 2}, function(n) return n * 2 end)` | `{2, 4}` |
| `sum(items [, fn])` | `sum({{atk=5}, {atk=7}}, function(c) return c.atk end)` | `12` |

`any({})` and `none({})` return `false` and `true`, respectively; `all({})`
returns `true`. `contains` on arrays uses Lua `==` (card/table references are
compared by identity, not by deep content). Optional predicates use Lua
truthiness, in which `0` is **true**. `find` returns `(nil, nil)` on a miss;
`map` rejects a `nil` result rather than silently creating a sparse array.
The functions do not traverse dictionaries or sparse array holes.

## Example that works with the existing runtime API

Place `examples/5G6_0_4348/effect.lua` at
`PSP/PLUGINS/TF1Effects/cards/4348/effect.lua`:

```lua
return effect {
    card_id = 4348,
    resolve = function(ctx)
        local life_points = {ctx.player.lp, ctx.opponent.lp}
        if any(life_points, function(lp) return lp <= 4000 end) then
            ctx:gain_lp(1200)
        else
            ctx:draw(1)
        end
    end
}
```

When at least one player has 4000 LP or fewer, the **effect controller** gains
1200 LP; otherwise the controller draws one card. `ctx.player.lp` and
`ctx.opponent.lp` are real values sampled at effect resolution (the confirmed
5G.5 snapshot semantics). The helpers operate on local Lua arrays; they do
**not** add `ctx:monsters`, `ctx:cards`, `CardRef`, `select`, or native costs.
Those will be separate milestones.

## Implementation notes

- The source of truth is `src/lua/tf1_collections.lua`.
- `tools/embed_lua_collections.py` embeds it in
  `src/tf1_lua_collections.h`, avoiding external `require` or file reads on PSP.
  `make prepare-metadata` regenerates the header automatically before packaging.
- The helper function set is compiled **once per VM** into a registry reference
  and made available to each card's isolated environment via aliases. This
  avoids multiplying Lua bytecode per loaded card while retaining script
  isolation. No C native op gets added or changed.
- The same Lua instruction hook / 1 MiB VM allocation budget remains active
  for card scripts and for `resolve(ctx)`. The native action limit remains 8.
- The helpers can be called at script load or at `resolve(ctx)` time.

## Build and test

### Host-only

```sh
python3 tests/test_5g6_collections.py
python3 tests/test_5g5_runtime_context.py
python3 tests/test_5g4_lp_cost.py
python3 tests/test_5g3_native.py
python3 tests/test_5f1_bridge.py
python3 tests/test_5g2_minimal.py
```

### PSPDEV Docker

Run the two commands from the extracted package. **Keep
`LUA_RUNTIME_CTX=1`** (the flag that was missing during the previous vanilla
fallback). The 5G.4 cost experiment stays off for the isolated test.

```sh
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 LUA_RUNTIME_CTX=1 LUA_COST_V1=0 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 clean
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 LUA_RUNTIME_CTX=1 LUA_COST_V1=0 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Back up the working 5G.5.0 PRX, install the new `build/TF1Effects.prx` in
`~/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP/PLUGINS/TF1Effects/`,
copy the example `effect.lua` to its card directory, restart PPSSPP entirely
and open a **new duel** (not a savestate).

Smoke test with controller and opponent both above 4000 LP: **draw 1**.
With either at 4000 LP or below: **controller gains 1200 LP**. No vanilla
Dian Keto +1000 LP should run. An error at card load or during `resolve(ctx)`
should be investigated before any new native functionality is added.

## Verification

Host suites passed: 5G.6 collections (including sandbox isolation and
runtime branching), 5G.5 runtime with feature on/off, 5G.4 LP cost, 5G.3
native Lua, 5F.1 bridge, 5G.2 minimal. The actual PSPDEV build and PPSSPP
runtime of **5G.6.0** remain unverified.
