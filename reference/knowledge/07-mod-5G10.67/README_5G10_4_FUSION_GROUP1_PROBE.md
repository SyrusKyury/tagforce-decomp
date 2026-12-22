> Historical 5G10.4 notes. For this package use `README_5G10_5_GROUP1_LUA_RESOLVE.md`.

# 5G.10.4 – Native Fusion Group-1 Probe (EXPERIMENTAL)

**Objective:** determine whether a custom Fusion Effect card such as 6830 can be admitted in the same native post-summon path as Elemental HERO Electrum (6639), **without running Lua `target()` or `resolve()`**. This is a controlled probe, not a completed trigger implementation.

## What is changed

- `libduel_eng +0x1FD74` contains the original `addiu $a0,$zero,0x19EF`; `+0x1FD78` contains the original `beq $v0,$a0,+0x1FEFC`, followed by a NOP. Our trampoline replaces **exactly these two instructions**, validating them before patching. Electrum retains the original successful branch; any non-custom ID continues at `+0x1FD80` with `$a0=0x19EF` and all other registers restored.
- A custom card is admitted only if the validated runtime TOML has `properties.kind==fusion_effect` and a loaded Lua native program already exists in group 3. The list is generated from loaded cards: **no special ID such as 6830 is added to the engine's source code**.
- For eligible custom cards the trampoline branches to the **unchanged** `+0x1FEFC`, where original game code checks bit `0x01` in the transient summon flags. This bit has not been proven to mean every kind of Fusion Summon. The probe does not assume that semantics.
- The native registry also receives a **separate group-1 entry** for each such card, with only `slot2` (check for event-code `0x08`) and `slot0` (NO-OP); the existing group-3 Lua entry is left untouched. Group-1 callback never runs Lua.
- Worker logs aggregate `[TF1TRIG]` counters: `checks` for the non-Electrum branch, `custom_pass` for custom cards accepted by the predicate, `slot2` for native group-1 feasibility calls, `slot0_noop` for native group-1 resolution. This does not claim a window was displayed.

## Build

`make all` builds the experiment. Flags: `FUSION_TRIGGER_PROBE=1` (default), `FUSION_OBSERVER=0` (default, avoids 259 unrelated JAL patches). To restore the previous mechanics without the experimental patch: `make FUSION_TRIGGER_PROBE=0 all` after `make clean` if necessary.

**Keep** the working `cards/6830/card.toml`, 3 GIM files and existing `effect.lua` unchanged. The old manually activatable group-3 effect remains functional; **do not activate it** during the diagnostic test.

## Suggested runtime sequence

1. Make a backup of the currently working PRX. Close PPSSPP fully. Deploy the new PRX.
2. Confirm startup includes `[TF1TRIG] group-1 no-op plans=1` (or more if other custom fusion scripts exist) and `[TF1TRIG] gate install=0 ...`. `install=1` means no eligible cards, NOT a successful installation.
3. Use Polimerizzazione to Fusion Summon custom 6830. Observe whether a native effect activation prompt appears **immediately after the summon**. Accept if offered: `slot0_noop` should increment but no cards should move from the effect.
4. Repeat with an original fusion (prefer Electrum), and a non-Fusion special summon as control. Test one more ordinary turn to check original effects.
5. Collect complete filtered logs:

```sh
grep -aE '\[TF1TRIG\]|\[TF1M\] duel (LOADED|unloaded)' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" > tf1_group1_probe.log
```

### Interpret results

- `custom_pass > 0`: custom ID reached the post-summon admission branch and passed the custom predicate. It does **not** prove the prompt exists.
- `slot2 > 0`: native group-1 feasibility callback was requested. If it returns 1 with event-code `0x08`, the path reached a much later stage.
- `slot0_noop > 0`: the native group-1 no-action resolution callback was invoked. Verify the timing and whether a native window was shown in PPSSPP.
- `custom_pass == 0` despite a successful custom Fusion: wrong branch/path, no script loaded, or patch not installed; inspect startup state.
- `install != 0`: **do not infer success**; report status and restore working PRX if malfunction occurs.

**Known limitations:** The hook is behavior-changing even though its registered resolution is a no-op. It is experimental and has *not* been tested on PPSSPP. It does not provide a general event object, does not check all Fusion methods, does not support multiple simultaneous custom triggers, and does not run the bounce. The PSPDEV build remains to be verified on the user's environment.
