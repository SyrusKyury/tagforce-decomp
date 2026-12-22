# TF1Effects 5G10.7 — Native Summon Trace (read-only diagnostic)

**Starting point:** the PPSSPP-validated 5G10.6 `on = "monster_summoned"` Group 1-only effect. This package does NOT implement `event:was_summoned_by("fusion")`: no tested correspondence between TF1 native fields and Fusion/other Special Summons is available yet. Mislabeling the native code `8` as "fusion" would be an unjustified guess.

## What this changes

- The two already-proven Group 1 callbacks (`slot2` feasibility and `slot0` Lua resolution) now **optionally capture an immutable raw snapshot** of the input native context; the snapshots are printed on the existing worker thread.
- No new native JAL or branch hooks. The original admission and event-code `8` checks, Lua runtime scheduling, `on`, and Group 3 suppression remain unchanged. The wide `FUSION_OBSERVER` (259-site probe) remains OFF by default.
- A 64-entry bounded queue is used; repeated consecutive identical snapshots are collapsed. A full queue drops only diagnostic records, **never callback execution**. The log reports cumulative `lost` and `collapsed` counts. The worker drains at most 8 records per diagnostic cycle; it never logs inside a native effect callback.
- Each observation prints `[TF1EVT]` fields (`seq`, `stage`, `card`, `code`, `source`, `flags`, `payload`, `parameter`, `operands`, `refs`, `operand0`, `result`). `source` is the raw 16-bit `Tf1EffectContext.source_event`, `flags` is its **separate** `runtime_flags` member. `payload` is uninterpreted 32-bit native data. The plugin does NOT dereference it or assign any guessed meanings.
- `stage=1` = Group 1 feasibility check; `result=1` means accepted by the existing gate and condition, `0` means rejected. `stage=2` = Lua resolve dispatched; `result` is the native resolver return status, **not** proof that LP changed. `stage=3` = native slot0 rejected before dispatch.
- `code` equals `(source >> 6) & 0x3F` and currently must be `8` for activation. **8 is a native packed event code, not an established Fusion Summon method identifier.**
- Trace is enabled for `make all` in this diagnostic ZIP (`SUMMON_EVENT_TRACE=1`). To disable it for normal use, build with `make all SUMMON_EVENT_TRACE=0`. To disable the entire experimental native Group1 extender, also set `FUSION_TRIGGER_PROBE=0`; do not disable the extender while keeping trace enabled.

## What Lua should be installed?

**Keep your current working `cards/6830/effect.lua` unchanged** and keep the working GIM/TOML files. The raw trace is in native C and does not require any Lua API changes.

If you want a **simpler example without an explicit magic 8**, `examples/6830/effect_no_magic.lua` uses `on = "monster_summoned"` and just `resolve`, with no `condition`. The C `slot2` callback already enforces `native_code == 8` for that event, so you do not need to repeat the check in author scripts. This simplifies the script; it still **does not** guarantee "Fusion only".

## Build and install on Fedora

```sh
make test-native-summon-trace
make batch-check
make all
```

Back up the working PRX and deploy **only** the newly built `build/TF1Effects.prx`. Close and restart PPSSPP completely. Keep your external assets under `cards/6830` intact. PSPDEV/Docker target compilation and game execution have not been run in the authoring environment; host C and Lua regressions pass.

## Controlled PPSSPP test

1. **Fusion**: Fusion Summon custom 6830 using Polymerization. Confirm the expected +1000 LP and no manual activation. Let the duel continue briefly so worker logs flush. Capture all `[TF1EVT]` lines after the summon in `fusion.log` (command below).
2. **Non-Fusion Special Summon of the SAME CARD**: in the same duel after the proper Fusion Summon, put 6830 into the Graveyard and bring it back with Monster Reborn (if legally available). If this cannot be arranged, report the limitation rather than treating another summon as equivalent. Confirm whether +1000 LP triggers again. Capture only **new** `[TF1EVT]` lines in `reborn.log` using the second command below. Observe `stage=1` / `stage=2` and raw fields.
3. Optionally try other ways to Special Summon **6830**. A Ritual or Normal Summon **of a different card** will not produce `[TF1EVT]` in this version: we instrumented only the custom Fusion-effect Group 1 callbacks, not a universal summon event bus. Do not interpret an absent record for other cards as evidence about method flags.
4. If a comparison shows a stable distinguishing field, review actual vanilla callback use and perform negative controls before mapping it to a semantic API. Otherwise the next research step must inspect another native event producer, not fake `event.method`.

After step 1:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; grep -a '\[TF1EVT\]' "$LOG" > fusion.log
```

After step 2 (same PPSSPP session; capture only new lines):

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; grep -a '\[TF1EVT\]' "$LOG" | tail -n +$(( $(wc -l < fusion.log) + 1 )) > reborn.log
```

Quick side-by-side (from the project root):

```sh
python3 tools/compare_summon_traces.py fusion.log reborn.log
```

**Important:** A repeated Group 1 callback can occur during feasibility checks; one snapshot is not necessarily one successful Summon. Distinguish observations from on-screen outcomes. `lost > 0` indicates incomplete recording; repeat the test under lighter logging. If the game hangs or crashes, restore your backed-up 5G10.6 PRX immediately.
