# TF1Effects 5G.8.0 — Dynamic activation conditions

**Starting point:** 5G.7.1 Dynamic Costs, user-confirmed working in PPSSPP on 2026-11-02. This 5G.8.0 release has passed host tests; **PSPDEV build and PPSSPP runtime are NOT verified**. Keep the 5G.7.1 PRX for rollback.

## Minimal Lua API

```lua
return effect {
    card_id = 4348,
    condition = function(ctx)
        return ctx.player.lp > 4000
    end,
    cost = function(ctx)
        ctx:pay_lp(200)
    end,
    resolve = function(ctx)
        ctx:draw(1)
    end
}
```

`condition(ctx)` is optional. It must return exactly `true` or `false`, and it is evaluated when TF1 invokes the native feasibility callback (`slot2`), with the same immutable game-state snapshot used to evaluate a dynamic cost. **No native effect actions or payments** are available in the condition phase. `ctx.player.lp`, `ctx.opponent.lp`, `ctx:monsters(side)`, and generic Lua helpers such as `any`, `count`, `filter`, `max_by` are available; these are read-only observations. A false condition simply prevents activation for that query, without disabling the card. A Lua error or a non-boolean result causes a fail-closed callback error.

If both callbacks are supplied, native `slot2` calls Lua `condition(ctx)` first. If it returns true, Lua `cost(ctx)` runs using the **same snapshot** and returns a scalar cost to be frozen and checked for native affordability. Native `slot3` pays the previously frozen cost exactly once. Native `slot0` subsequently calls `resolve(ctx)` using a fresh snapshot. This reuses the 5G.7.1 mailbox and cost guards; it does **not** add another VM or a second payment mechanism.

When no cost exists, `slot2` is installed but `slot3` is **not** installed. Existing scripts without `condition` keep their old behavior, including static costs and dynamic costs.

**Current semantic limit:** a condition returning true establishes eligibility for the *slot2 query*, but it does not introduce a new global transaction system that can guarantee that all facts remain unchanged through later native UI interactions. The game still owns callback ordering and any fresh feasibility queries. `select` and `ctx:select()` are not part of 5G.8.0.

## One-command build

```
mkdir -p cards/4348 && cp examples/5G8_0_4348/effect.lua cards/4348/effect.lua && make all
```

All existing Makefile defaults remain intact. Install the new PRX and the script; cold-restart PPSSPP. No additional flags required.

Host-only tests:

```
make batch-check
```

(`make condition-check` is a shorter targeted host test.) The new suite checks the three callback slots, changing activation eligibility, both controllers, same-snapshot frozen dynamic costs, rejection of a false condition without evaluating the cost, read-only monster queries, static cost, illegal actions in `condition`, and nonboolean results.

## PPSSPP validation matrix

Use the exact included script, with **no new card effects enabled**:

| LP before activation | Expected |
|---|---|
| 5000 | Activation allowed; pay 200 LP once, then draw one card; 4800 LP afterwards |
| 4000 | Activation unavailable; no LP paid; no card drawn |
| 4200 | Activation allowed; pay 200 LP once, then draw one card; 4000 LP afterwards |
| 200 | Activation unavailable even though the native 200-LP cost is not affordable |

Then optionally test a monster-dependent condition:

```lua
condition = function(ctx)
    return any(ctx:monsters("opponent"), function(m)
        return m.face_up and m.atk ~= nil and m.atk >= 2000
    end)
end
```

It should only permit activation when the opponent has a face-up monster with known effective ATK >= 2000. Facedown monsters expose no identity or stats.

A failed host test or duel startup issue should be treated as a regression; reinstall the already confirmed 5G.7.1. For debug output, use:

```
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G5|5G7|runtime failure|load failed|registry groups)' "$LOG" | tail -n 90
```

## Selection design — next isolated milestone, not implemented here

The already reversed and existing native APIs are:
- `slot1` (`accept_candidate`) validates field-target candidates on the game thread, without calling Lua from an input/UI callback.
- `slot4` (`select_target`) invokes `TF1_DUEL_FIELD_TARGET_SELECT_OFFSET` to show the native target picker and persist selection operands.
- `slot0` uses `get_revalidated_target` to recover and revalidate the selected field target, and then can dispatch a native operation.

An API that promises `local target = ctx:select(targets,1)` *synchronously inside `resolve(ctx)`* would be misleading: `resolve` occurs after `slot4`, and the native picker may suspend/re-enter. Do not fabricate CardRefs out of the read-only `ctx:monsters()` snapshots. The next milestone should evaluate a **top-level `select=function(ctx)` candidate declaration** in the worker before native selection, freeze a validated filter/identity plan, use the native `slot1`/`slot4`, then expose only revalidated choices to `resolve(ctx)` (such as a `ctx:selected()` read-only accessor). Native candidate revalidation, cancellation, re-entry, field identity, per-activation scoping, and targeting permissions need separate PSP tests before any `destroy`/`banish` primitive is exposed. This design is a proposal and is **not** a 5G.8.0 feature.
