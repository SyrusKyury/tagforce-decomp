# TF1 — Master contribution inventory

Data: 14 dicembre 2026. Target: TF1 EU ULES-00600; catalogo Tag Force Decomp.

## Decisione di perimetro

Questo è l'inventario privato delle conoscenze da trasferire, non una release e non una lista di funzioni già decompilate. I record strutturali, i riferimenti qualificati e quelli inferiti sono deliberatamente separati. Ogni affermazione semantica da esportare dovrà riportare provenienza, revisione, tipo di prova, eventuale controesempio e limiti. Le informazioni del progetto di modding entrano solo quando documentano un contratto nativo o un metodo di verifica.

## Conteggi verificati

- 2469 ingressi di funzione nel master: 2.444 in libduel_eng, 22 in BOOT, uno ciascuno in libdeck, libpassword e libselect_card.
- 2.234 associazioni strutturali native di libduel_eng (2.014 dal crosswalk callback/eventi + 220 enumeratori aggiuntivi). 71 riferimenti qualificati ulteriori; 139 candidati con modulo inferito, da verificare prima di esportarli.
- 2.551 righe dei registri principali/secondari confrontate byte per byte con il PRX: zero mismatch; 5.172 puntatori non nulli con rilocazione R_MIPS_32 verificata.
- 364 righe del Candidate Enumerator Registry, 220 callback distinte, 364 relocation R_MIPS_32; ID speciale 0xFFFE non trattato automaticamente come carta normale.
- 622 siti del censimento; 182 destinazioni e 278 funzioni contenitrici, 602 siti in codice e 20 riferimenti dati. Stato di sito, non di intera funzione.
- 104 righe del catalogo comandi storico e 123 simboli di sottoscrizione Lua (non necessariamente codici nativi distinti).
- 14.479 JAL e 241 J con R_MIPS_26 estratti dalla .rel.text del PRX; 1.401 destinazioni JAL distinte. Non sono un call graph completo, non dimostrano semantica.
- 37 archivi aperti, 7071 file elencati, 1426 sorgenti testuali unici dopo deduplicazione SHA-256 nel perimetro scelto.
- 296 documenti, 501 sorgenti di test/fixture, 188 file di replay MIPS nel progetto attuale, 3145 artefatti di evidenza storica in build/evidence, 147 dichiarazioni di tipi indicizzate (non tutte strutture native), 32 inventari JSON ABI/audit.

## Lista di tutto il materiale previsto

### 01. Native module provenance and coordinate system

**Contenuto:** original binary fingerprint, PRX/ELF segments, relocation, runtime bases, MIPS delay slots, import/export NIDs, entrypoints/secondary entries.

**Fonti:** docs/CODEX_HANDOFF/BINARY_PROVENANCE.md; docs/CODEX_HANDOFF/NATIVE_RE_MAP.md; scripts/codex/inventory_psp_exports.py.

**Trattamento:** include metadata; keep binaries, exact disassembly, dumps and generated game code local.

### 02. Primary effect registry

**Contenuto:** four groups; 1610 rows; five callback slots; lookup by Card ID and group; dispatch wrappers; null callbacks; feasibility and lifecycle.

**Fonti:** docs/TF1_EFFECT_ABI.md; include/tf1_effect.h; include/constants.h; research/primary_binary_audit.json; research/registration_records_tf1_eu.csv.

**Trattamento:** structural proven; verify individual semantics.

### 03. Secondary effects

**Contenuto:** eight groups, 941 rows; handler ABI and secondary context; group-specific dispatch; shared CPU/rule handlers.

**Fonti:** docs/TF1_SECONDARY_REGISTRY.md; research/secondary_context_abi.json; research/secondary_binary_audit.json.

**Trattamento:** structural proven; characterize each handler.

### 04. Candidate enumerator registry

**Contenuto:** 364 eight-byte entries; 220 distinct callbacks; lookup, reset, delta count, insertion, list building; special ID 0xFFFE.

**Fonti:** docs/TF1_EFFECT_ABI.md; docs/CODEX_HANDOFF/NATIVE_G1_CONDITION_QUERIES.md; include/tf1_candidate_registry.h; src/tf1_candidate_registry.c.

**Trattamento:** static mapping; role of special ID to verify.

### 05. EffectContext and operand lifecycle

**Contenuto:** 24-byte context and 4-byte lookup prefix; flags, event code, group, counts, inline operand and overflow; callback signatures, return semantics, serial.

**Fonti:** include/tf1_effect.h; docs/TF1_EFFECT_ABI.md; docs/CODEX_HANDOFF/NATIVE_CONSTRUCTOR_AND_PROTOCOL.md; docs/CODEX_HANDOFF/NATIVE_SELECTION_OPERANDS_AND_FIFO.md.

