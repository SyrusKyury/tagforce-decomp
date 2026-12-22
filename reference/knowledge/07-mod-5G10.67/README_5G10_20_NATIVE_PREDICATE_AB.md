# TF1Effects 5G10.20 — Native Predicate A/B (research experiment)

**Base:** verified 5G10.10 source. **Scope:** ONLY the custom Card ID match in the original `libduel_eng.prx` Electrum comparator. **No changed Lua semantics.** The vanilla Electrum branch and all unrelated cards retain exactly the original native branch. This is not a general `monster_summoned` implementation.

## Hypothesis

At offset `0x1FD74`, the plugin already recognizes eligible custom Fusion Effect cards (e.g. 6830). Previously the custom match always re-entered the original Electrum predicate at `0x1FEFC`, which checks `u16(0x10D0A8)&1`.

- **A (FUSION_AB_VARIANT=0)**: original custom target `0x1FEFC` (Electrum's native bit gate).
- **B (FUSION_AB_VARIANT=1)**: for custom matches *only*, target native `0x1FE9C`: sets `$v1=1` and branches to the **same** later gate at `0x1FF1C`.

The B variant bypasses ONE native local predicate only. It DOES NOT cause the engine to visit this catalog after every Summon, bypass preceding `0xE0B38` or subsequent gates, alter code `0x08`, inject a new event, or classify the summon method.

The code changes only `g_tf1_ftp_match_pc`; trampoline preservation, registration, condition checks, resolve and every native non-match fallthrough remain as in 5G10.10. This is a potentially behavior-changing experiment for a custom card. Preserve your PPSSPP save and original plugin. Perform it on a disposable duel.

## Host verification (no PSPDEV needed)

```
make test-summon-ab
```

When you have the **original EU `libduel_eng.prx`** available, stronger verification:

```
make test-summon-ab ORIGINAL_DUEL_PRX=/path/to/gmodule/libduel_eng.prx
```

The native check verifies SHA256, the original Electrum branch and both native entrypoints. Host tests cover target selection for both A and B. A full PSPDEV build / PPSSPP runtime test has not been run here.

## Build and test A, then B

Keep your existing `cards/6830` and `effect.lua` **unchanged**. Both variants need the same eligible 6830 Lua plan; otherwise the gate isn't installed. `make probe` cleans before building, preventing the B variant from accidentally reusing A object files. The normal 5G10.10 observer is disabled solely to minimize log noise; the A/B comparison uses the existing `[TF1TRIG]`, `[TF1ORIGIN]` and `[TF1EVT]` logs.

**Variant A**:

```
make probe FUSION_AB_VARIANT=0 FUSION_OBSERVER=0 SUMMON_ROUTE_PROBE=0
```

Install `build/TF1Effects_UNIFIED_PROBE.prx` to PPSSPP's `PSP/PLUGINS/TF1Effects/TF1Effects.prx` in the existing plugin install. Restart PPSSPP completely. Confirm:

```
[TF1AB] variant=0 target_offset=130812
```

During one duel: take a snapshot before Fusion; Fusion Summon the same card 6830 and snapshot; send it to GY and revive with Monster Reborn, then snapshot:

```
bash tools/snapshot_5g10_20_ab.sh A_before
bash tools/snapshot_5g10_20_ab.sh A_fusion
bash tools/snapshot_5g10_20_ab.sh A_reborn
```

**Variant B**: close PPSSPP entirely, preserve/save the A log snapshots, install the next build, restart, repeat an equivalent duel (ideally the same save state or same scripted sequence):

```
make probe FUSION_AB_VARIANT=1 FUSION_OBSERVER=0 SUMMON_ROUTE_PROBE=0
```

Confirm:

```
[TF1AB] variant=1 target_offset=130716
```

Then:

```
bash tools/snapshot_5g10_20_ab.sh B_before
bash tools/snapshot_5g10_20_ab.sh B_fusion
bash tools/snapshot_5g10_20_ab.sh B_reborn
```

**Compare:**

```
python3 tools/compare_5g10_20_ab.py A_before.log A_fusion.log A_reborn.log B_before.log B_fusion.log B_reborn.log
```

Use a single game session *per variant*; counters reset on PRX reload. Avoid unrelated Summons between snapshots and explicitly record whether 6830 gained LP on each Summon. The checker reports differences between cumulative counters, not raw totals. The `[TF1ORIGIN]` records are candidate lookup events **not proof of a completed Summon**.

## Interpreting the A/B result

- **B reaches the comparator after Reborn, A reaches comparator but only B reaches Group 1 callback:** the original Electrum bit predicate was decisive for this case.
- **Neither variant reaches the comparator for Reborn:** the native caller never visited this selector; relaxing the predicate cannot help and another producer must be mapped.
- **B reaches comparator but not Group 1 callback:** a subsequent native feasibility/context gate blocks the request; inspect `0x1FF1C → 0x200A0 → 0x49E40`.
- **Both variants reach Group 1 callbacks on Reborn:** the source of earlier no-LP behavior lies later, potentially in effect processing/other conditions; do not automatically infer a native Fusion classification.
- **Unexpected activations or other regressions:** restore the unmodified, proven 5G10.9 PRX. Don't adopt B as a production behavior.

Scope limitation: `0x1FE9C` is a **native always-positive local predicate**, not a promise that `0x08` is emitted for every Special Summon. No new claim is made about the semantic meaning of the global bit.
