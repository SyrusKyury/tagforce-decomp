# Topic navigation

Each link points to a substantive source in this archive. Start with the study guide
and consult the original source rather than relying on a filename alone.

| Topic | Main source |
|---|---|
| EHP, GIM, card and other file formats | [formats](10-current-fork/docs/formats.md) |
| Historical data layouts and full Phase 1/2 study | [Phase 1/2 revision 1.1](02-revision-deltas/TF1_PHASE1_PHASE2_COMPLETE_SPEC_REV1_1.md) |
| Card database fields, exact bit dictionaries and genre | [Card database](10-current-fork/docs/duel-engine/CARD-DATABASE.md) |
| Extensible content and card package | [TOML technical spec](08-mod-2026-12-21/docs/CARD_TOML_TECHNICAL_SPEC_5A.md), [current package contract](10-current-fork/docs/duel-engine/CONTENT-PACKAGE-SPECIFICATION.md) |
| Art handling and data independence | [Artwork contract](08-mod-2026-12-21/docs/CUSTOM_CARD_ARTWORK_CONTRACT.md) |
| Eligibility, costs, selection, resolution | [Effect ABI](08-mod-2026-12-21/docs/TF1_EFFECT_ABI.md), [Resolution API](08-mod-2026-12-21/docs/TF1_RESOLUTION_API.md) |
| Native layouts and function evidence | [Function library](03-function-library/README.md) |
| Registry and candidate enumeration | [Registry census](02-revision-deltas/TF1_Registry_Census_2026-11-08/TF1_Registry_Census_2026-11-08/TF1_Registry_Census_Report_2026-11-08.md), [inventory](04-inventory/MASTER_LIST.md) |
| AI and secondary policies | [Secondary registry](08-mod-2026-12-21/docs/TF1_SECONDARY_REGISTRY.md), [AI modules](10-current-fork/duel/ai/) |
| Native event census and raw namespaces | [Native census](08-mod-2026-12-21/docs/CODEX_HANDOFF/NATIVE_EVENT_CENSUS.md), [event matrix](08-mod-2026-12-21/docs/CODEX_HANDOFF/NATIVE_EVENT_COVERAGE.csv), [command crosswalk](03-function-library/command_namespace_crosswalk.csv) |
| Movement and off-field selection | [Phase 6](02-revision-deltas/TF1_PHASE6_OPERATION_RULE_ENGINE_BUNDLE/PHASE6_OPERATION_RULE_ENGINE_SPEC.md), [Off-field selection](08-mod-2026-12-21/docs/CODEX_HANDOFF/OFFFIELD_LUA_SELECTION.md) |
| Proper summon, selection and revival | [Summon origin audit](08-mod-2026-12-21/docs/CODEX_HANDOFF/NATIVE_SUMMON_ORIGIN_AUDIT.md), [current summon modules](10-current-fork/duel/core/summon/) |
| Chain, timing and resolver | [Chain API](08-mod-2026-12-21/docs/TF1_CHAIN_API.md), [Deferred resolver](08-mod-2026-12-21/docs/CODEX_HANDOFF/NATIVE_DEFERRED_RESOLVER_PROTOCOL.md) |
| Stats, protection, effect keys | [Stats API](08-mod-2026-12-21/docs/TF1_STATS_API.md), [EffectKey architecture](02-revision-deltas/TF1_EFFECTKEY_MODIFIER_ARCHITECTURE_R4_4.md) |
| Equip, Union, relations | [Relation architecture](02-revision-deltas/TF1_RELATION_EQUIP_ARCHITECTURE_V2.md) |
| Immunity and negative results | [R6.28–30](02-revision-deltas/TF1_R628_R630_FULL_SPELL_TRAP_IMMUNITY_PROGRESS.md), [R6.33 manifest](02-revision-deltas/TF1_R633_FIX_NATIVE_CALLER_RA_IMMUNITY_SPLIT_PROBE.prx.json) |
| Battle attack and damage | [Phase 7](02-revision-deltas/TF1_PHASE7_STATIC_CLOSURE_AND_RUNTIME_PLAN_BUNDLE/PHASE7_BATTLE_ENGINE_STATIC_CLOSURE.md), [deferred experiments](02-revision-deltas/TF1_PHASE7_STATIC_CLOSURE_AND_RUNTIME_PLAN_BUNDLE/ALL_DEFERRED_RUNTIME_EXPERIMENTS.md) |
| Lua API breadth and known gaps | [Coverage](08-mod-2026-12-21/docs/CODEX_HANDOFF/EFFECT_SYSTEM_COVERAGE.md), [current API](10-current-fork/docs/duel-engine/LUA-API-SPECIFICATION.md) |
| Native replay methodology and guardrails | [Historical testing](08-mod-2026-12-21/docs/CODEX_HANDOFF/TESTING.md), [current tests](10-current-fork/docs/duel-engine/TESTING-STANDARD.md) |
| C/WASM/host integration and migration | [WASM architecture](10-current-fork/docs/duel-engine/WASM-ARCHITECTURE.md), [migration](10-current-fork/docs/duel-engine/MIGRATION-STRATEGY.md) |
| Safe memory, diagnostic logging and failure handling | [Memory](10-current-fork/docs/duel-engine/MEMORY-MANAGEMENT.md), [Logging and host](10-current-fork/docs/duel-engine/LOGGING-AND-HOST.md) |
| Work packages and completed evidence | [Backlog](10-current-fork/docs/duel-engine/BACKLOG.csv), [subtasks](10-current-fork/docs/duel-engine/SUBTASKS.csv), [handoffs](10-current-fork/docs/duel-engine/reports/) |

## Machine-readable retrieval

The source manifest is a complete provenance map. The original CSV/JSONL indexes
provide deeper joins by native function ID, source coordinates, registrations and
event sites. A function, card, event or command search can therefore start from
the structured KB and end at a concrete historical source or test.