**Trattamento:** separate native fields from adapter-only structs.

### 06. Events and subscription model

**Contenuto:** 622 native sites, target/containing function, direct/indirect producers, consumers, group and code; 123 Lua subscription labels; native vs synthetic wire codes.

**Fonti:** docs/CODEX_HANDOFF/NATIVE_EVENT_CENSUS.md; docs/CODEX_HANDOFF/NATIVE_EVENT_COVERAGE.csv; docs/CODEX_HANDOFF/NATIVE_EVENT_REQUEST_AUDIT.md; docs/CODEX_HANDOFF/EFFECT_SYSTEM_COVERAGE.md; docs/CODEX_HANDOFF/LEGACY_EVENT_CROSSCHECK.md.

**Trattamento:** site evidence distinct from function evidence; preserve partial/unknown/excluded.

### 07. Native command protocol and queues

**Contenuto:** historical normalized 104 command rows, handler, producer, arguments, synchronization, FIFO, admission/commit, deferred storage, replay, alternate delivery, source cleanup.

**Fonti:** docs/CODEX_HANDOFF/NATIVE_DEFERRED_COMMAND_STORAGE.md; docs/CODEX_HANDOFF/NATIVE_COMMAND_QUEUE_LIFECYCLE.md; docs/CODEX_HANDOFF/NATIVE_ALTERNATE_ACTION_DELIVERY.md; historical TF1_COMMAND_CATALOG_NORMALIZED.csv.

**Trattamento:** historical catalog must be reconciled with current audits; no blanket semantic proof.

### 08. Chain and effect resolution

**Contenuto:** previous context, negation, prepare/resolve stages, continuation, active context promotion, G1 queue, command replay, stage7, action39, cleanup and completion barriers.

**Fonti:** docs/TF1_CHAIN_API.md; docs/TF1_RESOLUTION_API.md; docs/CODEX_HANDOFF/NATIVE_G1_QUEUE_LIFETIME.md; docs/CODEX_HANDOFF/NATIVE_RESOLVER_CONTINUATIONS.md; docs/CODEX_HANDOFF/NATIVE_DEFERRED_RESOLVER_PROTOCOL.md; docs/CODEX_HANDOFF/NATIVE_RESOLVER_COMMAND_REPLAY.md; docs/CODEX_HANDOFF/NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md; docs/CODEX_HANDOFF/NATIVE_FRAME_RELEASE_AND_ACTION39.md.

**Trattamento:** native flow plus replay fixtures; no universal live proof.

### 09. Card identity and zones

**Contenuto:** CardRef, serial, physical key, coordinate, duplicate Card IDs, field stride, off-field descriptors, hand/deck/grave/banished/fusion deck layout, revalidation.

**Fonti:** include/constants.h; include/tf1_effect.h; docs/CODEX_HANDOFF/NATIVE_SERIAL_NORMALIZATION.md; docs/CODEX_HANDOFF/NATIVE_STATE_QUERY_HELPERS.md; docs/CODEX_HANDOFF/LUA_TARGET_AUTHENTICATION.md.

**Trattamento:** distinguish ID vs physical instance; preserve movement and reset limits.

### 10. Selection system

**Contenuto:** field/action vs modal selector, modes, player/position, target filters, list generation, costs, selection of off-field cards, selected operands, overflow, order and revalidation.

**Fonti:** docs/TF1_SELECTION_EXTENSIONS_API.md; research/dependent_selection_abi.json; research/selection_extensions_abi.json; docs/CODEX_HANDOFF/NATIVE_SELECTION_OPERANDS_AND_FIFO.md; docs/CODEX_HANDOFF/OFFFIELD_LUA_SELECTION.md; docs/CODEX_HANDOFF/BANISHED_SELECTION_LUA.md.

**Trattamento:** preserve distinction between selection frameworks and custom adapter modes.

### 11. Costs and legality

**Contenuto:** discard, tribute/release, LP payment, hand to grave, conditions, feasibility, source classification, target eligibility, cost vs effect distinction.

**Fonti:** research/deck_cost_hidden_abi.json; docs/TF1_FOUR_PHASE_SPELL_API.md; include/constants.h; docs/CODEX_HANDOFF/NATIVE_G1_CONDITION_QUERIES.md.

**Trattamento:** record costs and gates independently.

### 12. Summon procedures

**Contenuto:** normal/set, flip, special, attempts, origins, self/other, tribute, fusion/ritual recipes, extra deck, legality and capacity, revival, ignore conditions, face-up/down.

