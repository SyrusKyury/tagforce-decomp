# TF1Effects 5G10.8 — Native Summon Origin Analysis (upstream checkpoint)

**Starting point:** 5G10.7, confirmed by the user in PPSSPP: custom Fusion card 6830 gains 1000 LP when Fusion Summoned, does *not* gain LP when revived from the Graveyard, and does *not* offer manual field activation. Do not change the working `cards/6830/effect.lua`.

## What was learned from the previous log

The earlier `[TF1TRIG]` aggregate rose from `checks=5 custom_pass=3 slot2=3 slot0=3 lua_dispatch=3` to `checks=9 custom_pass=4 slot2=3 slot0=3 lua_dispatch=3`. That is consistent with an additional custom-ID match that did not reach the Group 1 feasibility/resolution callbacks, but the earlier 5G10.7 `[TF1EVT]` only observed those callbacks, not the preceding decision point. Aggregate counters alone cannot timestamp or classify a Summon.

## What this diagnostic changes

- Adds **stage 0**, logged as `[TF1ORIGIN] seq=N candidate=6830`, to the **existing** native custom-card comparison at `libduel_eng +0x1FD74`. This is the function `tf1_ftp_match` already invoked by the working Group 1 trampoline. It records an eligible custom-card ID that matched the plugin predicate **before the vanilla downstream summon flag / callback gate**.
- Stage 0 is recorded in the **same bounded 64-record ring** as the 5G10.7 `stage=1` feasibility check and `stage=2` Lua dispatch, so `seq` values preserve observation order within the callback producer. The queue still coalesces consecutive identical records and reports `lost`, `collapsed`; logs are drained only on the worker.
- Fixes PPSSPP's `sceKernelPrintf` formatting issue: `[TF1EVT] source`, `flags`, `payload`, `operand0` now print as **unsigned decimal** with `%u`. Those are the exact raw integers (not a semantic conversion); convert to hex offline if useful. Existing comparator accepts both the old hexadecimal and new decimal formats.
- Adds a **cumulative-snapshot comparison utility** `tools/compare_summon_origin.py` to separate Fusion and Reborn intervals, and host fixture tests.
- **No extra JAL hooks**, no changes to the original `+1FEFC` branch, Group 1 behavior, Lua parser, Group 3 suppression, `on`, or card data. The much wider `FUSION_OBSERVER=1` probe remains disabled by default.

## Limits of inference

- `TF1ORIGIN` is a *candidate-card lookup*, **not a Summon**, not an admission verdict, and has no `Tf1EffectContext`. It cannot contain `event.method`, `source_event` or summon flags; those fields are not fabricated.
- `native_code == 8` remains a packed Group 1 event code, **not** a proven Fusion method identifier.
- Even if stage 0 appears after revival but stage 1/2 do not, we will know only that the paths diverge **after the custom ID match and before the Group 1 callback**. We cannot yet attribute this to the native flag at +0x1FEFC without inspecting or instrumenting that individual decision, or comparing more vanilla effects.
- If no stage 0 appears on Reborn, the upstream path is different or was not reached; absence of an observation is not a proof about the game's general Summon implementation.
- No support for `event:was_summoned_by("fusion")` yet. Implementing that based on an unverified bit would be misleading.

## Build/test on Fedora

From the extracted project directory:

```bash
make test-native-summon-origin
make batch-check
make all
```

The diagnostic build defaults to `SUMMON_EVENT_TRACE=1` and `FUSION_TRIGGER_PROBE=1`. `FUSION_OBSERVER=0` (259 JAL call sites) stays off. For a normal lower-noise build, `make all SUMMON_EVENT_TRACE=0` after this study.

Back up your functioning plugin and replace **only** the PRX, keeping the installed TOML/GIM/Lua files unchanged:

```bash
D="$HOME/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP/PLUGINS/TF1Effects"; cp "$D/TF1Effects.prx" "$D/TF1Effects.prx.before-5G10_8" && cp build/TF1Effects.prx "$D/TF1Effects.prx"
```

Restart PPSSPP fully. Check `[TF1TRIG] gate install=0 ...` in the log; if not, *do not* interpret absent trace as a negative result. Revert to the backed-up PRX if any unexpected hang or regression occurs.

## Controlled experiment with cumulative snapshots

**Use the same PPSSPP session and duel**, and let the plugin worker flush log records between each action. Use a card 6830 already properly Fusion Summoned before trying Monster Reborn. Capture three cumulative filtered snapshots to keep event order and separate intervals:

1. Before summoning 6830, run:

   ```bash
   L="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; grep -aE '\[TF1ORIGIN\]|\[TF1EVT\]|\[TF1TRIG\]' "$L" | grep -av 'sceKernelPrintf' > before.log
   ```

2. Fusion Summon 6830 with Polymerization, observe the +1000 LP, then run:

   ```bash
   L="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; grep -aE '\[TF1ORIGIN\]|\[TF1EVT\]|\[TF1TRIG\]' "$L" | grep -av 'sceKernelPrintf' > fusion.log
   ```

3. Send that 6830 to the Graveyard, revive it with Monster Reborn, note whether LP change, then run:

   ```bash
   L="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; grep -aE '\[TF1ORIGIN\]|\[TF1EVT\]|\[TF1TRIG\]' "$L" | grep -av 'sceKernelPrintf' > reborn.log
   ```

4. Compare only lines added in each window:

   ```bash
   python3 tools/compare_summon_origin.py before.log fusion.log reborn.log
   ```

Do not restart PPSSPP or rotate/truncate its log between snapshots. If the comparison reports a changed prefix, recapture a controlled run. Send the **three log files** and tell me whether each action succeeded. When `lost>0`, repeat under lighter logging: a full queue drops diagnostic records, never callback execution.

## Host verification

`make test-native-summon-origin` checks the extended 5G10.7 native callback fixture, trace/no-trace compilation, ordering of `stage=0` and `stage=1`, absence of fabricated event context at stage 0, and the synthetic snapshot comparison utility. `make batch-check` covers the broader project. Neither proves PSP runtime behavior. No PSPDEV/Docker compiler or PPSSPP runtime is available here; you will build the PRX on Fedora and validate in PPSSPP.
