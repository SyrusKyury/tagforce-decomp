# TF1Effects 5G10.51 — Dynamic multi-card native G1 subscriptions

**Date:** 10 November 2026. **Baseline:** 5G10.50 experimentally confirmed by user in PPSSPP: custom 6834 triggered on both Normal and Special (the Special Summon was via Premature Burial). **Status 5G10.51:** new implementation, host verified only; PSPDEV build and PPSSPP testing outstanding.

## Summary

5G10.50 proved one ordinary custom Effect Monster can be admitted by **two native event producers** through one Group1 registry entry. Its broker and Normal producer were still hard-coded to one Card ID. 5G10.51 adds a new build option, `NATIVE_TRIGGER_SUBSCRIPTIONS=1`, that discovers multiple independently loaded `on="monster_summoned"` scripts, publishes **one G1 row per eligible ID**, and shares the existing production-native check+resolve callbacks. The old build option remains available unchanged.

An ordinary custom Effect Monster with a valid `on="monster_summoned"` can now reach both code 6 (Normal Summon) and code 8 (Special Summon) after successful native producer admission. `condition(ctx,event)` can filter by `event.native_code` in Lua; `resolve(ctx)` uses the unchanged runtime. Fusion Effect monsters use the FTP original special-only path.

## Native architecture maintained

- Normal producer `0x1D910`, existing original comparator patch at `0x1E684`.
- Special producer `0x1F324`, existing original comparator patch at `0x1FD74` (native-positive A/B variant).
- Both continue through game routine `0x49E40` (native admission) and original queues/handlers.
- One unique native `(card_id, G1)` registry entry; no additional group3 manual entry for `on` scripts.
- The broker `tf1_mtp_check/tf1_mtp_resolve` verifies real `source_event`, Group1, code6/8, CardRef zero and both hook-install outcomes, then dispatches the existing Lua condition and resolve pipeline.
- No event bus, execution in candidate producer, extra hook, new method inference, or changes to original effects.

## Implementation changes

- `src/tf1_multi_trigger_probe.c`: bounded list (max 24) for eligible card programs, single shared G1 callback pair; legacy one-card mode if new flag absent.
- `src/tf1_normal_trigger_probe.c`: candidate matcher uses bounded list; populated from broker subscriptions in new mode; old Card ID selection retained otherwise.
- `src/tf1_registry.c`: verifies **all** shared entries exist in both producer lists before subtracting their count and emitting only one row per card.
- `src/tf1_lua_engine.c`: under new flag only, accepts the existing `on` key for ordinary Effect Monster; still rejects unsupported kinds, costs and targets.
- `src/main.c`: startup log `TF1SUB` for each subscribed ID.
- `Makefile`, `Makefile.psp`: optional feature flag, independent of old fixed-ID experiment, mutually exclusive with it.
- `tests/test_5g10_51_subscriptions.c`: actual native registry and two ordinary cards plus a Fusion counterexample; fail-closed and reinitialization.
- `tests/test_5g10_51_subscriptions_lua.c`: actual Lua 5.4 loader, distinct 6834 and 6836 scripts, code6/8 filter, +1000/+300 LP host effects, preserved legacy mixed-card tests.
- `tests/test_5g10_51_subscriptions.py`: host compiler orchestration, optional immutable original PRX SHA-256 and MIPS instruction checks.

## Tests executed

- **PASS** new native C test: cards 6834 and 6836, G1 unique per ID, independent native code6/8 events, rejection of event7/other group/unknown card/cardref, callback readiness, empty subscription reset, Fusion 6838 special-only.
- **PASS** new real-Lua C test: both programs loaded, Lua conditions independent, one G1 entry for each, +1000 LP on 6834 and +300 LP on 6836 only at code8.
- **PASS** SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` from the supplied original `gmodule/libduel_eng.prx`, 13 original MIPS signatures, and negative hash-change control.
- **PASS** existing `make test-multi-trigger`, `make test-normal-trigger` and `make test-explicit-on` host regressions.
- **NOT EXECUTED:** PSPDEV-generated `.prx` build, in-game PPSSPP 5G10.51, multiple duels/instances, vanilla-card runtime regressions.

## Next runtime acceptance criteria

In PPSSPP with two separate card folders: 6834 Normal +1000, 6836 Normal +0, 6834 Special via Premature Burial +1000, 6836 Special via Premature Burial +300, no Group3 manual field activation, no duplicate execution; Breaker/Hannibal and Electrum unchanged. Validate over multiple duels/restarts and capture `[TF1SUB]`, `[TF1MULTI]`, `[TF1NORMAL]`, `[TF1TRIG]` log lines.

The next step after runtime confirmation is additional producer families (Flip Summon etc.), not expanding the Lua event syntax prematurely.