**Fonti:** docs/CODEX_HANDOFF/NATIVE_SUMMON_ORIGIN_AUDIT.md; docs/CODEX_HANDOFF/NATIVE_SPECIAL_QUEUE_AUDIT.md; docs/CODEX_HANDOFF/NATIVE_PHASED_BANISHED_PROCEDURE.md; docs/CODEX_HANDOFF/NATIVE_PENDING_MOVEMENT.md; docs/CODEX_HANDOFF/LUA_SELECTED_SPECIAL_FACEUP.md; docs/CODEX_HANDOFF/LUA_SELECTED_SPECIAL_FACEDOWN.md; include/tf1_native_recipes.h.

**Trattamento:** generic special is not proof of Fusion/Ritual origin.

### 13. Deck and draw

**Contenuto:** draw admission and prepare, active selector, native source gates, natural frame loop, stage7 and completion; deck to hand, search, shuffle and ordering; deck/hand counts.

**Fonti:** docs/CODEX_HANDOFF/NATIVE_DRAW_ADMISSION_AND_PREPARE.md; docs/CODEX_HANDOFF/NATIVE_DRAW_COMPLETE_FRAME_CYCLE.md; docs/CODEX_HANDOFF/NATIVE_DRAW_NATIVE_DEPENDENCIES.md; docs/CODEX_HANDOFF/NATIVE_DRAW_NATURAL_HANDOFF.md; docs/CODEX_HANDOFF/NATIVE_DECK_SHUFFLE_CONSUMER.md; docs/CODEX_HANDOFF/NATIVE_TO_HAND_PATHS.md.

**Trattamento:** native replays and controlled dependencies.

### 14. Movement and off-field operations

**Contenuto:** destroy, banish, return hand/deck, send GY, hand discard/exchange, deck shuffle, face-down banish, release, set, reveal, location cleanup, simultaneous movement.

**Fonti:** docs/CODEX_HANDOFF/NATIVE_PENDING_MOVEMENT.md; docs/CODEX_HANDOFF/NATIVE_POST_MOVE_G1_AND_FIFO.md; docs/CODEX_HANDOFF/NATIVE_CLEANUP_RECORD_WALKERS.md; docs/CODEX_HANDOFF/NATIVE_TO_HAND_PATHS.md; research/native_hand_exchange_review.md.

**Trattamento:** separate requests, accepted movement, committed writes and presentation.

### 15. Battle and attack

**Contenuto:** attack declaration, damage step, target/attacker, battle flags, damage, damage prevention, destruction, attack count and restrictions, additional attacks and history.

**Fonti:** docs/CODEX_HANDOFF/NATIVE_ATTACK_PRODUCERS.md; docs/TF1_DAMAGE_API.md; research/advanced_battle_templates.json; research/effect_damage_abi.json; historical post_rev6_reports.

**Trattamento:** preserve conditions and exceptions, not just wrapper names.

### 16. Life points and damage

**Contenuto:** player state, LP gain/loss, damage router, interception, direct effects, battle damage, prevention and replacement.

**Fonti:** include/constants.h; docs/TF1_DAMAGE_API.md; research/effect_damage_abi.json; historical TF1_REPLACEMENT_PREVENTION_RULE_GATES_V3.md.

**Trattamento:** runtime evidence is revision-specific.

### 17. Counters, position, flags and turn state

**Contenuto:** counter channels and local counters, CMD3B/CMD3C, End Phase thresholds, face-up/down, position, changes and command gating, phase, standby, main, end.

**Fonti:** docs/CODEX_HANDOFF/POSITION_COUNTER_LUA.md; docs/CODEX_HANDOFF/NATIVE_EVENT_REQUEST_AUDIT.md; docs/TF1_POSITION_API.md; research/field_face_state_abi.json; research/turn_procedures_abi.json.

**Trattamento:** do not infer count semantics from field mutation alone.

### 18. Continuous effects and runtime records

**Contenuto:** RuntimeEffectRecord/EffectKey, attach, lifecycle, source-bound lifetime, relations, equip, retarget, continuous aura, cleanup and exact removal.

**Fonti:** docs/TF1_RELATIONS_API.md; research/source_bound_record_abi.json; research/relation_retarget_abi.json; historical TF1_RELATION_EQUIP_ARCHITECTURE_V2.md.

**Trattamento:** native structures vs custom policy models.

### 19. Stats and restrictions

**Contenuto:** base/effective ATK/DEF, additive layers, formulas, temporary and continuous transforms, immunity, targeting/negation, attack restrictions, control, monster rules.

