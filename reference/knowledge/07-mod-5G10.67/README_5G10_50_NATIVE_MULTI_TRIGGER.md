# TF1Effects 5G10.50 — One native G1 registration, two native summon windows

**Status: HOST-VALIDATED EXPERIMENT; NOT YET TESTED IN PPSSPP.**

This is the smallest controlled extension of the 5G10.27 source that allows the **same ordinary custom Effect Monster (example Card ID 6834)** to use the two vanilla candidate selectors: Normal Summon (`event code 0x06`) and Special Summon (`0x08`). Both are routed through **one** `(card_id, G1)` registry entry with shared `slot2` (condition) and `slot0` (resolution). No independent event bus, no per-card hard-coded assembly bridge, and no new Lua event syntax.

## What was corrected

- In 5G10.27, preparing the same ID in `tf1_ntp` and `tf1_ftp` would allocate two G1 entries, which `tf1_registry_bind()` must reject as a duplicate. 5G10.50 coalesces the shared ID into the FTP-owned G1 entry and assigns `tf1_mtp_check` / `tf1_mtp_resolve`.
- In 5G10.27, the ordinary `kind="effect"` example included `on="monster_summoned"` but the *real Lua compiler* only accepted that key for `kind="fusion_effect"`. A host fixture that directly filled a `Tf1LuaNativeProgram` did not test actual parsing. With this **explicit opt-in experiment only**, the parser accepts the existing key for the one selected ordinary Effect Monster. All other kinds and IDs keep the old validation.
- Two pre-existing native comparison hooks are left at their original offsets (`0x1E684` Normal; `0x1FD74` Special). Native Breaker and Electrum comparisons are preserved. A shared callback checks `source_event` group 1 and code 6 or 8; it never calls Lua at candidate selection. If either hook fails installation, the shared callbacks fail closed.
- All new functionality is **default off**. No code changes to original game PRX, no new file-based `event` system.

## Run reproducible host tests (recommended before building)

From the extracted project root:

```bash
make test-multi-trigger ORIGINAL_DUEL_PRX=/path/to/unmodified/libduel_eng.prx
```

Without the optional PRX, the command runs two host tests: (1) C-level native bridge and actual G1 registry test; (2) **real Lua 5.4 manifest loader, existing callback pipeline, Normal and Special simulated native contexts, costs/target negative controls**. With the PRX, it also confirms its exact SHA-256 and 13 MIPS words at both original hook locations. This does **not** test PPSSPP execution.

You may also run legacy regressions:

```bash
make test-normal-trigger ORIGINAL_DUEL_PRX=/path/to/unmodified/libduel_eng.prx
make test-explicit-on
```

## Experimental PSP build — requires your PSPDEV/Docker installation

**Back up your current working `TF1Effects.prx`, PPSSPP saves, and any `cards/6834/` directory before running.** Do not replace the working build until you are ready to run an isolated test. No PSP compiled binary is supplied in this release.

Build as a **single shell command**, from the project root:

```bash
make probe FUSION_TRIGGER_PROBE=1 NATIVE_NORMAL_TRIGGER_PROBE=1 NATIVE_MULTI_TRIGGER_PROBE=1 NORMAL_PROBE_CARD_ID=6834 MULTI_PROBE_CARD_ID=6834 FUSION_AB_VARIANT=1 FUSION_OBSERVER=0 SUMMON_ROUTE_PROBE=0
```

This compiles `build/TF1Effects_UNIFIED_PROBE.prx` (provided PSPDEV/Docker is installed). Under PSPDEV `Makefile.psp`, both original producers and the shared broker are opt-in. Exactly 6834 must have a valid runtime Lua manifest; arbitrary cards cannot join via this diagnostic flag.

Install only after host checks and backups, by copying the resulting PRX under the installed name `TF1Effects.prx`. Copy the two files from `examples/5G10_50_6834/` into the plugin's `cards/6834/` folder and provide the usual GIM artwork for your custom card. Use 6834 only if it is unused in your local custom cards. Fully restart PPSSPP before testing; do not hot-swap the PRX.

## Proposed PPSSPP A/B checklist (NOT performed by this release)

1. Startup console: `[TF1MULTI] prepared=1 card=6834`, `[TF1TRIG] gate install=0`, `[TF1NORMAL] install=0`, `[TF1MULTI] both_installed=1`; registry G1 count must include exactly one entry for ID 6834.
2. Normal Summon 6834 from hand, verify **one** +1000 LP effect and native event code 6. It must not be manually activatable from the field.
3. Send 6834 to GY and revive it with Monster Reborn, verify **one** +1000 LP and event code 8. **This tests Special Summon in general, NOT proper Fusion Summon**.
4. Normal Summon Breaker (5655) and/or Hannibal (4750); their vanilla triggers must remain unchanged. Trigger Electrum (6639) if practical to confirm the second original branch remains intact.
5. Repeat duels after restarting and with two copies of 6834; look for duplicate executions, missing requests, crashes, and stale registry entries.
6. Collect `ppsspp-debug.log` and compare `[TF1MULTI] check6`, `check8`, `resolve6`, `resolve8`, `[TF1TRIG]`, and `[TF1NORMAL]`. **Counter changes alone do not prove successful LP modification**: observe actual UI/game state.

## Limitations

- `event code 0x08` is Special Summon, not a proof of Fusion/Ritual method. Revivals can reach it. The new broker only filters `0x06` / `0x08`; it intentionally does not expose `fusion_only`, `ritual_only`, or `self/other` as new public authoring concepts.
- The same Lua `resolve(ctx)` runs for either code. The test is about reliable native timing and **a single registry entry**, not yet multiple independent effect bodies per one card. The existing `condition(ctx,event)` may inspect `event.native_code`, but the current `resolve(ctx)` does not receive `event` as a separate argument.
- G1 slot1/slot3/slot4 remain unset. No target/cost mechanics are added. The plugin's native scheduler still governs feasibility, queueing, activation and resolution.
- Host tests can simulate callbacks and execute real Lua, but cannot prove the native producer reaches them in PPSSPP. No PSPDEV or PPSSPP runtime was available for this release.

## Rollback

Restore your backed-up `TF1Effects.prx` and card files. The entire experiment is also disabled by `NATIVE_MULTI_TRIGGER_PROBE=0 NATIVE_NORMAL_TRIGGER_PROBE=0` on a fresh build (the legacy Fusion probe remains independently controlled by `FUSION_TRIGGER_PROBE`). Do not keep stale PRX binaries between changes: use `make probe` for a fresh build.

**Original PRX integrity:** EU `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`; the game PRX is never modified or redistributed here.
