# TF1Effects 5G.5.2 — Runtime Manifest Diagnostics

## What we know from PPSSPP `rex.txt`

The user observed the original Dian Keto effect. The log includes:

```
[TF1M] 5F1 vm ready lua=Lua 5.4 heap=1048576 bridge=1
[TF1M] 5G3 card=4348 unsupported program; vanilla retained
[TF1M] 5G3 card=4348 load failed=-7 (vanilla)
[TF1M] 5G3 original script scan plans=0
[TF1M] registry groups=0,0,0,0
[TF1M] 5F1 duel begin gen=1 ... scripts=0
```

The file is being parsed but `compile_native()` rejects the program **before registration**. The Lua VM exists, but the resolve callback is not installed, and there is no basis to blame scheduling/LP APIs yet.

The precise rejection reason cannot be determined from this filtered log alone. Two paths cause `-7`: an effective compile with `LUA_RUNTIME_CTX=0` encountering `resolve=function(ctx)`, or a different/incompatible on-disk `effect.lua` (e.g. static `cost` with `LUA_COST_V1=0`). The exact 5G5 example **passes host validation with the runtime macro on and fails with -7 when off**.

## 5G.5.2 changes

This is a **diagnostic and reproducibility update**, not a claim that PSP runtime dispatch is fixed.

- Boot prints `5G5.2 compile flags: runtime=1` or `runtime=0` and `lp_cost=0|1`.
- Before compilation, logs `5G5.2 input 4348 resolve=function|table|nil|other cost=...`.
- The parser reports whether unknown root fields were rejected or a callback function requires the runtime compile flag.
- A single controlled build script **forces the intended flags** and copies the published Dian Keto test script into the packaged plugin. It validates the PSP build stamp and that the packaged Lua matches the example.
- Host tests now test the **actual published script**, rather than only an equivalent generated snippet. Existing fallback behavior remains intentionally unchanged if an invalid script is encountered.

## Build

From the extracted source directory, run:

```bash
bash tools/build_5g5_2.sh
```

Docker with PSPDEV must be working. The script uses `make clean`, `make package`, `LUA_RUNTIME_CTX=1`, `LUA_COST_V1=0`, `LUA_NATIVE_V2=1` and the established graphics/DB/archetype flags. It deliberately overwrites `cards/4348/effect.lua` **inside the extracted test source tree only** with the known example; it does not touch the installed PPSSPP copy.

Install both files from the resulting release tree into the matching PPSSPP plugin paths:

```
release/PSP/PLUGINS/TF1Effects/TF1Effects.prx
release/PSP/PLUGINS/TF1Effects/cards/4348/effect.lua
```

Exit PPSSPP completely and start a **fresh duel**, not an old savestate. Back up the runtime-confirmed 5G.3.1 PRX. Do not switch to an unverified LP-cost test at the same time.

## Expected startup markers and next diagnosis

When the exact test input is installed, boot should show:

```
[TF1M] 5G5.2 compile flags: runtime=1
[TF1M] 5G5.2 compile flags: lp_cost=0
[TF1M] 5G5.2 input 4348 resolve=function cost=nil
[TF1M] 5G5 runtime READY card=4348 group=0 lp_cost=0
[TF1M] 5G3 original script scan plans=1
```

Only after those markers should we investigate the registry, native slot0 routing, snapshot RPC, and actual actions. If `runtime=0`, the wrong PRX/compile flags were installed. If `resolve=table` or `cost=table`, the installed `effect.lua` is different from the test. If `runtime=1` and `resolve=function cost=nil` but `-7`, investigate parser behavior on PSP specifically and share the full relevant startup lines.

Extract startup lines in one command:

```bash
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '5G5\.2|5G5 runtime READY|5G3 card=4348|5G3 original script scan|registry groups|5F1 duel begin' "$LOG" | tail -n 45
```

The repetitive `5G3 lookup` log with nine format parameters may be unrenderable in PPSSPP and is not needed for this initial registration check.

## Testing status

Host tests passed on this source: `test_5g5_runtime_context.py` with runtime on/off and LP cost on/off, `test_5g4_lp_cost.py`, `test_5g3_native.py`, `test_5f1_bridge.py`, `test_5g2_minimal.py`. PSPDEV build and PPSSPP runtime **not performed** in this environment.
