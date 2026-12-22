# TF1Effects 5G.6.1 — Read-only Native Monster Snapshots

**Based on 5G.6.0 collections + the user-confirmed 5G.5.0 dynamic `resolve(ctx)` bridge.** The new milestone is opt-in with `LUA_FIELD_QUERY=1` and requires `LUA_RUNTIME_CTX=1`. It uses no new reverse-engineered offsets: the code reuses the already implemented TF1 SDK APIs `tf1_collect_monsters`, `tf1_revalidate_field_identity`, `get_field_face_state`, `get_card_base_atk`, `get_card_base_def`, and `tf1_read_effective_monster_state`. **Host tests passed; neither a PSPDEV PRX nor actual PPSSPP behavior is verified in this package.**

## New Lua API

During `resolve = function(ctx)`, call:

```lua
local own = ctx:monsters()            -- default: "self"
local foe = ctx:monsters("opponent")
local all_monsters = ctx:monsters("both")
```

Return value: ordinary Lua dense array, compatible with 5G.6 helpers (`any`, `all`, `contains`, `filter`, `find`, `count`, `map`, `sum`). Each occupied Monster Zone yields exactly one table, in native field ordering, maximum 10.

**Visible, face-up monster** keys:

- `id` — numeric card ID
- `player` — absolute native controller (0 or 1); `side` is `"self"` or `"opponent"` **relative to the effect controller**
- `position` — native Monster Zone index **0..4**, not 1..5
- `face_up` — boolean
- `atk`, `def`, `level`, `type`, `attribute` — **effective/current values** provided by TF1's native calculation routine, not database/base values. If the native calculation fails, these keys are absent (`nil`), not silently replaced by base values.
- `base_atk`, `base_def` — static database values; absent (`nil`) if the native getter reports its unknown-value sentinel.

**Facedown monster:** only `player`, `position`, `side`, and `face_up=false` are exposed. No `id`, effective or base statistics are leaked. Facedown monsters still count toward `#ctx:monsters(...)`, which matters for `count` and `all` checks. We hide properties of **all** facedown cards in this first version to keep a simple predictable contract. `type` and `attribute` remain native numeric values for now; string names will be a separate explicitly verified mapping.

```lua
return effect {
    card_id = 4348,
    resolve = function(ctx)
        if any(ctx:monsters("opponent"), function(m)
            return m.face_up and m.atk ~= nil and m.atk >= 2000
        end) then
            ctx:draw(1)
        else
            ctx:gain_lp(1200)
        end
    end
}
```

The exact tested example is `examples/5G6_1_4348/effect.lua`. This is a **read-only state query**, not an implementation of targeting, `select`, cost payment or CardRef. Tables are copies: mutating a Lua table does not affect the game. Like `ctx.player.lp`, values represent **the start of the resolving callback**; they do not change inside the same callback after queuing a draw or LP action. When a card moves or stats change later, reacquire the list in a later invocation. Do not cache these tables and treat them as persistent identities.

## Thread and safety design

1. In the existing native resolution callback, `tf1_lua_collect_monster_snapshot` calls the established field-collection SDK with `sides=3`, `face=-1`, `battle=-1`.
2. It validates each field identity, checks public face state, masks the identity of facedown occupants, calls the native effective-stat getter **only for face-up monsters**, and validates identity/face state again.
3. It commits the entire bounded snapshot only on success; invalid/stale data is rejected and **no Lua effect actions** are executed.
4. A scalar-only snapshot is posted to the existing semaphore-protected mailbox. The **worker thread** converts it into Lua tables when `resolve(ctx)` calls `ctx:monsters()`. Neither Lua nor the worker reads native duel pointers.
5. Existing `ctx:draw` and `ctx:gain_lp` remain the 5G.5 validated command recording, then C executes the commands on the game thread. Native action limit remains 8, and Lua's instruction/memory budgets remain unchanged.

**Limitations:** per-activation collection reads up to 10 monsters and can do full native effective-stat calculations for face-up cards. The extra work needs profiling on real PPSSPP. The field snapshot is currently collected on every dynamic resolve with `LUA_FIELD_QUERY=1`, even if that particular Lua callback does not call `ctx:monsters()`. Disable the feature flag to retain the 5G.5 behavior unchanged. If the field-collection SDK is unavailable during resolution, the custom callback exits with no new effect actions (it does not intentionally fall back to vanilla). Neither field snapshot tables nor `position` are valid inputs for targeting/selection.

## Build (5G.6.2 unified command)

Back up the **PPSSPP-confirmed 5G.5.0 PRX** first. The current top-level
Makefile now enables the required flags, including `LUA_RUNTIME_CTX=1` and
`LUA_FIELD_QUERY=1`, by default. From the extracted directory:

```sh
make all
```

This builds `build/TF1Effects.prx` **and** stages the deployable tree in
`release/PSP/PLUGINS/TF1Effects/`. No long parameter list or separate
`make package` is necessary. To force a full rebuild, run
`make clean && make all`. `LUA_COST_V1=0` remains disabled pending its
in-game validation. See `README_5G6_2_MAKE_ALL.md` for the consolidated
configuration.

After the build, replace the PRX at
`~/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP/PLUGINS/TF1Effects/TF1Effects.prx`.
Copy `examples/5G6_1_4348/effect.lua` to `PSP/PLUGINS/TF1Effects/cards/4348/effect.lua`. Disable other test overrides, fully quit and restart PPSSPP, and start a new duel (not a savestate).

**Test matrix for Dian Keto:**

| Opponent's Monster Zones | Custom effect expected |
|---|---|
| Empty | Controller gains 1200 LP |
| Only facedown monsters | Controller gains 1200 LP |
| Face-up monster with effective ATK less than 2000 | Controller gains 1200 LP |
| Face-up monster with effective ATK at least 2000 | Controller draws exactly one card |
| Opponent ATK >=2000 only via equipment or continuous effects | Controller draws one card **if native effective-stat reading works** |

No vanilla Dian Keto +1000 LP should run. The opposite branch is tested using actual PPSSPP field state; the host suite simulates the native SDK.

Check log:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G6\.1|5G5 runtime READY|runtime failure|duel begin|load failed)' "$LOG" | tail -n 75
```

If anything behaves unexpectedly or stalls, restore 5G.5.0 and preserve the log. **Do not proceed to effect-targeting or native card mutation until this field snapshot is confirmed.**

## Host verification

```sh
python3 tests/test_5g6_1_monsters.py
python3 tests/test_5g6_collections.py
python3 tests/test_5g5_runtime_context.py
python3 tests/test_5g4_lp_cost.py
python3 tests/test_5g3_native.py
python3 tests/test_5f1_bridge.py
python3 tests/test_5g2_minimal.py
```

Passed on host with mocked TF1 functions, including: helper predicates using native snapshots, controller swap, masked facedown properties, *effective vs base* stats, failed native stat reads yielding `nil`, unknown face state/invalid identity/failed enumeration all failing closed, plus 5G.6.0 through 5G.2 regressions. PSPDEV build and PPSSPP in-game test remain pending.

### Intended next milestone

After validation: safe CardRef/target identity + `ctx:select(...)` layered on TF1's **existing `slot4` selection/resumption** contract, not by blocking the Lua worker or trusting a stale table. Only then extend mutation operations and native costs.
