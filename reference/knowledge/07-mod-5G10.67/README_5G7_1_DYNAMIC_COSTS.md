# TF1Effects 5G.7.1 — Lua `cost(ctx)` with native slot2/slot3

**Base:** 5G.7.0, built on 5G.6.4 (the last user-confirmed PPSSPP baseline). **Status:** new implementation and host tests passed; PSPDEV compilation and runtime cost callbacks are **NOT yet verified**. Keep your 5G.6.4 PRX as fallback.

## Minimal authoring API

```lua
return effect {
    card_id = 4348,
    cost = function(ctx)
        if ctx.player.lp > 4000 then
            ctx:pay_lp(300)
        else
            ctx:pay_lp(100)
        end
    end,
    resolve = function(ctx)
        if ctx.player.lp <= 4000 then
            ctx:gain_lp(1200)
        else
            ctx:draw(1)
        end
    end
}
```

The dynamically evaluated cost can call **one** of `ctx:pay_lp(N)`, `ctx:discard(N)` or `ctx:release(N)` (valid whole numbers: LP 1–16000, discard/release 1–5). Every successful activation must select exactly one cost. Multiple commands are rejected, and a branch emitting no cost rejects that feasibility query without permanently disabling the card. A true Lua exception fails closed and disables that callback for the duel. There are no separate aliases or card-specific commands. Older static `cost={pay_lp(N)}` scripts remain accepted for regression compatibility, but new cards should use `cost=function(ctx)`.

`cost(ctx)` does **not** pay anything in Lua. Its calls describe a single cost for the *current native feasibility request*, using a snapshot of the real duel state. The worker is the only thread that executes Lua.

## Native lifecycle

1. `slot2`: C builds a snapshot, asks the existing worker/mailbox to execute `cost(ctx)`, receives an immutable scalar cost, and calls `tf1_spell_cost_is_feasible()`. An invalid cost or failed/timeout worker request rejects activation. On success the chosen cost is frozen for this candidate activation.
2. `slot3`: C confirms the candidate's card ID, source event, controller, and duel generation, consumes the frozen cost **before** any payment, rechecks native affordability, and calls `tf1_spell_prepare_cost()`. A second `slot3` cannot reuse it. A mismatched `slot3` also clears the pending plan.
3. `slot0`: normal `resolve(ctx)` is executed on the worker via the proven runtime bridge; it reads a *new* snapshot after the cost. Cost methods are intentionally absent from `resolve(ctx)`; resolution commands are absent from `cost(ctx)`.

The implementation retains the original LP/discard/release SDK adapters. No new game addresses or native target IDs were introduced. At most **one pending dynamic cost** is supported by this experimental bridge; the request cache is cleared on a new `slot2`, duel beginning/end and plugin stop. It is **not** a proven general-purpose activation transaction/identity system; source serial and native callback re-entry must be checked on actual PSP. In particular, native discard/release may prompt the player, so LP must be tested first.

`slot4` and `ctx:select()` remain intentionally **unimplemented**. This is not a replacement for the native selection/re-entry mechanism.

## Single-command build

Back up your working 5G.6.4 installation, copy the new Lua script, then compile:

```sh
mkdir -p cards/4348 && cp examples/5G7_1_4348/effect.lua cards/4348/effect.lua && make all
```

`make all` already enables `LUA_RUNTIME_CTX=1`, `LUA_COST_V1=1`, and `LUA_FIELD_QUERY=1`. Do **not** add more flags. Install the new `TF1Effects.prx` and updated `cards/4348/effect.lua`, and cold-restart PPSSPP (avoid old savestates).

## Batch testing (real PSP)

First test Dian Keto with **at least 5000 LP**. Expected: native payment of **300 LP**, then **draw 1**, with no vanilla +1000 LP. (For 4001–4300 LP, paying 300 makes the later `resolve(ctx)` read <=4000 LP, so the gain-LP branch runs instead.) Next test with **101–4000 LP**. Expected: payment of **100 LP**, followed by **+1200 LP**, for **net +1100**. With 100 LP or less, activating the card should not be permitted. Observe a single payment; do not continue if any prompt/action appears twice, if vanilla runs, or if a duel stalls.

If LP is stable, swap `examples/5G7_1_4348/effect_discard.lua` into `cards/4348/effect.lua` and restart PPSSPP; expect one native discard then one draw. After that, test `effect_release.lua`; expect one native tribute then +1200 LP. Script swaps do not require recompiling the PRX unless you also changed C.

For logs:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G7\.1|5G5 runtime READY|runtime failure|load failed|registry groups|hook install)' "$LOG" | tail -n 100
```

## Host tests (no PPSSPP)

```sh
make batch-check
```

`tests/test_5g7_1_dynamic_costs.py` tests payment gating, frozen conditional costs, no double payment, both controllers, LP/discard/release, failed revalidation, mismatched contexts, no-cost conditional re-evaluation, Lua errors, and duel teardown. The previous 5G.7.0 host harness plus 5G.5/5G.6 regressions are retained.

**Limitations:** tests mock native PSP cost callbacks. Real game callback ordering, activation cancellation, native prompt re-entry, and PSP scheduling are unverified. Do not promote 5G.7.1 to a working baseline until you confirm LP cost behavior in PPSSPP.
