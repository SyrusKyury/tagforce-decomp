# TF1Effects 5G10.50 — Native multi-event G1 broker: proof on host

**Date:** 10 November 2026. Target original: EU `libduel_eng.prx` (SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`). Baseline source: 5G10.27; new experiment is compile-time opt-in. **No PPSSPP runtime test and no PSP executable build in this environment.**

## Objective and findings

The previous 5G10.49 static analysis established two direct producer pathways for G1: Normal Summon event 6 (`0x1D910 → 0x1E890 → 0x49E40`) and Special Summon event 8 (`0x1F324 → 0x200A0 → 0x49E40`). The user wants a **generic way to attach custom effects to native timing windows** rather than ad hoc per-card triggers.

The 5G10.27 prototype could not independently solve multi-trigger-on-one-ID: `tf1_ntp` and `tf1_ftp` each inserted a G1 record, causing an exact ID/group duplicate and rejection in `tf1_registry_bind()`. More significantly, its ordinary Effect Monster Lua example was not actually accepted by the production Lua compiler, despite the old mocked host test constructing an eligible native plan.

**5G10.50 corrects both issues for ONE diagnostic card** without changing original MIPS comparator sites or the authoring syntax. Both producers can submit the same ID, while a single G1 entry binds `slot2=tf1_mtp_check` and `slot0=tf1_mtp_resolve`. Both callbacks inspect the **actual native `source_event`** for group1/code6 or8 and use the existing Lua worker pipeline. No separate dispatcher of synthetic events is introduced.

## Static checks and negative controls

- Verified original SHA-256 and **13 exact MIPS words** including two comparison sites and both calls to `0x49E40`.
- The existing assembly bridges compiled for the `mipsel-linux-gnu` target via Clang (PIC-related assembler warnings; this is **not** a PSPDEV-compiled PRX).
- Compile-time constraints prevent enabling the shared broker without both upstream selectors, require `FUSION_AB_VARIANT=1`, require `LUA_COST_V1=1`, and require the exact test IDs to agree.
- The native registry's actual `tf1_registry_bind()` returns `TF1_REGISTRY_OK` with **one G1 entry** for 6834 and no Group3 manual entry. Both callback addresses point to the shared broker.
- The callback rejects unknown Card ID, Group3 or other groups, event7, selected CardRef, or missing both-hook readiness. It performs no Lua action during candidate selection or when slot2 rejects a condition.
- The real Lua 5.4 manifest compiler successfully loads the ordinary `kind=effect` 6834 program with **existing** `on="monster_summoned"` under the explicit build option only. The dynamic `condition(ctx,event)` in the extended host fixture can validate both native code6 and code8, and the same Lua `resolve(ctx)` grants 1000 LP in each simulated case.
- Legacy `make test-normal-trigger` and `tests/test_5g10_6_explicit_on.py` passed with the new feature **off**, preserving baseline behavior in host fixtures.

## What is and is not proven

**Proven on host:** single group1 entry, callback selection by native code, correct Lua compile/runtime for an ordinary custom Effect Monster, no duplicate register error in that fixture, negative-condition behavior, and original MIPS signature compatibility. **Not proven in-game:** exact native invocation timing of both candidate selectors for 6834, correct visible LP changes, no duplicate trigger from queue/retry, native regressions, multi-duel stability, or proper Fusion/Ritual distinction. Host-fixture success cannot replace these PPSSPP experiments.

## Implementation layout

- `src/tf1_multi_trigger_probe.c`, `include/tf1_multi_trigger_probe.h`: shared G1 callback pair and opt-in eligibility.
- `src/tf1_registry.c`: deduplicate shared ID between FTP/Normal loops and select shared callbacks.
- `src/tf1_fusion_trigger_probe.c`: add exact ordinary custom ID only when multi probe enabled; the existing special native hook remains unchanged.
- `src/tf1_lua_engine.c`: accept existing `on` for the *single* opt-in ordinary monster in this diagnostic build; no new DSL syntax.
- `src/main.c`: order of broker/FTP/Normal preparation, both-hooks-ready gate, worker-console diagnostics and unload reset.
- `Makefile`, `Makefile.psp`: explicit options and host test command; default off.
- `tests/test_tf1_multi_trigger_probe.c`, `tests/test_5g10_50_multi_lua.c`, `tests/test_5g10_50_multi.py`: isolated C, real Lua, actual registry and native PRX checks.
- `examples/5G10_50_6834/*`: temporary card/manifest without artwork assets.

## Next pass/fail experiment

Use the explicit PSPDEV build shown in `README_5G10_50_NATIVE_MULTI_TRIGGER.md`, test **normal summon 6834 and revival 6834** in PPSSPP, collect startup and callback log counters, and verify one +1000 LP for each only after the correct native activation. A single negative run with no Normal trigger must be treated as failed runtime validation rather than generalized to a global event API. Once successful, replace the one-ID diagnostic with a per-event subscription table, *without* changing native queue/chain dispatch.
