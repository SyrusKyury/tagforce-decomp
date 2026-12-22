# TF1Effects 5G.10.2 — Native Fusion Observer (only diagnostics)

Based on 5G.10.1 (warning fixes) / 5G.9.1 (CardInfo-before-Lua). No changes to
existing Lua effects, GIMs, TOML, fusion recipes or archetype support.

**Status:** four call sites verified against *original* EU `libduel_eng.prx`
(SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`),
C diagnostic cross-compiled to MIPS with strict warnings, MIPS assembly checked,
and project `make batch-check` successful. **Not tested in PPSSPP.** This is a
candidate diagnostic build, not proof that the game emits the hypothesized
semantic Lua event.

## Exactly what is hooked

| Stage | Original text offset | Original `JAL` target | Meaning of interception |
|---|---:|---:|---|
| 1 | `0xA1934` | `0x21BE4` | Polymerization-style effect requests native summon operation (before call) |
| 2 | `0x200A0` | `0x49E40` | Special Summon event path requests native eligibility check (before call) |
| 3 | `0x49EA8` | `0x49BB0` | Accepted normal-path effect context is about to be constructed (before call) |
| 4 | `0x4E108` | `0x4DE54` | Pending-context queue is about to move into active processing (before call) |

The original `JAL` delay-slot instruction always executes first. We replace
**only the four calls**, verify all original instructions and delay slots prior
to any patch, then tail-jump to the original call target. Other call sites,
including specialized direct enqueue wrappers, are deliberately unmodified.
If any signature differs, installation is refused with NO call-site patches.

Every original argument register is restored before the original callee runs;
this includes `$a0-$a3`, `$v0-$v1`, `$t0-$t9`, `$gp`, `HI`, `LO`, and return
address. The source card and summon method are **not inferred** from the raw
register data until validated by a controlled PPSSPP trace.

## Build, install and revert (Fedora / PPSSPP Flatpak)

From the extracted project directory:

```bash
make all
```

The project root sets `FUSION_OBSERVER=1` by default. This builds the normal
plugin plus the optional observer (the four native JAL hooks are only installed
if every original instruction matches). Preserve your working plugin PRX as a
backup and replace **only** `TF1Effects.prx`:

```bash
D="$HOME/.var/app/org.ppsspp.PPSSPP/config/ppsspp/PSP/PLUGINS/TF1Effects"; cp "$D/TF1Effects.prx" "$D/TF1Effects.prx.before-5G10_2" && cp build/TF1Effects.prx "$D/TF1Effects.prx"
```

Keep your existing `cards/6830/card.toml`, GIMs, and `effect.lua` unchanged.
Close and restart PPSSPP fully (the module is loaded once per duel).

To build **without any observer code**, restoring 5G.10.1 behavior:

```bash
make all FUSION_OBSERVER=0
```

Then reinstall `build/TF1Effects.prx`, or restore the saved PRX backup. The
observer is not toggled at runtime because safe unpatching while native code
is executing would require more complex synchronization.

## Test sequence (one fresh duel per scenario)

1. **Positive custom Fusion**: Polymerization summons 6830 with 6310+6313;
   do not alter its current repeatable Lua effect (this is NOT a trigger test).
2. **Original 2-material Fusion**: same spell, vanilla Fusion monster; compare
   stage 1,2,3,4, including raw registers and their ordering.
3. **Non-Fusion Special Summon**: another ordinary Special Summon. Does stage
   2 appear without stage 1? Which arguments differ?
4. **Negative Fusion**: Polymerization attempted without a valid Fusion or
   with no valid materials. Does stage 1/2 appear? Do NOT assume stage 2 means
   success before correlating with results.
5. Optional: Miracle Fusion (6432), four-material Electrum (6639), Ritual
   Summon, LV3 -> LV5, then duel reload.

First inspect the startup status: `[TF1OBS] JAL observer install=0`. A
nonzero value means **all four observer hooks are disabled**; the base
plugin should continue working. On crash/freeze, install the backed-up PRX;
report which test and the last log entries.

## Log collection

Use the existing PPSSPP Flatpak log (no overlay and no separate file I/O):

```bash
grep -E '\[TF1OBS\]|duel LOADED|duel unloaded' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" > tf1_fusion_observer.log
```

`stage=1..4` correspond to the four call sites above; `seq` is a **plugin
observation sequence**, not a native event ID or a simultaneous-event batch.
`caller` is an absolute runtime return address; subtract the reported duel
module base to map back to a text offset. `a0..a3`, `t0..t1`, `s0..s2` are
opaque MIPS register snapshots. `gen` distinguishes duel module loads.
The logger reads at most 12 records per 10 ms tick and the ring has 256 entries.
If output cannot keep up, `lost=N` reports dropped records rather than
blocking native logic. Stage 3 is bounded to 48 observations after each stage
1/2; stage 4 to 4 observations. High-volume traces may still affect
emulation performance; keep the first test short.

**Important limitations:** this does not yet hook every possible event
producer, does not capture the post-call return value, does not inspect game
memory through unverified pointers, does not identify Fusion vs non-Fusion on
its own, and does not change native activation windows or cards. It is a
minimal correlation probe to decide where the eventual semantic bridge
belongs, not the semantic bridge itself.

## Local static and host checks

```bash
make test-fusion-observer
python3 tests/test_tf1_fusion_observer_original.py /path/to/gmodule/libduel_eng.prx
make batch-check
```

The exact original PRX is required only by the second command; it is not
included in this package. The source archive contains no redistributed game
binaries. Target PSPDEV/PPSSPP runtime verification remains to be done.
