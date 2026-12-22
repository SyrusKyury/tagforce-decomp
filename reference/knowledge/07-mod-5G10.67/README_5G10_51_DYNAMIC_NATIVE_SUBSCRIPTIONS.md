# TF1Effects 5G10.51 — Multi-card native trigger subscriptions

**Status: HOST VERIFIED, PPSSPP NOT YET TESTED for this version.**

Baseline: 5G10.50, confirmed in PPSSPP with custom card 6834: +1000 LP on Normal Summon and +1000 LP on Special Summon via **Premature Burial**. This baseline remains available in the prior package and through the separate `NATIVE_MULTI_TRIGGER_PROBE=1` build option.

## What changes

A new opt-in `NATIVE_TRIGGER_SUBSCRIPTIONS=1` build option makes the existing shared G1 broker discover **all** eligible ordinary custom Effect Monster programs loaded at startup, rather than selecting one compile-time Card ID.

Eligible program:

- Dynamic card `kind = "effect"` (normal **Effect Monster**, not Normal Monster or a Ritual/Fusion by default).
- Existing Lua string `on = "monster_summoned"`.
- Existing `resolve(ctx)` function, optional `condition(ctx,event)`; no dynamic target, activation cost or native cost.
- Group 3 plan before routing; published to **one** G1 entry owned by the Special adapter, not to G3 as a manual effect.
- Subscribed native windows: `0x06` Normal Summon and `0x08` Special Summon, *for this same custom card*. The optional condition can use `event.native_code` to distinguish them. There is no claim of support for other-monster observation, Ritual-only, Fusion-only, battle, damage or Standby in this release.

The native producers and their comparison hooks are unchanged from 5G10.50. The normal producer and shared broker now use bounded lists of up to `TF1_DYNAMIC_MAX_CARDS` (24), derived from successfully loaded scripts. Fusion Effect Monster scripts already handled through the original FTP G1 callback remain *special-only* and unchanged. Invalid programs fail closed.

## Host tests (no PSP build required)

From the extracted project root:

```bash
make test-trigger-subscriptions ORIGINAL_DUEL_PRX=/path/to/original/libduel_eng.prx
make test-multi-trigger
make test-normal-trigger test-explicit-on
```

The first command verifies 2 distinct ordinary Effect Monsters, one Fusion Effect Monster, the real one-per-ID G1 registry, negative cases, real Lua 5.4 loads and different LP effects, and the original 13 MIPS instructions when supplied. The historical 5G10.50 host test remains intact and passing.

## PSP experimental build

Back up the working `TF1Effects.prx`, all card files, PPSSPP saves, and prior log. **Full PPSSPP restart after installing**; never hot-swap the PRX. From the unpacked project root, using the same PSPDEV/Docker setup that compiled 5G10.50:

```bash
make probe NATIVE_TRIGGER_SUBSCRIPTIONS=1 NATIVE_MULTI_TRIGGER_PROBE=0 FUSION_TRIGGER_PROBE=1 NATIVE_NORMAL_TRIGGER_PROBE=1 FUSION_AB_VARIANT=1 FUSION_OBSERVER=0 SUMMON_ROUTE_PROBE=0 SUMMON_EVENT_TRACE=0 LUA_COST_V1=1
```

The build should produce `build/TF1Effects_UNIFIED_PROBE.prx`. Install it as `TF1Effects.prx` in your PPSSPP plugin folder.

**Importantly, there is NO `MULTI_PROBE_CARD_ID` nor `NORMAL_PROBE_CARD_ID` requirement with this feature.** When the new option is disabled, the previous single-card behavior remains unchanged.

## In-game examples

- **6834**: keep your *existing, working* `cards/6834/card.toml`, `effect.lua` and three GIMs. Its `on = "monster_summoned"` grants +1000 LP on Normal or Special Summon.
- **6836**: copy `examples/5G10_51_6836/card.toml` and `effect.lua` into `cards/6836/` under the plugin directory. You may duplicate the three GIMs from `cards/6834/` for this diagnostic only: `cardh.gim`, `cardm.gim`, `thumbnail.gim`. Artwork GIM files are not supplied in this archive.
- Ensure 6836 is available in your own custom-card set. If not, change **both** its `card.toml` `id` and Lua `card_id`, and use the corresponding folder ID; the engine does not require 6836 specifically.
- The `card.toml` for 6836 defines an ordinary LIGHT Warrior Effect Monster (Level 4; ATK 1500 / DEF 1200). The script only grants +300 LP on native event 8.

Startup console should show (among other lines):

```
[TF1MULTI] prepared=2 first=6834
[TF1SUB] id=6834 events=6,8 g1=1
[TF1SUB] id=6836 events=6,8 g1=1
[TF1MULTI] both_installed=1
```

**Check these gameplay cases:** Normal Summon 6834 => exactly +1000 LP. Normal Summon 6836 => no LP gain. Revive 6834 using Premature Burial => exactly +1000 LP. Revive 6836 with Premature Burial => exactly +300 LP. Verify neither is manually activatable and both can coexist in a duel with no duplicate effects. If a Special Summon cannot be tested because the GY or board state is unsuitable, do not count it as pass.

Compare original Breaker/Hannibal (Normal) and Electrum (Special) behavior if convenient; log any crashes, wrong trigger count, activation without summon, or regressions. Multiple duels after restart are especially valuable.

## Boundary / rollback

- This is a **two-event, multiple-card** implementation, not yet a general event API for arbitrary timings.
- `on` remains a **single string**. No multi-value `on` array, new Lua key or hand-written keyword dictionary was introduced.
- The `condition` callback runs at the native Group1 feasibility point, never from inside the native producer.
- Default build options do not activate the new broker. No original `libduel_eng.prx` bytes are changed or packaged.
- No PSP binary was compiled in this environment; no in-game success is claimed for 5G10.51 yet.
- For immediate rollback restore the backed-up **5G10.50 working PRX**, and optionally remove `cards/6836/`. Fully restart PPSSPP.
