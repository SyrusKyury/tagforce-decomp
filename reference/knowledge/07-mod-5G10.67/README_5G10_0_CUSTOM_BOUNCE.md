# TF1Effects 5G.10.0 — Custom monster Lua native bounce probe

**Status: host-validated, NOT tested in PPSSPP. Experimental.**

This build extends the 5G.9.1 pre-Lua-CardInfo baseline with one bounded,
validated Lua action: `ctx:return_to_hand(ctx.targets[1])`. It uses the
**existing** `effect_return_to_hand()` audited native primitive, `slot4`
CardRef identity verification and the same Lua worker mailbox as `destroy`.
There is **no** new free-form PSP pointer access or per-card C code. The
operation fails closed on a stale target, a forged Lua target, or any
native rejection. Existing 4348/4349 Lua effects are unchanged.

## Card 6830 test

Keep the user-confirmed Fusion+HERO TOML and all three external GIMs in
`PSP/PLUGINS/TF1Effects/cards/6830/` and copy
`examples/5G10_6830/effect.lua` to that installed directory.

**Not a fully implemented Fusion Summon effect**. The 5G.9 native group
routing maps custom Fusion Effect monsters to group 3, with no confirmed
Fusion-Summon automatic trigger. `on_fusion_summoned` is only a Lua observer
and is NOT wired to the engine event, so do not include it or claim it
works. Further, the available selector enumerates **monsters only**, not
Spells/Traps. This sample returns a selected **monster** to its owner's
hand when the game makes its group-3 effect available. Whether group 3
allows this on a custom Fusion is a PPSSPP-only runtime test.

If the duel hangs with `effect.lua`, rename ONLY
`cards/6830/effect.lua` to `effect.lua.disabled` and restart PPSSPP;
the proven 5G.9.1 CardInfo/graphics/Fusion/HERO path should return.

## Building and deploying

In this source directory: `make all` (Docker/pspdev required).
Install the newly built `build/TF1Effects.prx` to the PPSSPP plugin folder,
then copy the example Lua file into the installed `cards/6830` folder.
Merely putting the script in the original 5G.9.1 build will not provide
`ctx:return_to_hand`: that runtime bridge predates this extension.

For PPSSPP logs, capture `5F1 card=6830 lua loaded`, `5G5 runtime READY
card=6830 group=3`, `registry groups`, `[5H] NEW-PATCH`, and slot1/4
traces. Running `make batch-check` performs host regression tests; PSP
building and game behavior are not verified in this environment.