**Fonti:** docs/TF1_STATS_API.md; docs/TF1_STAT_FORMULA_API.md; docs/CODEX_HANDOFF/NATIVE_STAT_OUTPUT.md; docs/CODEX_HANDOFF/NATIVE_6550_BONUS_READER.md; research/restrictions_turn_abi.json; research/monster_rules_abi.json; research/additive_stats_abi.json; research/control_abi.json; historical TF1_R628_R630_FULL_SPELL_TRAP_IMMUNITY_PROGRESS.md.

**Trattamento:** historical policy proposals must not be presented as native implementation.

### 20. Card-specific semantics and shared callbacks

**Contenuto:** mapping card IDs, group, callback slots, role clusters, resolution families, negative comparisons; catalog of cards with multiple groups.

**Fonti:** research/all_card_registration_inventory.json; research/effect_map_tf1_eu.csv; research/existing_spell_inventory.csv; coverage/native_registration_review.csv; coverage/native_card_catalog.csv; docs/CODEX_HANDOFF/NATIVE_SAKURETSU_CALLBACKS.md.

**Trattamento:** association only for unmapped effect behavior; select minimal representative examples.

### 21. Card database / BOOT

**Contenuto:** CARD_Prop, IntID, Pass, names/descriptions/indices, ID vs internal index, card properties getters, overlay and limits, dynamic expansion, locale.

**Fonti:** docs/NEW_CARD_LOCALE_MILESTONE4C.md; docs/MILESTONE4G_BOUNDED_CARDINFO_ARENA.md; docs/MILESTONE4J_CARD_LIMIT_AND_IMAGE_AUDIT.md; include/tf1_card_db_overlay.h; tools/audit_db_overlay_source.py.

**Trattamento:** export native data layouts and getters, not game-owned database bytes.

### 22. Deck editor, rental, ownership and password

**Contenuto:** deck enumeration and count limits, rental indices and persistence, ownership guard, password animation and NID paths, libdeck/libpassword/libselect_card.

**Fonti:** docs/DECK_EDITOR_DIAG_MILESTONE4D.md; docs/MILESTONE4E_NATIVE_EDITOR_AUDIT.md; docs/MILESTONE4F_NATIVE_OWNERSHIP_GUARD.md; docs/MILESTONE4H_RENTAL_STATE.md; docs/MILESTONE4I_RENTAL_INDEX.md; docs/PASSWORD_LAB_MILESTONE3.md.

**Trattamento:** selected module refs; more cross-module work remains.

### 23. Graphics and assets

**Contenuto:** card image H/M accessors, thumbnail atlas, external graphics, decode and aliasing, GIM metadata, card art workflow.

**Fonti:** docs/IMAGE_PROBE_MILESTONE2.md; docs/GRAPHICS_EXTERNAL_MILESTONE.md; docs/CUSTOM_CARD_ARTWORK_CONTRACT.md; docs/STORICO/CARTE_E_GRAFICA.md; include/tf1_graphics_native.h; tools/thumbnail_gim.py.

**Trattamento:** only layout/format research and original tools; no art/assets; wider EHP/EHF/YDC/ISO corpus not recovered in full.

### 24. PSP loader and cross-module calls

**Contenuto:** bootstrap, module lifetime, high allocation, relocations, hooks, runtime import bridges, stack/cache invalidation, module discovery.

**Fonti:** historical TF1_CROSS_PRX_PLUGIN_BRIDGE_RUNTIME_PROVEN_HANDOFF.md; docs/CODEX_HANDOFF/BINARY_PROVENANCE.md; include/tf1_module.h; scripts/codex/inventory_psp_exports.py.

**Trattamento:** share insights and reproducer methodology, not private patch binaries.

### 25. Replay and validation infrastructure

**Contenuto:** original MIPS fixture construction, memory setup, leaf stubs, side effects, assertions, replay and static audits; differential testing adaptation; PASS/FAIL/SKIP and dependency provenance.

**Fonti:** tests/; scripts/codex/run_checks.sh; scripts/codex/psp_objdump_readonly.sh; docs/CODEX_HANDOFF/TESTING.md; build/evidence/.

**Trattamento:** no re-run this session; log evidence belongs to original revisions.

### 26. Research provenance and unresolved evidence

**Contenuto:** complete handoff sequence REV2–REV7/R624, R627 master, R628–R630, October compendium, December ledger, obsolete proposals and counterexamples.

**Fonti:** TF1_CODEX_HANDOFF_COMPLETE_2026-10-11.zip; historical nested archives; docs/CODEX_HANDOFF/CODEX_PROGRESS.md; docs/CODEX_HANDOFF/KNOWN_BUGS_AND_GUARDS.md; docs/STORICO/.

