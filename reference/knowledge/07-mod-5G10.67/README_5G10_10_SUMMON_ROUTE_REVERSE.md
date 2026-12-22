# TF1Effects 5G10.10 — Summon Route Reverse/Probe (diagnostic, not semantic dispatch)

## Why this version exists

The PPSSPP-confirmed 5G10.9 script:

```lua
return effect {
    card_id = 6830,
    on = "monster_summoned",
    condition = function(ctx, event)
        return event.card == ctx.self
    end,
    resolve = function(ctx) ctx:gain_lp(1000) end
}
```

currently gives +1000 LP for a successful Fusion Summon but **not** for a tested revival. The **intended** authoring contract is different: `on="monster_summoned"` with `event.card==ctx.self` should also react to revivals, while `summon_type(event,"fusion")` should narrow it to Fusion. Thus the current Group-1 adapter is a restricted, incomplete implementation of the desired event. Do **not** claim it is a generic summon event merely because it is named that way.

## What the source-level reverse engineering established

1. In `src/tf1_lua_engine.c`, the `on` parser currently accepts only `fusion_effect` cards in a known Group-1 path. The DSL name is general but the producer is not.
2. In `src/tf1_fusion_trigger_probe.c`, feasibility and resolve are filtered using `((source_event >> 6) & 0x3f) == 8`. This is a native event code, **not** a verified method-of-Summoning value.
3. `event.card` is built by aliasing the same Lua userdata as `ctx.self`; the adapter does not yet supply a separately identified event subject. The `==` test is validated only for the known self path.
4. An existing observer source (`src/tf1_fusion_observer.c`) already catalogs **259 original EU direct JAL sites** to five shared native routines. The catalog was built against the EU original `libduel_eng.prx` hash `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` and has an optional audit script. **This archive does not include the game module**, so the original binary was not newly re-audited here.
5. Previous source-based analysis picked four particularly informative, byte-signature-checked callsites. They are **checkpoints**, not proven successful summon notifications:

| Stage | Offset | Original callee | Candidate purpose (from prior analysis) |
|---|---|---|---|
| 1 | `0xA1934` | `0x21BE4` | Polymerization-style native request |
| 3 | `0x200A0` | `0x49E40` | Special-summon-related eligibility check |
| 4 | `0x49EA8` | `0x49BB0` | Build effect context |
| 5 | `0x4E108` | `0x4DE54` | Advance context queue |

The callsite observations occur *before* original callees run, so no return status / successful-summon assertion is possible. An absent hit at a particular callsite does not show that no native summon occurred: other callsites exist. This is a targeted comparison experiment.

## Changes in 5G10.10

- With `FUSION_OBSERVER=1 SUMMON_ROUTE_PROBE=1` (defaults for this diagnostic ZIP), only the **four** rows above are validated, hooked and sampled, NOT all 259. Their original JAL and delay slot must match, or installation fails without partial hooking. Their wrappers preserve the original registers/HI/LO and tail-jump to the native callee.
- Logs use `[TF1ROUTE]`, two decimal fields per line for PPSSPP printf compatibility. Each observed record has a `seq`, a `stage`, a `site` (decimal native text offset), a `generation` and a register snapshot. Registers and offsets **are raw values**; not Summon types, players, identities, or success flags. `dropped` in summaries reports bounded queue overflow; samples after the first 64 per stage are one in eight.
- No Lua event delivery, source identity, method detection, Group 1 registration, chain handling, or card metadata is changed. In particular, this version **does not** fix the generic `monster_summoned` semantics yet; its purpose is to gather the evidence required for a correct fix.
- To restore the previous observer-free hook configuration without modifying the game-facing Lua, build with `make all FUSION_OBSERVER=0 SUMMON_ROUTE_PROBE=0`.

## Build and PPSSPP test (same duel; important four snapshots)

```sh
make test-summon-route
make batch-check
make all
```

Save your installed PRX backup, install the built `build/TF1Effects.prx`, and fully restart PPSSPP. Leave the current 6830 `effect.lua`, TOML, and GIMs unchanged. Start a new duel, confirm `[TF1ROUTE] install=0 active_sites=4` and `[TF1TRIG] gate install=0` in the debug log. If either install fails (nonzero) or PPSSPP freezes, restore your previous known-good 5G10.9 PRX and report the log; do not interpret traces from an unsupported hook signature.

In the same duel do exactly this:

1. BEFORE using Polymerization, run `tools/snapshot_summon_route.sh before`.
2. Fusion Summon 6830 via Polymerization; verify +1000 LP; run `tools/snapshot_summon_route.sh fusion`.
3. Send 6830 to the graveyard WITHOUT reviving it yet; run `tools/snapshot_summon_route.sh graveyard`.
4. Revive the previously Fusion Summoned 6830 with Monster Reborn; verify no +1000 LP under the existing restricted adapter; run `tools/snapshot_summon_route.sh reborn`.
5. Compare: `python3 tools/compare_summon_routes.py before.log fusion.log graveyard.log reborn.log`.

`tools/snapshot_summon_route.sh` reads only the current byte-size prefix of PPSSPP's live debug log and writes a cumulative filtered file in the current directory. Leave PPSSPP running and allow a second or two for worker logging before every snapshot. Do not rotate or truncate PPSSPP's log between snapshots.

**Send all four logs and the comparator output**, and note any other summoning action (e.g. Sparkcreting) between captures. These snapshots will show whether any of the four *selected* native routes appears during revival and whether it coincides with the Group-1 callback. They cannot yet prove event kind or recover the physical identity of the revived card; those require subsequent investigation of the original native event producer and its verified data structures.

## Source verification

- `make test-summon-route`: four-site scope, original JAL / delay-slot signature tests and timeline parser.
- `make batch-check`: previous Lua / native infrastructure regressions.
- Optional original binary audit, if the exact EU original PRX is available **locally**: `python3 tests/test_tf1_fusion_observer_original.py /path/to/libduel_eng.prx`.

This package contains no copyrighted Konami binary. Neither target PSPDEV compilation nor PPSSPP runtime testing was possible in the build container.
