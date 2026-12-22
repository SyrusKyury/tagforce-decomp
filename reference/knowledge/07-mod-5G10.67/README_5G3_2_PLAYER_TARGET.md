# TF1Effects 5G.3.2 – Relative player recipients for Lua draw/gain_lp

**Based on 5G.3.1** (which the user confirmed working for successive draw + LP gain in PPSSPP, after correcting Makefile metadata with sed). The 5G.3.1 PRX remains the fallback until 5G.3.2 passes in-game testing.

## API

```lua
return effect {
    card_id = 4348,
    resolve = {
        draw(1),                     -- current effect controller (default)
        gain_lp(1900, "self"),       -- explicit current effect controller
        draw(1, "opponent"),         -- opponent of current effect controller
        gain_lp(300, "opponent")    -- opponent of current effect controller
    }
}
```

- Both arguments are positional. `draw(count [, player])`, `gain_lp(amount [, player])`.
- Valid player values: exactly `"self"` and `"opponent"`, case-sensitive. Omission defaults to `"self"`. Explicit nil, numeric players, extra arguments, unknown fields and unsupported operations fail closed; vanilla remains active if a script fails authoring/compilation.
- `"self"` means the controller of the **resolving effect**, not permanently player 0 and not necessarily the active turn player. `"opponent"` means `get_effect_opponent(ctx)`, which resolves the other side (0↔1) using the native effect context. No player/controller pointers are exposed to Lua.
- Only synchronous native operations are supported, with existing 5G.3 limits: `draw` 1–5, `gain_lp` 1–16000, up to eight operations. Costs, select, target cards, optional branches and asynchronous selections are not implemented.
- This is **player recipient**, not a card-targeting operation. It does not select a card on the field/hand/graveyard.
- The resolved native callbacks remain Lua-free, using the same proven 5G.3 `effect_draw(ctx,n)` and `effect_gain_lifepoints(ctx,n)` calls for default/self and the existing `effect_draw_for_player(player,n)`, `effect_gain_lifepoints_for_player(player,n)` for opponent.
- `gain_lp(N, "opponent")` is rejected (not ignored) in legacy 5G.2 mode when `LUA_NATIVE_V2=0`.

## Compile

From this extracted source folder with the existing Docker/PSPDEV toolchain:

```sh
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 LUA_NATIVE_V2=1 ACTIVE_CARD_IDS= ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

`ACTIVE_CARD_IDS=` must stay empty. The **5G.3.1 Makefile correction is included** so an empty `build/tf1_cards.inc` is accepted in native Lua mode.

## Focused in-game test (Dian Keto only)

1. Back up 5G.3.1 PRX. Exit PPSSPP completely before copying the rebuilt `TF1Effects.prx` to the installed plugin directory.
2. Keep **only** `cards/4348/effect.lua`, with the content of `examples/5G3_2_4348/effect_opponent.lua`. Other card scripts, including the experimental custom Fusion ID 6830, should remain absent for this smoke test.
3. Launch a duel with Dian Keto in your deck. Make sure the opponent has enough cards in their Deck to draw.
4. Resolve Dian Keto. **Expected:** opponent draws **one** card, opponent gains **300 LP**; your own LP and hand do not change due to Dian Keto. This is deliberately different from the vanilla 1000 LP effect.
5. Optional separate test: use `effect_mixed.lua` to verify both sides in one resolution, with own draw 1 / own +1900 LP / opposing draw 1 / opposing +300 LP. Restart PPSSPP between script changes.
6. Collect concise plugin log lines if the result differs:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aF '[TF1M]' "$LOG" | tail -n 70
```

Unique new log marker: `5G3.2 player recipient enabled (self/opponent)`.

## Host verification

- `python3 tests/test_5g3_native.py`: validates defaults, explicit self/opponent, two opposite source controllers, multi-step execution, malformed arguments and fallback for invalid scripts.
- `python3 tests/test_5f1_bridge.py`: worker-only Lua lifecycle regressions.
- `python3 tests/test_5g2_minimal.py`: legacy Dian Keto behavior and rejection of unsupported player argument.

**This environment cannot compile PSPDEV PRX or execute PPSSPP.** Host tests are not proof of runtime opponent behavior. Keep 5G.3.1 as recovery and confirm the test in the real game before adopting 5G.3.2 as the new baseline.

## After user confirms the opponent test

Integrate existing reverse-engineered `cost` and `select` native procedures into the shared resolver/scheduler in small milestones. Avoid reimplementing the game engine, event timings or inventing a synchronous workaround for native callbacks that suspend and resume.
