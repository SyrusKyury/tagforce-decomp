# TF1Effects 5G.10.3 — Native Call Flow Observer (diagnostic only)

## Goal

Extend 5G.10.2: the last real PPSSPP trace contained only one observer entry
from Polymerization (`stage=1`, `a3=12E50001`). Prior tracing installed four
*callsite-specific* hooks. This version inspects all original **direct `jal`
callers** of five relevant native routines, rather than assuming the game
always enters through those four callsites. No Lua API, GIM, Fusion recipe,
CardInfo or native effect activation logic is changed.

**Status:** baseline project `make batch-check` passes; entire 259-entry
callsite/delay-slot table is checked against original EU `libduel_eng.prx`
(SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`).
Observer C compiled with strict warnings targeting MIPS using Clang + PSP API
stubs; MIPS assembly wrappers compiled. **No full PSPDEV `make all` or PPSSPP
runtime test has been completed in this environment.**

## Instrumented callee targets

| stage | original native callee | Number of original direct `jal` callsites | What we can observe |
|--|--|--:|--|
| 1 | `+0x21BE4` | 72 | Engine request entry, including Polymerization at `+0xA1934` |
| 2 | `+0x219D8` | 31 | Direct callers of operation preparation |
| 3 | `+0x49E40` | 146 | Direct callers of native effect filtering / enqueue-request |
| 4 | `+0x49BB0` | 9 | Calls to native effect-context constructor, including special enqueue paths |
| 5 | `+0x4DE54` | 1 | Native pending-to-active queue transfer call |
| **Total** | | **259** | |

**Important:** a stage is an **entry into a callee through a direct `jal` call**,
not a semantic duel event or a completed action. Tail jumps (`j`), indirect
calls (`jalr`), and calls from plugin code do not pass through these patched
call sites. In particular, `+0x21BE4` *tail jumps* into `+0x219D8`, so stage 1
can occur without stage 2 even when the operation preparation ran. A missing
stage is not proof that a game operation never happened.

We intentionally do **not** capture return values or place entry hooks in
native function prologues. To do that correctly would require a dedicated
trampoline/return-preservation design, which is not yet validated. This
version instead correlates callee entries, their original caller addresses,
and progression to later call stages.

## Safety and implementation

- All 259 original `jal` machine words **and all 259 original delay slots** are
  verified before any patch is published. Any deviation makes the observer
  refuse installation; no partial patching is attempted.
- The original `jal` executes its existing delay slot and then reaches a tiny
  wrapper. The wrapper saves registers/HI/LO/RA/GP, records a snapshot in a
  bounded in-memory ring, restores the machine state and **tail-jumps** to the
  unmodified native callee. It does not insert an extra native call stack frame.
- **Every call is counted**, even if a record is sampled away or the ring is
  full. Sample first 20 per stage, then one in 64; Polymerization at
  `+0xA1934` is always included. `drop` counts ring-full losses; `unknown`
  counts sampled/unsampled callers whose original offset did not map to a
  verified stage-specific callsite.
- Per-stage `top stage=... site=... calls=...` lines identify the most active
  original caller (exact count, not estimated from sampling). The totals and
  top sites are printed after changes, roughly every two seconds, and when
  the module unloads. All printing is on the plugin worker, not in native
  callbacks.
- The probe has a larger scope than 5G.10.2 and may affect performance. It is
  **diagnostic, not a release build**. Keep a copy of the previous verified
  `TF1Effects.prx`. If there is a freeze or an unexplained regression, restore
  the previous PRX immediately.
- No native PRX, EBOOT or copyrighted game binary is distributed in this ZIP.

## Build and installation

Extract the project, from its root:

```sh
make all
```

This source snapshot defaults to `FUSION_OBSERVER=1`. To build the exact same
logic with the observer disabled:

```sh
make all FUSION_OBSERVER=0
```

Back up and replace the plugin only; leave `cards/6830/card.toml`, all three
GIM files and `cards/6830/effect.lua` unchanged:

```sh
D="$HOME/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP/PLUGINS/TF1Effects"; cp "$D/TF1Effects.prx" "$D/TF1Effects.prx.pre-5G10_3" && cp build/TF1Effects.prx "$D/TF1Effects.prx"
```

Fully close and reopen PPSSPP.

## Test sequence

1. Begin a fresh duel and check startup includes
   `[TF1OBS] call-flow observer install=0 (259 callsites, observe-only)`.
   If nonzero, installation was rejected; do **not** interpret absent stage
   logs as absent native events.
2. Use Polymerization to Fusion Summon custom 6830 using Avian and Sparkman.
   Verify normal outcome; you may activate the existing single-target Lua
   bounce once to check it remains functional, but do not change the script.
3. In a separate controlled duel, use Polymerization with an original Fusion.
4. In a separate duel, perform a non-Fusion Special Summon and compare hits.
5. Optional later tests: Miracle Fusion; unsuccessful/aborted Fusion; LV3->LV5.

After each experiment, preserve the PPSSPP log. Extract all entries, not
`tail -n 800` because verbose PPSSPP logs can cover milliseconds:

```sh
grep -aE '\[TF1OBS3\]|\[TF1OBS\]|\[TF1M\] duel (LOADED|unloaded)' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" > tf1_callflow_trace.log
```

Send the trace and indicate whether each Fusion was actually completed.
Avoid mixing multiple historic sessions if possible; generation `gen` and
module LOAD/UNLOAD lines help separate them.

## How to read the logs

```text
[TF1OBS] call-flow observer install=0 (259 callsites, observe-only)
[TF1OBS3] hit gen=1 seq=1 stage=1 site=0A1934 ra=... a0=... a1=... a2=... a3=12E50001
[TF1OBS3] totals req=... prep=... filter=... build=... drain=... drop=... unknown=...
[TF1OBS3] top stage=1 site=0A1934 calls=...
```

This is a *format example*, not an asserted PPSSPP outcome. `site` is the
original `.text` offset of the intercepted call; `seq` is the observation
sequence and `gen` is the module-generation index, neither is an event ID.
Register snapshots are opaque. In the example above only the known
`a3=0x12E50001` request identifies Polymerization (4837); **no other bits
should be assigned summon-method meanings without independent evidence**.

## Reproducible source checks

```sh
make test-fusion-observer
python3 tests/test_tf1_fusion_observer_original.py /path/to/gmodule/libduel_eng.prx
make batch-check
```

The first test verifies all site encodings/ABI offsets in a host process; the
second requires an **original, unmodified EU** `libduel_eng.prx` and proves the
259 site table matches its bytes exactly. The third exercises historical Lua
regressions. The prebuilt PSP PRX is not shipped; compiling with PSPDEV and
running in PPSSPP remain the decisive runtime tests.
