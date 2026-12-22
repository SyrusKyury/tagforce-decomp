# TF1Effects 5G.4.0 – Native fixed LP cost in Lua

**Status:** source + native host tests PASS; PSPDEV PRX and PPSSPP tests NOT run here. Developed from the user-provided 5G.3.2. No source or PRX of 5G.3.1 was modified in-place. Version 5G.3.1 is the last runtime-confirmed recovery baseline; 5G.3.2 opponent-targeting runtime confirmation remains pending.

## Precise scope

Lua workers can compile **one** fixed LP cost to the immutable native plan before duel hooks are registered:

```lua
return effect {
    card_id = 4348,
    cost = { pay_lp(300) },
    resolve = { draw(1), gain_lp(1200) }
}
```

- `pay_lp(N)` requires one **integer** in 1..16000; the engine's existing LP feasibility rule requires strictly more than `N` LP (`condition_lifepoint_cost_is_feasible`). No `player` argument: only the effect controller pays. This reproduces native SDK semantics, not an invented Lua LP writer.
- The worker compiles `Tf1SpellCost{LIFEPOINTS,N}` into the same per-card native registry. `slot2=tf1_lua_native_check_cost` validates feasibility; `slot3=tf1_lua_native_prepare_cost` performs the already-existing `tf1_spell_prepare_cost` → `cost_pay_lifepoints` → EU `libduel_eng+0xBD2E8` call. Native engine determines callback invocation timing. Neither Lua nor the LP cost is executed in `slot0` resolution.
- No cost: `slot2=slot3=0` exactly as in 5G.3.2. `slot1=slot4=0` in all 5G.4.0 programs. The compiler still supports only synchronous draw/gain LP in `resolve` (up to 8).
- The cost feature is **off by default** (`LUA_COST_V1=0`), so compiling the previous 5G.3.2 without the flag preserves its original behavior and rejects any `cost` field.
- Fail-closed validation: unknown cost kinds, field targets, multiple costs, non-array cost declarations, invalid LP range, associative/sparse lists and extra fields **reject the whole script**. Invalid scripts do not publish a replacement entry, leaving original card behavior intact.
- This is **not** an async cost composer: discard/release/select and resumable operations are postponed until we have a confirmed game test of the slot2/slot3 chain. Native registration group must still be unambiguous and timing compatibility remains card-specific.

## Build: clean PSPDEV Docker source build

Build from this extracted folder. Stop PPSSPP before replacing the plugin. Use the exact flags from 5G.3.2 plus `LUA_COST_V1=1`:

```sh
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 LUA_COST_V1=1 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 clean
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 LUA_COST_V1=1 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

**Caution:** `make clean` and `make package` each require Docker/PSPDEV. Do not combine this with `ACTIVE_CARD_IDS=4348` (older C-authoring mode); use empty `ACTIVE_CARD_IDS=`. `LUA_COST_V1=1` requires `LUA_NATIVE_V2=1` and `LUA_MINIMAL_TEST=1`. This environment has no Docker/psp-gcc and did **not** build a PSP PRX. A source archive is provided, not a fabricated binary.

## Focused PPSSPP test on Dian Keto ID 4348

1. Keep a backup of the last functioning 5G.3.1 PRX. The 5G.3.2 PRX (self/opponent) is still an intermediate experiment until confirmed in-game.
2. Install the newly built `build/TF1Effects.prx` to your established TF1Effects plugin directory. In `cards/4348/effect.lua` copy **only** `examples/5G4_0_4348/effect.lua`. Temporarily remove other effect.lua overrides, especially custom ID 6830.
3. Start a fresh PPSSPP session and a duel with Dian Keto. With player LP >300 and at least one available Deck card, activate Dian Keto.
4. Expected for the **controller**: -300 LP at native cost time, then draw **one** and gain **1200 LP** at resolution, i.e. **net +900 LP** from the starting LP. Opponent unchanged. Observe whether activation is blocked if the player has 300 LP or fewer (cost gate). Native draw restrictions can modify outcomes.
5. Verify the log includes `[TF1M] 5G4 plan READY card=4348 group=0 ops=2 lp_cost=300` and usual registry markers. Retrieve concise logs:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aF '[TF1M]' "$LOG" | tail -n 90
```

If the duel stalls, crashes, fails to pay, double pays, or cannot activate unexpectedly, restore 5G.3.1 and provide the filtered log. Do not label this milestone runtime-proven without actual PPSSPP confirmation. Avoid savestates during swapping.

## Verification performed in this environment

```
python3 tests/test_5g4_lp_cost.py   PASS  (host actual Lua parser, native plan and mocked cost ABI)
python3 tests/test_5g3_native.py    PASS  (opt-out regression)
python3 tests/test_5f1_bridge.py    PASS
python3 tests/test_5g2_minimal.py   PASS
```

The existing `tests/test_spell_authoring.c` independently covers the shared SDK's real `tf1_spell_*` cost adapter API. The 5G.4.0 host test uses mocks for native engine state and verifies the new slot wiring and ownership rather than pretending to execute PPSSPP. PSPDEV compile / PPSSPP runtime: **not executed**.

## Next cost and select increments, using previous RE

After this test, reuse (not duplicate) already-probed `cost_discard` (0x2DD64), `cost_release` (0x2DF0C), selector contracts (`select_target`/`select_off_field_cards`, original field/list UI), and CardRef revalidation. For async costs and selection, retain the native slot3/slot4 wait/re-entry contract and context operand persistence: `0=WAIT/re-enter`, positive=SUCCESS, negative=ABORT depending on the proven adapter; do not squeeze async prompts into the synchronous slot0 loop or run Lua on duel callbacks. Pair each feature with host/regression checks and a one-card runtime probe.
