# TF1Effects 5G.7.0 – Native Costs (LP / Discard / Release)

**Base:** user-confirmed **5G.6.4 Minimal Lua API**. This is a separate source bundle. **Host tests passed; PSPDEV/PPSSPP execution has not been validated.** Keep the known-good 5G.6.4 PRX and script as an immediate recovery option.

## Principle

A cost is not an effect-resolution action. Lua declares it at card-load time; the engine controls when it is checked and executed:

- `slot2` checks feasibility via the existing `tf1_spell_cost_is_feasible` SDK function.
- `slot3` rechecks feasibility and invokes `tf1_spell_prepare_cost` *once per native slot3 invocation*.
- `slot0` continues to execute either the 5G.6.4 `resolve=function(ctx)` or an older static action plan. It cannot directly pay LP/discard/release from Lua.
- `slot4` is **not** used or claimed implemented: interactive target selection requires separate native wait/re-entry and safe CardRef handling.

This milestone reuses the reverse-engineered native SDK adapters: `cost_pay_lifepoints` -> engine `+0xBD2E8`, `cost_discard` -> `+0x2DD64`, and `cost_release` -> `+0x2DF0C`. The actual PSP-side callback lifecycle is still unverified for these Lua overrides; `discard`/`release` may invoke native prompting and therefore should only be tested after the LP cost passes.

## Authoring API

All three constructs are **cost primitives**, not aliases or helpers specific to any card:

```lua
return effect {
    card_id = 4348,
    cost = { pay_lp(300) },  -- OR discard(1) OR release(1)
    resolve = function(ctx)
        if ctx.player.lp <= 4000 then
            ctx:gain_lp(1200)
        else
            ctx:draw(1)
        end
    end
}
```

One cost declaration maximum. `pay_lp`: whole 1..16000 LP; controller must have strictly more LP than the cost. `discard`: whole 1..5 cards; `release`: whole 1..5 monsters. No opponent costs, no mixed costs, no multiple simultaneous costs, no `cost=function(ctx)` yet. Invalid declarations reject the whole card script and retain vanilla behavior, rather than silently skipping costs. `resolve(ctx)` sees a fresh snapshot captured at resolution time; thus in a successful paid-LP activation its LP may reflect the payment already made.

The old 5G.6.4 cards without a cost are unchanged. A user-authored script can remove the `cost` key without recompiling the PRX.

## Compile once, test in batch

1. **Back up** your known-good 5G.6.4 plugin and the current `cards/4348/effect.lua`.
2. In this project folder, copy the primary test and compile with **one command**, no flags:

```sh
mkdir -p cards/4348 && cp examples/5G7_0_4348/effect.lua cards/4348/effect.lua && make all
```

3. Restart PPSSPP fully and start a fresh duel. At LP <=300, activating Dian Keto should be impossible. At LP >300 with no high-ATK enemy monster, expect **-300 then +1200 LP (net +900)**, *not vanilla +1000*. If opponent controls a visible monster with effective ATK >=2000, expect **-300 LP and draw 1**. If either result differs, immediately stop and collect log.
4. **After LP passes only:** test discard by copying `examples/5G7_0_4348/effect_discard.lua` to `cards/4348/effect.lua`. Restart PPSSPP, use a hand with a legal card to discard. Expect one native discard prompt/payment, then one draw; no cost should be requested twice. Confirm gating when no discardable cards exist.
5. **After discard passes only:** try `effect_release.lua`, restart PPSSPP and activate with one eligible monster on your field. Expect release of exactly one monster then +1200 LP. Confirm inability to activate with no eligible monster.

Only the initial script needs `make all`; swapping `effect.lua` should not require recompiling the PRX because the worker reads external scripts. If assets are copied from `release` for every test, ensure they include the new script. Avoid savestates while switching PRX/scripts.

Quick log filter:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G5 runtime READY|5G4 plan READY|compile flags|card=4348|registry groups|hook install)' "$LOG" | tail -n 80
```

## Host validations

```sh
make batch-check
```

The 5G.7 host harness validates all three constructors, parser rejection, slot2+slot3 binding, feasibility checks vs payment, controller 0/1, legacy static resolve, and a native LP cost combined with a live Lua `resolve(ctx)` callback. Legacy 5G.4 and 5G.5 tests remain part of the regression set. The PSP engine itself is mocked in host tests; successful host validation **does not establish** game-side activation timing, native selection UI, or re-entry safety.

## Next milestone: `select` / `CardRef`

Do **not** implement `ctx:select(list,1)` by blocking in the Lua worker or by writing snapshot addresses back into game memory. The game must own a selection request in `slot4`; a native CardRef needs a revalidatable identity, duel generation, controller/zone/coordinate and visibility rules. The native selector's WAIT / SUCCESS / CANCEL / re-entry semantics must be tested before a Lua callback can consume results. Only then expose the minimal `ctx:select` primitive and target actions such as `ctx:destroy`.
