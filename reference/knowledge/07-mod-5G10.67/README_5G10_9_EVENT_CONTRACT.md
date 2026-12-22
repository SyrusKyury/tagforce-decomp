# 5G10.9 — Safe Event Contract (scoped Group 1)

## Goal and baseline

Based on PPSSPP-confirmed 5G10.8. Keep `on` as the event **string**; keep all filters in `condition(ctx, event)`. Preserve Group 1/Group 3 registration, no new JAL hooks, no guessing that native code 8 means Fusion. This milestone adds the smallest safe identity-aware event contract for the **existing self-only Group 1 callback**. This is not general event dispatch for other monsters.

## Contract available now

- `ctx.card`: preexisting metadata table (`id`), unchanged.
- `ctx.self`: opaque, read-only, **per-callback** effect-source reference with `.id` and numeric `.controller`. It is a Lua userdata, **not** a PSP pointer and not a mutable card-state table. The physical source serial remains private in the immutable game-thread-to-worker snapshot.
- `event.type = "monster_summoned"`, `event.card_id`, `event.native_code` keep the 5G10.8 semantics for existing Lua scripts.
- `event.card`: the **same opaque reference** as `ctx.self`, **only** in the previously verified own-card Group 1 candidate callback when a nonzero native source serial is available. `event.card == ctx.self` then uses object identity, **not** Card ID. If source identity cannot be captured, `event.card` is absent and the check fails closed.
- `summon_type(event, "normal"|"special"|"fusion"|"ritual")`: API scaffolding; returns false on missing/unclassified `event.summon`. Currently **the game-thread adapter never publishes event.summon**, so ALL those queries return false for real Group 1 events. This is intentional and does not decode `native_code=8` as a method.

## Examples and important limitations

`examples/6830/effect.lua` is intentionally untouched; continue using it as the known-good PPSSPP baseline. Optional probe `examples/6830/effect_event_contract_probe.lua` checks `event.card == ctx.self` and gives +1000 LP. It does NOT filter by Fusion method and should only be tested against the currently restricted Group 1 path. Do **not** add `summon_type(event, "fusion")` to the installed script yet: the helper fails closed until a method is verified and supplied by a future native adapter.

Other-monster events (`event.card ~= ctx.self`) are **not implemented**. The current callback is invoked in the owner's own Group 1 path; another instance's summon is not broadcast to the owner. Per-call opaque identity does not guarantee comparisons across multiple callbacks or games, and it must not be persisted in script state. Do not expose raw source serials, MIPS pointers, or guess the event subject from `card_id` in unrelated callbacks. Controller values are currently the native 0/1 relative to the duel; schema conversion into a richer player ref is deferred.

## Tests

Run from the project directory:

```sh
make test-explicit-on
make test-native-summon-origin
make batch-check
make all
```

The updated 5G10.6 host regression fixture additionally checks read-only `ctx.self`, object identity `event.card == ctx.self`, rejection if the native serial is missing, and safe fallback for unclassified `summon_type`. The new code does not install hooks or alter the previous Group 1 registration or resolver.

PSPDEV/Docker and PPSSPP are not available in the build environment here; `make all` and in-game validation must be performed on Fedora. Back up the known-good PRX before installing 5G10.9; keep original Lua for an initial regression test. Then, optionally, copy the probe Lua to `cards/6830/effect.lua` and confirm +1000 LP only on Fusion and no manual activation/revival.

## Next native analysis before generalized event API

1. Audit vanilla summon-trigger callback registration and distinguish owner versus summoned subject independently.
2. Capture **verified** summon type/method and source/destination controller across normal, fusion, ritual, graveyard revival and another monster's summons.
3. Once subject identity is recoverable, introduce a separate event card reference; only then support `event.card ~= ctx.self` and verified `summon_type(event,"fusion")` in gameplay.
