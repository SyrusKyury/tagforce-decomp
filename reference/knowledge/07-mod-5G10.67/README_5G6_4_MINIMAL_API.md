# TF1Effects 5G.6.4 — Minimal Lua API

Base: **5G.6.3**. Refactoring only: no new engine offsets, no new native actions, no effect scheduling or selection changes. Keep a backup of the user-confirmed **5G.5.0** PRX until the 5G.6.x read-only monster snapshots are verified in PPSSPP.

## Design

Keep one query primitive for obtaining native game state, `ctx:monsters(side)`, and compose generic Lua collection helpers around its result. Supported sides: `"self"` (default), `"opponent"`, and `"both"`. `ctx:monsters()` returns read-only *per-resolution snapshots*, not live CardRef objects. Hidden cards do not disclose `id` or effective stats; `atk` may be `nil` on native calculation failures.

The 5G.6.3 monster-specific helpers have been **removed completely**, including from the Lua module and the C code that exported them: `ctx:has_monster`, `ctx:monster_count`, `ctx:strongest_monster`, `ctx:weakest_monster`. No fallback aliases or deprecated synonyms remain.

Generic helpers from 5G.6.0 remain: `any`, `all`, `none`, `contains`, `find`, `index_of`, `count`, `filter`, `map`, `sum`; `max_by` and `min_by` from 5G.6.3 remain. The `tf1.` prefix is an existing alternative namespace; both refer to the same functions in an individual card sandbox. Do not add synonyms such as `exists`/`some`/`has_any`.

### Examples

```lua
local monsters = ctx:monsters("opponent")
local occupied = count(monsters)
local faceup = filter(monsters, function(m) return m.face_up end)
local dangerous = any(monsters, function(m) return m.atk ~= nil and m.atk >= 2000 end)
local strongest, index, attack = max_by(monsters, function(m) return m.atk end)
local weakest = min_by(monsters, function(m) return m.atk end)
```

`max_by`/`min_by` require a **scoring function**, not a field-name string. `nil` scores are skipped; if no valid scores exist they return `nil`. On a tie, the first matching element wins. All helpers consume dense Lua arrays; no game mutation or selection happens.

## Batch test

From the project root, using **one build command** without extra flags:

```sh
mkdir -p cards/4348 && cp examples/5G6_4_4348/effect.lua cards/4348/effect.lua && make all
```

This compiles the PRX and assembles `release/PSP/PLUGINS/TF1Effects/`. Fully restart PPSSPP, start a fresh duel, and check the effect for original Dian Keto (ID 4348).

| Opponent monster state | Expected result |
| --- | --- |
| Face-up effective ATK >= 2500 | Draw 2 |
| Face-up effective ATK 2000–2499 | Draw 1 |
| No qualifying monster (including covered cards / nil ATK) | Gain 1200 LP |

No vanilla +1000 LP should run. Test the controller swap if practical. Save the PPSSPP log if the result differs.

## Host validation

```sh
make batch-check
```

`batch-check` runs the generic collection tests, integration against mocked native field APIs, and the 5G.5 runtime regressions. A real PSPDEV `make all` compile and PPSSPP duel still require user validation.
