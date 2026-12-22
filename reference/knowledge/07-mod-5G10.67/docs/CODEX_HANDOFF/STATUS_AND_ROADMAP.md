# Project state, goals and completion roadmap

## Goal
Generalizable, author-friendly Lua engine in *Yu-Gi-Oh! GX Tag Force 1 EU* for adding new cards and overriding existing vanilla card effects, reusing the native engine's registries, trigger admission, effect queues, chains and selection. Target: original native events and correct physical card identity, meaningful authoring (`EVENT.*`, `observe`, `condition`, `resolve`) with one `card.toml` ID, no per-card native hack. PPSSPP Flatpak on Fedora, Docker-based PSPDEV build.

## Validated vs unvalidated at 5G10.67
| Mechanism | Evidence/status | Notes |
|---|---|---|
| External `cardh.gim`, `cardm.gim`, `thumbnail.gim` | Historically **PPSSPP-proven** (4V) | Existing texture pipeline, not central to current vanilla HERO batch. |
| Custom ID 6830, fusion/ritual tables, vanilla TOML overrides | Historically **PPSSPP-proven** for specific cases | Don't confuse original game ritual/fusion tables with Lua method provenance. |
| Native Normal Summon 0x06 | **PPSSPP-proven** older baseline | 5G10.56, includes self LP gain. |
| Native Flip Summon 0x07 | **PPSSPP-proven** older baseline | 5G10.56, includes Clayman +300. |
| Native Special Summon 0x08 | **PPSSPP-proven** older baseline | Premature Burial & Cyber Jar examples; generic Special not method-specific. |
| Native Standby Phase 0x02 | **PPSSPP observed** 5G10.61 | User directly observed LP automatically during Standby; not all 40 combos tested. |
| Native End Phase 0x05 | **Host-only** | 5G10.63 implementation, game admission not proven. |
| Attack declared 0x12 / Damage Step 0x14 / Battle destroyed 0x16 | **Host-only / original queue-site evidence** | 5G10.64; native event admission/semantic details need gameplay verification. |
| Normal `self|other|any` physical identity | 5G10.65 had a **runtime failure**; 5G10.66 patched, **informal user smoke-test** | 5G10.65 `other` installer -3 blocked broker; fixed relocated JAL and failure isolation. No 55-case full PPSSPP matrix. |
| Flip and Special `self|other|any` | **5G10.67 host-verified only** | Special observer hooks `0x200A0` one producer route, may not cover all Special methods. |
| Event methods Fusion / Ritual / revival / from Deck | **NOT IMPLEMENTED as reliable method classification** | Raw `[TF1SUM]` diagnostic only. Do not infer method from monster type. |
| 5G10.67 complete PSPDEV build and PPSSPP duel | **NOT DONE by assistant** | User has not yet supplied 5G10.67 results. |

## Active language contract
```lua
return effect {
    on = {EVENT.NORMAL_SUMMON, EVENT.FLIP_SUMMON, EVENT.SPECIAL_SUMMON},
    observe = {normal="self", flip="other", special="any"},
    condition = function(ctx, event)
        return event.card ~= nil
    end,
    resolve = function(ctx) ctx:gain_lp(100) end
}
```
- `on` is an OR of exact symbolic **native codes**; multiple triggers per card but one canonical G1 record.
- `observe` table keys `normal`, `flip`, `special` independent; omitted means self. String legacy `observe="other"` refers only to Normal.
- `event.card` and `ctx.self` are physically comparable userdata; same printed ID can be distinct physically. Other observers can watch either player.
- `kind`, `attribute`, `type`, `archetypes` in schema v2 TOML are symbolic; numeric card references only where needed. `card.toml` is the one source of ID.
- `EVENT.FUSION_SUMMON`, `EVENT.RITUAL_SUMMON` intentionally do **not** exist.

## Prioritized work plan
**P0 — confirm latest bridge in real game**
1. Build `make all` in user's actual Docker environment (PRX not precompiled here); fix any compile/link problems without turning unrelated flags off.
2. Install entire new release tree, restart PPSSPP. Confirm `[TF1MULTI] native_hooks_ready=1`, `[TF1OTHER] flip_install=0`, `special_install=0` if relevant; use `TEST_RAPIDI_PPSSPP_5G10_67.md` with only 3 distinct tests.
3. Diagnose `Special other` *per producing path*: revival, Deck, and later Fusion/Ritual; capture `[TF1OBS]` and `[TF1SUM]`; distinguish not seen/not enqueued/not admitted/not resolved.

**P1 — native reverse engineering, not guessed labels**
4. Trace origin and call graph of all code8 `0x49E40` queue producers, including who supplies the subject serial and event source. Document positive and negative examples for methods Fusion, Ritual, GY revival and from Deck.
5. Determine whether native summon-state exposes a robust origin tag, and at what lifecycle point it is valid (prepare/condition/resolve). If insufficient, prove method from distinct producer paths; preserve G1 semantics and original return/delay behavior.
6. Add new symbolic `summon_type` values only when evidence is solid, with native checks, host cases and PPSSPP proof; a Fusion Monster revived from graveyard MUST NOT count as Fusion Summon.

**P2 — native event families**
7. Confirm End Phase and battle code 0x12/0x14/0x16 in PPSSPP, including whether the subject is attacker, defender, destroyed monster or effect owner. Refuse to label poorly understood subject data as fact.
8. Consider `other` observer routes for additional native phases/actions only if original producer and event payload are proven. Preserve original effects.

**P3 — productization**
9. Minimize duplicated historical probes/flags *only after* a working regression and runtime baseline; avoid broad rewrites that lose known MIPS behavior.
10. Keep Codex CI host-only with native binary SHA checks; separately record PSPDEV and user PPSSPP evidence. Deliver ZIP with Makefile root, staged cards, test guide and no proprietary originals in public release.

## Test style and user preferences
The user prefers KISS, one `make all`, console logs (no overlay), symbolic DSL, little/no duplicated card metadata, and testing via a **small number of targeted PPSSPP actions** rather than 55 manual scenarios. Use automated host suites for the rest; ask for runtime logs when a test fails.
