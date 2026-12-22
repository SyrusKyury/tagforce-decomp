# Integration audit · TF1Effects 5G10.817 and US C port

## Baselines and confidence

US paths below are relative to [1a3c270](https://github.com/SyrusKyury/tagforce-decomp/tree/1a3c270e60c0268a7ae7d4e3fd0f3f3a49f5311f). EU paths refer to the 21 December 2026 TF1Effects source snapshot. It is an optional research reference. A contributor without it can work from the US source, public contracts and synthetic fixtures. Do not publish private materials or extract original assets into this repository.

The snapshot's docs/CODEX_HANDOFF/NATIVE_EVENT_COVERAGE.csv recount gives 622 producer sites. 100 complete, 470 partial, 10 unknown and 42 excluded. Zero confirmed missing sites does not establish full coverage. Its NATIVE_EVENT_CENSUS.md lists 124 Lua symbols, all partially reconciled. A producer, a subscription and a playable effect measure different things. Do not translate percentages or addresses across editions.

The host manifest bounds test passed for this snapshot. Allocation and target authentication runners stop in metadata preparation because research/effect_map_tf1_eu.csv is absent. The expected vendor/lua54 sources are also absent. Earlier scoped tests in the migration document apply only to 5G10.67. No US runtime parity is claimed.

## US source map

| Site | Static observation | Required proof before editing |
|---|---|---|
| U01 · src/BOOT/card_db.c, card_db_load | Binds localized text, index, properties, passwords, internal IDs and genre. Callers include libtitle/t_lang.c and t_update.c | Trace cold load and language reload. Measure borrowed table lifetime and verify old readers release it |
| U02 · card_index_from_id, card_prop, card_get_name, card_get_desc | The index lookup returns zero below 4000 and computes an offset otherwise. The visible lookup has no upper-bound check | Validate alias, byte length, table index and text offsets before lookup. Test a hole and both ends of each table |
| U03 · card_get_atk, card_get_def and their _q variants | Stored magnitude is scaled by ten. Raw 0x1FF has different ordinary and query results | Compare ordinary and unknown-stat display and duel paths. Reject 1801 instead of rounding |
| U04 · include/duel.h and src/libduel_eng/deck_setup.c | DuelCard.id has 13 bits. The duel list has 512 entries. duel_deck_build_uids, duel_card_take and duel_card_put cover distinct lifecycle steps | Follow two copies through movement, return, deck save and Tag rotation. Check reserved IDs and capacity separately |
| U05 · src/libduel_eng/card_desc.c, duel_card_desc | Four sorted tables selected by action. A kind 0x23 exception in branch 2 redirects to the main table. Descriptors contain cond, target, resolve, fn10 and fn14 | Record table, action, callback presence and observed return meaning. Preserve unknown handlers and exceptions |
| U06 · card_desc.c, duel_0884EC10 and duel_0884ECD4 | An early special case precedes descriptor resolution. The second function tests handler presence | Include the presence query, early return and original resolution in comparison. A resolve-only hook is insufficient |
| U07 · chain_resolve.c and ai_08832B54.c | Both call duel_0884EC10. Caller declarations use a previous-action pointer while the definition takes int. effects_088A1904.c also has an unprototyped declaration | Reconcile prototypes and actual uses before adding a callback. Test CPU evaluation for unintended writes. Never paper over a mismatch with a cast |
| U08 · field_stats.c, effect_scan.c and req_effect.c | Derived stats, source-linked cleanup and queued writes cross separate functions | Observe base value, final value, source movement, suppression and expiry. Prove exactly one contribution before adding another evaluator |
| U09 · duel_event.c, duel_ev_flush and duel_ev_set | A pending presentation record can be flushed for display | Find the authoritative mutation separately. Suppressed presentation must never suppress a gameplay trigger |
| U10 · src/libduel_mgr/dmgr_main.c, dmgr_host_cb | Manager and draw consumers share dispatch. A query for an answer does not identify the writer | Complete [H1–H6](DUEL-HOST-INTERFACE.md). Follow one decision from request through accepted answer |

## Reuse decisions

REUSE means preserve a contract or fixture after provenance review. ADAPT retains semantics behind a US implementation. REPLACE delegates to a verified existing service. IMPLEMENT identifies a missing integration contract. None of these labels certifies source compatibility.

| EU reference or gap | Decision | US destination and negative test |
|---|---|---|
| tests/test_5g10_68_manifest_bounds.py | REUSE | W04 malformed byte, NUL, line and name cases. Keep valid neighbors |
| src/tf1_card_manifest.c, tf1_manifest_scan_once | ADAPT | U01. Use a staged reload in one tree. Avoid permanent startup-only failure state |
| src/tf1_dynamic_cards.c and tf1_card_db_overlay.c, tf1_db_overlay_build_many | ADAPT | U01–U04. Recalculate US lengths and indices. Reject duplicate or occupied aliases before publication |
| EU table installation and PSP hooks | REPLACE | U01. Use the source-level load boundary. No executable patches or fixed addresses |
| include/tf1_lua_native.h, Tf1LuaRuntimeSnapshot and Tf1LuaRuntimeReply | REUSE | W06. Preserve immutable inputs, explicit selection intent, ordered operations and condition result. Reject an answer for a different revision |
| src/tf1_lua_engine.c, load_card_protected and runtime_evaluate_protected | ADAPT | W06. Preserve protected calls and error isolation. Test allocation failure, invalid return and next valid script |
| tf1_lua_runtime_request and worker mailbox | ADAPT | W06. Preserve one VM owner. Benchmark bounded synchronous execution against queued delivery. Never block rendering on storage |
| tf1_lua_native_accept_target and tf1_lua_native_select_target | ADAPT | U05–U07. Recheck candidate identity and legality. A cost selection cannot satisfy a target |
| tf1_lua_native_check_cost and tf1_lua_native_prepare_cost | ADAPT | U07. Separate query and payment. Repeat the query without changing LP |
| tf1_lua_native_check_trigger and tf1_lua_native_resolve | ADAPT | U05–U09. Verify event and step semantics. Never invoke the original after a partial failure |
| tf1_normal_observe.c and scoped summon tests | REUSE | W09. Recreate self, other and any cases including two copies. Verify each event producer independently |
| tf1_relations.c native offsets | REPLACE | U08. Locate source ownership and cleanup in C. Reuse of a slot must not revive an expired link |
| Event reconciliation and per-binding evidence | IMPLEMENT | W01/W09. Link one EU hypothesis to one reached US source, consumer and negative control |
| Stable aliases, persisted generation and restore checks | IMPLEMENT | W03/W04/W13. Reorder folders and reload without changing deck identity |
| CPU hints and media fallback | IMPLEMENT | W10/W11. Prove unchanged legal choices, masked information and neutral RNG on decode failure |

## First experiment

Observe U01–U03 with no writes, then capture U04 and U10 in a supported duel. Keep hashes, input recipe and seed local. Compare a control against observation enabled. After W02 and W04 gates, change only an existing representable ATK in a synthetic fixture. Reject an unrepresentable value. Repeat with a language reload. A failed comparison narrows the next investigation to the earliest divergence. Record the reader and field involved. Never turn an unvisited branch into a pass.