**Trattamento:** retain negative findings and historical correction chain.

### 27. Modding adapters and examples

**Contenuto:** C/Lua bridge, four-phase abstraction, custom card TOML, dynamic PRX, API coverage, demonstration cards and test harness.

**Fonti:** src/; include/; examples/; docs/TF1_API.md; docs/TF1_FOUR_PHASE_SPELL_API.md; docs/CODEX_HANDOFF/MULTI_EFFECT_AUTHORING.md.

**Trattamento:** include only where they expose native contracts; do not merge plugin architecture into decomp.

### 28. External historical formats backlog

**Contenuto:** EHP archive roundtrip, GIM swizzle/DXT, EHF animation, YDC deck formats, banlist YGL, DLC, ISO/LBA and related editors.

**Fonti:** old project archives referenced in conversation; not fully accessible in this corpus.

**Trattamento:** pending retrieval and verification; explicitly not counted in numerical coverage.

## File del pacchetto

- `00_summary.json`: metriche e controlli.
- `01_master_function_inventory.csv`: elenco unico, funzione per funzione, con categorie e riferimenti.
- `02_native_address_references.csv`: occorrenze degli indirizzi (anche letterali non qualificati, da NON considerare funzioni).
- `03_candidate_enumerator_registry.csv`: registro estratto.
- `04_source_file_manifest.csv`, `05_documents_and_sections.csv`, `08_archive_inventory.csv`: inventario archivistico e documentale, con provenienza e deduplicazione.
- `06_test_inventory.csv`, `15_build_evidence_inventory.csv`: test, fixture e prove già archiviate; non rieseguiti.
- `07_structure_inventory.csv`, `14_structured_abi_inventory.csv`: dichiarazioni e schede ABI, distinguere tipi nativi dai tipi del plugin.
- `09_function_crosswalk.csv`, `10_event_site_crosswalk.csv`, `11_callback_registrations.csv`: crosswalk precedente verificato sulle tabelle CSV dello snapshot corrente.
- `12_historical_command_catalog.csv`, `13_lua_subscription_inventory.csv`: protocolli e interfaccia eventi.
- `16_original_module_provenance.csv`: hash e metadati dei 22 moduli originali, non i moduli stessi.
- `17_topic_inventory.csv`: perimetro di estrazione, argomenti, fonti e trattamento.
- `18_direct_relocated_control_transfers.csv`: mappa dei trasferimenti diretti rilocati; i target non ancora confermati non vengono promossi a funzioni note.
- `19_function_evidence_links.csv`: collegamenti tra funzioni, fonti, righe e singole associazioni.
- `tables__*`: ledger e inventari strutturati prodotti dal progetto corrente, conservati come riferimento privato.

## Limiti e gate prima della pubblicazione

- Sono stati aperti roba.zip e l'handoff completo di ottobre, con gli archivi storici annidati; il mega-archivio TF1_EXHAUSTIVE_KNOWLEDGE_ARCHIVE_2026-08-29.zip e TF1_RE_ARCHIVE_REV4.zip non sono accessibili integralmente. Le ricerche più vecchie sui formati risorse restano da recuperare.
- I riferimenti testuali comprendono numeri ambigui e offset interni. I 139 candidati inferiti vanno verificati; neppure un indirizzo qualificato prova il significato della funzione. Il catalogo degli indirizzi assoluti e degli altri moduli è parziale. Le dipendenze indirette JALR e le branch link non sono incluse nel nuovo inventario dei trasferimenti diretti.
- I file build/evidence sono censiti; le intestazioni di piccoli JSON sono indicizzate, non tutti i report sono stati semanticamente rivalidati. I test originali non sono stati rieseguiti.
- Non usare le vecchie colonne seen_done_registry per dedurre disponibilità live. Controllare claim, PR e catalogo attuale prima di iniziare. Non è stato aperto alcun claim/PR.
- Nessun binario, asset originale, codice generato o dump/disassembly è incluso nel pacchetto. Il pacchetto stesso è per revisione privata: prima di pubblicare, verificare licenze, rimuovere dati/nomi non necessari e tradurre in inglese. Non pubblicare i materiali originali del gioco.

## Fonti esterne

- https://github.com/sladjandroo/tagforce-decomp/blob/main/data/functions_index.json (blob SHA 2fc6fd96499f26e013111b6567e15e6441432cd7).
- https://github.com/sladjandroo/tagforce-decomp/blob/main/data/names.json
- https://sladjandroo.github.io/tagforce-decomp/agents.md
- Provenienza locale: vedi 04_source_file_manifest.csv e 08_archive_inventory.csv.
