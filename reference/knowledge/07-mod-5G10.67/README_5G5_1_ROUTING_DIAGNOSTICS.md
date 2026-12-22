# 5G.5.1 — Override Routing Diagnostics (Dian Keto 4348)

**Observed by user:** original Dian Keto effect triggered after testing 5G.5.0. The root cause is **not yet confirmed**. Do not claim a fixed runtime bug on the basis of host tests.

This revision keeps the 5G.5.0 runtime and native logic unchanged but fixes missing dynamic resolve counters and makes fallback/worker failures observable. It does **not** automatically prevent the vanilla effect if the script failed to load or the lookup is missed. The update intentionally avoids inventing an unsupported fix without the actual PPSSPP log.

## Before rebuilding

Get the log from your CURRENT 5G.5.0 run first (no recompilation needed):

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G5|5G3|5F1|registry|hook install|lookup)' "$LOG" | tail -n 100
```

- `5G5 runtime READY card=4348 group=0` must appear to establish that `resolve=function(ctx)` was accepted.
- `5G3 original script scan plans=0` or `unsupported program; vanilla retained` means no compatible override registered.
- `hook install=<negative>` or registry bind FAIL means hook not installed.
- `5G3 lookup ... matched=0` after activation means native registry not selected (provided lookup counts increased).
- **The 5G.5.0 `resolve=0` counter is misleading**: dynamic `resolve()` was never included in that counter. This revision fixes it.

## 5G.5.1 install and test

Build as in `README_5G5_0_RUNTIME_CONTEXT.md`, keeping `LUA_RUNTIME_CTX=1` and `LUA_COST_V1=0`, replace PRX and copy `examples/5G5_0_4348/effect.lua` to `cards/4348/effect.lua`. Exit PPSSPP completely and restart, then test on a NEW duel (not a savestate).

After activation, extract:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G5\.1|5G5 runtime|5G3 original script scan|5G3 lookup|hook install|registry)' "$LOG" | tail -n 85
```

Diagnosis:

- `boot ... plan=0`: script not loaded or invalid, so vanilla may be used. Check actual script path and `5F1 card` errors.
- `boot ... plan=1 runtime=0`: static script loaded instead of runtime example or runtime flag was not enabled.
- `boot ... plan=1 runtime=1 group=0` and `bind` agrees: routing registry contains the dynamic override.
- `matched=0` while `lookup total` increases for 4348: custom lookup falls back to vanilla; next inspect effective group histogram and probe build.
- `matched>0`, `enter=0`: registered slot reached by lookup but native slot0 never invoked; investigate scheduler phases.
- `enter>0`, `badctx>0`: context/LP acquisition fails; this is not a registration issue.
- `enter>0`, `fail>0`, `last_rc=-3`: worker response timeout; `-2`: rejected because duel inactive, generation mismatch, or busy mailbox.
- `ok>0`, `actions=0`: no valid action returned (Lua error, disabled callback or zero operations).
- `actions>0`: C native actions were executed; verify what precisely appears on the game screen.

The diagnostic counters are sampled from the worker every ~1 second. `enter` means the native runtime callback was entered, **not** necessarily that a Lua action succeeded. Avoid sending the whole log: only the final ~85 lines with these markers.

**Host tests:** `python3 tests/test_5g5_runtime_context.py`; as before, neither PSPDEV nor PPSSPP has been exercised in this environment.
