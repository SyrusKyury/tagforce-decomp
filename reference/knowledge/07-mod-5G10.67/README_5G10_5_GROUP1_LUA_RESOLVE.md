# TF1Effects 5G10.5 — Group 1 → Lua resolve proof (experimental)

## Scope

The 5G10.4 native Electrum-branch gate and the separate Group 1 entry remain intact.
The Group 1 `slot0` now dispatches the *existing* `tf1_lua_native_resolve` instead of a NO-OP, through the existing immutable-snapshot/worker mailbox.
It does not call the Lua VM from the native callback thread. The original Group 3 registration is deliberately untouched for this experiment.

**Important:** this is NOT a general `on`/`trigger` API, and it does not prove the native gate recognises every Fusion Summon method.

### Eligibility (fail closed)

An entry is admitted only if the custom card is `fusion_effect` and has an already compiled **Group 3 runtime Lua program** with **no `target`, `condition`, or `cost`**, including no static cost. No fixed card ID is used by the engine. Scripts with target selection (including the former 6830 bounce) stay Group 3-only in this experiment; they won't activate automatically.

The Group 1 slot0 also checks an eligible ID, event code 8, and zero native CardRefs before dispatch. The test does not change the native chain or select targets. If the game changes the event-code representation between slot2 and slot0, the resolver fails closed and logs `rejected > 0`.

### Critical source fixes

- `src/main.c`: `tf1_fusion_trigger_probe.h` is now included independently of `TF1_FUSION_OBSERVER` (was incorrectly nested; caused undeclared function build errors with the default flags).
- Split the seven-argument `[TF1TRIG]` line into two-argument calls, since PPSSPP truncates the original format.
- `src/tf1_registry.c`: Group 1 `slot0` routes into `tf1_ftp_lua_resolve`; `slot2` still uses event-code-8 check. Group 3 unchanged.

### How to test in PPSSPP

1. Back up your working PRX and `PSP/PLUGINS/TF1Effects/cards/6830/effect.lua`. This source ZIP does **not** contain your actual TOML/GIM setup. Keep those external assets unchanged.
2. Temporarily replace the deployed card's `effect.lua` with `examples/6830/effect.lua`, containing only `resolve=function(ctx) ctx:gain_lp(1000) end`. This *must* be done before starting a duel / loading the Lua plans.
3. Run `make clean && make all` (Fedora with PSPDEV / Docker available) and install the newly produced PRX. Fully restart PPSSPP.
4. Confirm `[TF1TRIG] group-1 Lua plans=1` (assuming only 6830 is eligible) and `[TF1TRIG] gate install=0` (0 = successful install).
5. Fusion Summon 6830, let its native Group 1 chain resolve, and check whether your LP increase by 1000. Do **not** activate the optional Group 3 manual effect during this observation.
6. Check `slot2`, `slot0`, `lua_dispatch`, `rejected` counters; then test a separate manual activation. The `lua_dispatch` counter only means the C resolver was called, **not** that the Lua request or LP change succeeded.
7. As a negative control, restore the target-based bounce script and restart PPSSPP: Group 1 plan count should be 0, and manual Group 3 should still work.

Log extraction:

```sh
grep -aE '\[TF1TRIG\]|5G5 card=6830|5G5.*runtime|5G5.*request' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -100
```

### Host verification

`make test-fusion-trigger-probe` builds with system `cc` and tests admissibility, dispatch, and invalid contexts. It does not verify worker execution on PSP.
This environment has neither PSPDEV nor Docker; no precompiled PRX is supplied. Full `make all` must be run on your Fedora machine.

### Later milestones

5G10.6: native target selection in Group 1, using the already validated R5 bridge.
Then separately design the Lua authoring API (event registration, predicates, optional/mandatory timing, and multi-effect cards) based on the native ABI. Never assume a new trigger is supported until its native event semantics have been audited.
