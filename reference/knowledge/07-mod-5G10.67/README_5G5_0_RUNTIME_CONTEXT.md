# TF1Effects 5G.5.0 — Experimental Runtime Context Bridge

**Status: complete source milestone; host tests PASS. PSPDEV PRX build NOT performed here; PPSSPP runtime NOT yet validated.**

Based on user-provided 5G.4.0. Neither the earlier 5G.3.1 working PRX nor the 5G.4.0 archive is modified. The feature is opt-in: `LUA_RUNTIME_CTX=0` by default, which preserves the 5G.3.2/5G.4 static-plan loader and native resolver. 5G.4 LP costs and 5G.3.2 opponent targeting also still require independent PPSSPP confirmation.

## Why this architecture

- The Lua 5.4 VM **remains worker-owned**. We do not call the Lua interpreter from the MIPS duel callback, or pass `Tf1EffectContext *` / arbitrary native pointers to Lua.
- At actual native `slot0` resolution, C reads `get_effect_controller`, `get_effect_opponent` and `get_lifepoints`, methods already available in our reverse-engineered SDK. The callback publishes an immutable scalar `Tf1LuaRuntimeSnapshot` via a single-slot mailbox.
- The worker consumes it, calls a card-owned `resolve(ctx)` closure from the persistent per-card Lua registry, and records up to 8 bounded operations from `ctx:draw` and `ctx:gain_lp`.
- C receives the validated operation list and executes it in the original game callback thread with the existing `effect_draw_for_player`/`effect_gain_lifepoints_for_player` native wrappers. No duplicate LP, draw, selection, or cost engine is added.
- A bounded **250 × 1 ms** wait applies in the native callback. Timeouts, invalid controller indices, unavailable LP getters, Lua exceptions and excessive actions produce *no new effect actions*. Unclaimed requests are cancelled under the PSP kernel semaphore (host: mutex) and late worker replies are discarded.

> Important semantic limitation: ctx is a **per-invocation snapshot** of the state as it was at the beginning of this callback. `ctx:gain_lp(500)` queues a native action; it does **not** immediately alter `ctx.player.lp` inside the same Lua function. All queued actions execute on the game thread after the function returns successfully. This is a deliberate first stage, not yet a synchronous live-C RPC for every Lua statement.

## New Lua shape

Use `examples/5G5_0_4348/effect.lua` as `cards/4348/effect.lua`:

```lua
return effect {
    card_id = 4348,
    resolve = function(ctx)
        if ctx.player.lp <= 4000 then
            ctx:gain_lp(1200, "self")
        else
            ctx:draw(1, "self")
        end
    end
}
```

`resolve` may use ordinary Lua `if/elseif/else`, `for`, `while`, local helpers and variables. Lua calls are bounded by the existing instruction hook and maximum of 8 recorded actions. The available context is deliberately small and explicit: `ctx.player.index`, `ctx.player.lp`, `ctx.opponent.index`, `ctx.opponent.lp`, `ctx.card.id`, `ctx.generation`. Methods available: `ctx:draw(count [, "self"|"opponent"])` where count is 1..5; `ctx:gain_lp(amount [, "self"|"opponent"])` where amount is 1..16000. `self` is relative to the card-effect controller, **not** fixed player 0.

The existing declaration style remains supported:

```lua
return effect { card_id=4348, resolve={draw(1),gain_lp(500)} }
```

An optional fixed `cost={pay_lp(300)}` is recognized only if `LUA_COST_V1=1` (still separate experimental milestone). There are no dynamic `condition`, `cost=function`, `select`, field enumerators, CardRef or asynchronous actions in 5G.5.0.

## Clean PSPDEV build for an isolated probe

From this extracted folder; use your PSPDEV Docker environment and the existing image/config. **For the FIRST 5G.5 test use `LUA_COST_V1=0`**, to avoid simultaneously testing 5G.4's still-unverified native LP cost. The established flags remain otherwise unchanged:

```sh
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 LUA_RUNTIME_CTX=1 LUA_COST_V1=0 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 clean
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 LUA_RUNTIME_CTX=1 LUA_COST_V1=0 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

When built, install the resulting `build/TF1Effects.prx` at:

`~/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP/PLUGINS/TF1Effects/TF1Effects.prx`

Copy only the demonstration script to the TF1Effects PSP plugin's `cards/4348/effect.lua`. Remove/temporarily disable other `effect.lua` overrides for this isolation test. Back up your last *runtime-confirmed* 5G.3.1 PRX before changing anything. Quit PPSSPP completely when replacing the plugin and use a fresh duel, not a savestate.

## Targeted runtime verification

1. Start a duel with Dian Keto, player at **>4000 LP**. Activate: expected **one card drawn, no LP gained** from the custom resolution. (Original Dian Keto is overridden by the custom resolver.)
2. In a fresh test, player at **<=4000 LP**. Activate: expected **+1200 LP, no draw** from this resolution.
3. Confirm the log contains `[TF1M] 5G5 runtime READY card=4348 group=0 lp_cost=0` and `[TF1M] 5F1 duel begin` (there may be other 5F1/5G3 logging). Record whether the duel starts, action occurs once, and any lag at activation.
4. Extract diagnostic lines with a single shell command:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aF '[TF1M]' "$LOG" | tail -n 100
```

If the duel fails to start, pauses, actions do not occur, or LP readings are wrong, restore 5G.3.1 and share this log. **No runtime confirmation is claimed** by these host tests. PSP worker scheduling, native call ABI and timing require PPSSPP testing. The maximum wait can cause a visible activation pause when the worker cannot respond promptly; the implementation intentionally fails closed rather than waiting indefinitely.

## Host tests actually run

```
python3 tests/test_5g5_runtime_context.py    PASS (runtime on + cost off; runtime on + cost on; feature off; pthread worker & mailbox; LP branch; loop; controller swap; error rollback; timeout & mailbox recovery)
python3 tests/test_5g4_lp_cost.py          PASS
python3 tests/test_5g3_native.py          PASS
python3 tests/test_5f1_bridge.py          PASS
python3 tests/test_5g2_minimal.py         PASS
```

Host tests use system Lua 5.4 or the vendored source, **not a real PSP duel**. They exercise mocked native effects. We did not run the PSPDEV compiler and did not generate a `TF1Effects.prx` for this milestone.

## After 5G.5.0

Once callback scheduling and native routing are confirmed, expand snapshots with CardRef-safe queries, add explicit feasibility/condition and cost-phase contexts, and implement the existing native `slot4` selection/resumption contract. Do not turn `select()` into a synchronous Lua call that freezes the native selector UI. Every phase must be checked against the existing reverse-engineering offsets and adapter contracts.
