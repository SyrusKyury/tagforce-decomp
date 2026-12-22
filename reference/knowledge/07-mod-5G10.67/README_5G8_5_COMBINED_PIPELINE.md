# TF1Effects 5G.8.5 — Combined Conditions, Costs and Native Lua Targets

**Starting points (confirmed by the user in PPSSPP):** 5G.8.0 dynamic conditions and costs; 5G.8.4 Lua `target(ctx)` + R5 native selector + `resolve(ctx)`/`ctx:destroy()`. **The combined 5G.8.5 positive path was confirmed in PPSSPP by the user on 2026-11-03.** Negative scenarios and other cards are still not confirmed in PPSSPP. Preserve both confirmed releases as rollbacks.

## Purpose

Merge the two independently working mechanisms for the **Dian Keto (card 4348, main group 0) integration probe** without reintroducing the broken 5G.8.1 selection-request lifecycle.

- `slot2` performs **only** dynamic `condition(ctx)` and native cost feasibility, using the existing 5G.8.0/5G.7.1 worker + cost bridge. A return of `1` allows the native engine's normal candidate scan. **No target request is constructed or cached in `slot2`.**
- `slot3` pays the frozen native cost **once**, if a cost exists. When there is only a condition, `slot3` remains NULL. When neither condition nor cost exists, `slot2` and `slot3` remain NULL, exactly as in successful 5G.8.4.
- `slot1` computes a Lua candidate set from the current duel snapshot with `target(ctx)`, verifies that the queried candidate belongs to it and rechecks native eligibility each time.
- `slot4` delegates directly to the **original TF1 selection coroutine** (`A4330` via `select_target()`); return 0 means wait/re-enter and return 1 means selection complete. It never rejects on external operand counts or a `s_field_request` state flag.
- `slot0` reads the selected native CardRef through the same validated path as 5G.8.4, exposes it as `ctx.targets[1]` to Lua and performs `ctx:destroy()` through the existing native wrapper.

## 5G.8.5 conservative candidate cache

The 5G.8.4 proof called the Lua worker on **every** `slot1` candidate query. This release adds a small native cache keyed by the exact immutable monster/LP snapshot, `EffectContext` address and source event. Repeated native candidate checks with identical data reuse the Lua candidate list, but *every* candidate still rechecks current field serial and native target eligibility. The cache is invalidated on new `slot2` feasibility queries, on `slot4` completion, on `slot0`, and on duel start/end. Any change visible in the snapshot causes a fresh worker request. This intentionally supports deterministic, read-only `target(ctx)` callbacks; side-effectful callbacks are not supported.

No new global CardRef representation is introduced. Native EffectContext still owns actual selected operands.

## Example / test

`examples/5G8_5_4348/effect.lua`:

```lua
return effect {
    card_id = 4348,
    condition = function(ctx)
        return ctx.player.lp > 4000
    end,
    cost = function(ctx)
        if ctx.player.lp >= 4700 then ctx:pay_lp(200)
        else ctx:pay_lp(100) end
    end,
    target = function(ctx)
        local eligible = filter(ctx:monsters("opponent"), function(m)
            return m.face_up and m.atk ~= nil and m.atk >= 2000
        end)
        ctx:select_target(eligible, 1)
    end,
    resolve = function(ctx)
        if ctx.targets[1] then ctx:destroy(ctx.targets[1]) end
    end
}
```

Test with an opponent **face-up monster of at least 2000 effective ATK**.

| Starting LP | Expected |
| --- | --- |
| 5000 | Activate, pay 200 LP, choose eligible monster, destroy it, Dian Keto goes to GY. |
| 4300 | Activate, pay 100 LP, choose/destroy eligible monster. |
| 4000 | Cannot activate (false condition). |
| No eligible monster | Cannot activate through native candidate scan, no cost paid. |

Check that normal monsters with ATK less than 2000, and face-down monsters, do not appear as selectable candidates. If the card can activate but the picker does not open, note whether LP were already deducted and preserve the log. The positive slot2/slot3/slot4 combination was **confirmed in PPSSPP on 2026-11-03**; individual negative scenarios were not yet tested live.

```sh
mkdir -p cards/4348 && cp examples/5G8_5_4348/effect.lua cards/4348/effect.lua && make all
```

Install the compiled PRX and copied card script from the generated `release/PSP/PLUGINS/TF1Effects/` tree; fully restart PPSSPP. **No command-line feature switches.**

If a problem happens, extract a *small* log:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G8\.5|5G8\.4|5G8\.2|5G7\.1|runtime failure|load failed)' "$LOG" | tail -n 120 > tf1_5g85_result.txt
```

Note: per-candidate trace lines are bounded at boot as in 5G.8.4; this build does not enable huge graphics traces.

## Verification performed

- `tests/test_5g8_5_combined_pipeline.py` (host C + Lua 5.4): combined condition+dynamic LP cost+target+destroy, a false condition, both branches of LP cost, once-only native payment, pure-target backwards compatibility, condition-only targeting, and static LP-cost targeting.
- Cache tests: two identical slot1 queries produce one Lua request, a changed monster ATK forces a new request, and native target ineligibility is still respected on cached results.
- `make batch-check`: all existing Lua tests plus this new test passed. Host-only; the PSP binary is **not** built here because PSPDEV Docker is unavailable in this runtime.

## Deliberate limitations

- The combined registration is enabled **only for original Dian Keto 4348 / group 0**, as a targeted first PSP probe. Other cards retain their previous registration path.
- Single field target only, exact cardinality 1. `select_cost()` and `select_card()` remain typed but unsupported native backends.
- LP costs are the recommended first PPSSPP proof; discard/release combined with field selection remain separate future tests.
- No claims about target legality across all chains, hidden zones, multi-targets, or artificial target selection from `resolve()`.
- Previous confirmed packages are unaffected: use 5G.8.4 for targets alone or 5G.8.0 for dynamic condition+cost alone if this combined experiment regresses.
