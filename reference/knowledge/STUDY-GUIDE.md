# Study guide: from unfamiliar contributor to research competence

## 1. Orientation: separate the three projects

| Layer | What it is | What it does not prove |
|---|---|---|
| Historical EU research | PSP TF1 EU ULES-00600, ordered native registration tables, dataflow, static ABI, live probes, TF1Effects instrumentation | US symbol equivalence, all possible game behaviors, or complete decompilation |
| Contribution/library work | Stable upstream IDs mapped to EU offsets and source evidence; selected differential C++ comparisons | Native runtime coverage merely from a name, a matched offset, or a status label |
| Current fork | US-oriented portable C17 modules and WASM integration, contracts and synthetic tests; incremental provider approach | That a new module is actually authoritative in every original call path |

The EU module fingerprint is
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
The fork snapshot is pinned in [SNAPSHOT.json](SNAPSHOT.json). Never transplant EU
numeric offsets to US merely because function roles look similar. For original
runtime verification, contributors must provide their own lawful local game data.

## 2. A staged study curriculum

Read the master synthesis in
[01-historical-master/TF1_MASTER_KNOWLEDGE_BASE_COMPLETE_FROM_BEGINNING_TO_R627.txt](01-historical-master/TF1_MASTER_KNOWLEDGE_BASE_COMPLETE_FROM_BEGINNING_TO_R627.txt)
first. Its first 1,850 lines are the consolidated overview; later appendices supply
historical detail and contradictions. Study each stage until you can explain the
exercise without relying on chat history.

| Stage | Required reading | Demonstration of understanding |
|---|---|---|
| A: database | Master §§4–8, Phase 1/2 revision 1.1, [CARD-DATABASE](10-current-fork/docs/duel-engine/CARD-DATABASE.md), [formats](10-current-fork/docs/formats.md) | Decode synthetic property words, resolve an external ID to an internal row, validate text offsets and explain unknown/raw bits |
| B: identity & layout | Master §§14–18, [reviewed layouts](03-function-library/native_layouts_reviewed.json), [field ledger](10-current-fork/docs/duel/baseline/field-ledger.md) | Explain why two copies with the same definition ID must remain distinct and why a stale field reference cannot be reused |
| C: dispatch | Master §§9–13, [effect ABI](08-mod-2026-12-21/docs/TF1_EFFECT_ABI.md), [secondary registry](08-mod-2026-12-21/docs/TF1_SECONDARY_REGISTRY.md) | Distinguish eligibility, selection, cost, coroutine resolution and autonomous policy |
| D: events & queues | Master §§19–24, [native census](08-mod-2026-12-21/docs/CODEX_HANDOFF/NATIVE_EVENT_CENSUS.md), [queue lifecycle](08-mod-2026-12-21/docs/CODEX_HANDOFF/NATIVE_COMMAND_QUEUE_LIFECYCLE.md) | Trace one admitted event from producer to pending context to commit, distinct from a notification or raw local command |
| E: selection, moves, costs | Master §§33–40, [selection API](08-mod-2026-12-21/docs/TF1_SELECTION_EXTENSIONS_API.md), [operation rule spec](02-revision-deltas/TF1_PHASE6_OPERATION_RULE_ENGINE_BUNDLE/PHASE6_OPERATION_RULE_ENGINE_SPEC.md) | Compare a cost and a resolution operation; explain destruction, send, tribute and discard with identical destinations |
| F: summon | Master §§25–32, [summon origin audit](08-mod-2026-12-21/docs/CODEX_HANDOFF/NATIVE_SUMMON_ORIGIN_AUDIT.md), current W08 reports | Distinguish eligibility, payment, entry, event and proper history; failed summons must not create success events |
| G: stateful effects | Master §§41–54, §§61–69, [stats](08-mod-2026-12-21/docs/TF1_STATS_API.md), [relations](08-mod-2026-12-21/docs/TF1_RELATIONS_API.md), R6.28–33 | Explain continuous contribution vs timed status, source dependence, copied effects and immunity counterexamples |
| H: battle | Master §§55–60, [Phase 7 closure](02-revision-deltas/TF1_PHASE7_STATIC_CLOSURE_AND_RUNTIME_PLAN_BUNDLE/PHASE7_BATTLE_ENGINE_STATIC_CLOSURE.md) | Explain attack permission, targeting, direct attack, quota, calculation, LP application and destruction as distinct boundaries |
| I: new engine | [spec](10-current-fork/docs/duel-engine/TF1-Duel-Engine-Specification.md), [migration](10-current-fork/docs/duel-engine/MIGRATION-STRATEGY.md), [state](10-current-fork/docs/duel-engine/DUEL-STATE-MODEL.md), [Lua](10-current-fork/docs/duel-engine/LUA-API-SPECIFICATION.md) | Design a portable module with contracts, finite resources, safe recovery, tests and a traceable integration gate |

## 3. Card data: what must be kept separate

An external definition ID, a table row, a physical instance and an incarnation are
different identifiers. A definition describes printed properties; a live instance
has ownership, controller, zone, position, state and effect-derived properties.
Proper-summon history is independent of the generation used to reject stale
references. Art, localized text, recipe tables, registration and effect decisions
are separate data domains.

The raw property record contains two little-endian 32-bit words. Bits below are
local to a word. The historical research calls them prop1/prop2; the current import
reader calls them prop0/prop1.

| Word | Bits | Interpretation |
|---|---|---|
| 0 | 0–12 | External card ID |
| 0 | 13–21 | ATK in units of 10; 511 reserved for unknown |
| 0 | 22–30 | DEF in units of 10; 511 reserved for unknown |
| 0 | 31 | Presence/active flag observed in EU rows |
| 1 | 0–3 | Kind/category (legacy C accessor named attribute) |
| 1 | 4–7 | Attribute/element (legacy C accessor named kind) |
| 1 | 8–11 | Raw level |
| 1 | 12–14 | Spell/trap icon |
| 1 | 15–19 | Race/type or family |
| 1 | 20–22 | Raw rarity code; do not infer booster-tier mapping |
| 1 | 23–31 | Reserved/unresolved. Preserve raw bits |

The complete enum dictionaries, genre mappings and concrete getter cross-checks
are in the current [field map](10-current-fork/docs/duel-engine/CARD-DATABASE.md).
In particular, zero is not an unknown stat. Search genre flags are not legal
enforcement; even a summon restriction classification is not a proof of the
actual procedure. Use explicit rules rather than translating a search bit to an
operation. Read the actual table bytes losslessly; map only verified values.

Original EU evidence: 2,480 property rows including row zero; 2,479 active rows.
The internal-ID table maps ID minus 4000 to u16 row indices, with zero meaning
absent. Localized text uses paired byte offsets into separate UTF-16LE streams;
bounds, alignment, termination, trailing sentinel and mismatches matter.
Passwords, sort order and alternate image data have independent tables. Standard
Fusion and Ritual tables have bounded observed layouts; exceptional procedures and
recipe omissions do not automatically establish legal or illegal summons.

Run the portable synthetic reader tests in
[duel/import/reader](10-current-fork/duel/import/reader/); the schema mapper
is in [duel/import/map](10-current-fork/duel/import/map/). Neither synthetic suite
is a replacement for a real edition-specific census.

## 4. Native architectural model

The EU evidence supports five distinct layers: static definitions;
main and secondary registration; transient effect contexts and chain;
persistent/temporary records and relations; generic selector/operation/rule engine.
A normal monster can work through generic rules with no custom callback.

Main entries were observed as 24-byte records (ID and five native pointers),
with four contextual groups and a binary-search consumer. The master synthesis
records 1,610 main rows for 1,471 distinct Card IDs. Multiple rows or slots may
participate in one or several behaviors. Never treat a single pointer as a card effect.
The reconstructed slots are resolution coroutine (0), candidate predicate (1),
eligibility (2), cost/preparation (3), and selected operand persistence (4).
Return polarity depends on the slot: eligibility 0 rejects while a resolution
return of 0 completes. Outer state machines have their own states.
The eight secondary groups include autonomous availability/action policies;
they do not independently define all mechanical effects.

The EU `EffectContext` reconstruction is 0x18 bytes. Consult the master for
offsets and widths; the layout combines definition ID, source/event descriptor,
runtime flags, operand counts/slots and payload. The pending and active lists
have separate lifecycles. Packed CardRef validation is essential because a
slot can later hold a different instance. Treat these ABI fields as backend
details, not public Lua arguments.

The current state model deliberately makes ownership and lifetime explicit.
C owns authoritative transitions, the host receives immutable filtered views,
and Lua proposes validated operations. The architecture separates rule semantics
from graphical presentation, command transport and the AI's information set.

## 5. Temporal behavior, legality and failure

Decompose one effect into eligibility, activation, cost, choice, resolution and
cleanup. At each step ask which state is committed, which inputs can become
stale, what source and target identity are needed, and when notifications occur.
An eligibility query must be pure. A delayed or resumed action is not a new
activation; a paid cost must not be charged twice. Selection feasibility is not
proof that a later operation will succeed.

Continuous effects should be modeled as contributions computed from an eligibility
condition and an explicit source/recipient lifetime. Temporary grants have reset
conditions and deadline anchors; expire them at defined rule checkpoints. A
suspension is not indefinite extension of a deadline. An effect copy is a status
on the recipient, with an explicit reference or snapshot policy; it must not
mutate the printed definition. These are **design contracts** in the current fork:
the exact historical event and policy ordering must still be verified per family.

The historical R6.13 automatic passive lifecycle failed live; R6.25 disabled the
unsafe hooks. The R6.27 immunity interpretation was too broad:
a direct source-class gate did not cover equip/stat and delayed contribution
paths. R6.28–R6.30 investigated source-bound stat records and lower mask readers;
R6.31–R6.33 isolated activation feasibility from resolution. The R6.33 manifest
explicitly requires additional runtime validation. Phase 6 and 7 classify operations
and battle mechanics as runtime-proven on tested paths, static, design-ready,
compatibility-only or open. A static closure is not a passed runtime test.

## 6. Search and trace the actual evidence

From the root (Python 3 standard library):

```sh
python3 03-function-library/tf1kb.py stats
python3 03-function-library/tf1kb.py function 0x48D74 --compact
python3 03-function-library/tf1kb.py function libduel_eng:09eb4574
python3 03-function-library/tf1kb.py card 5799
python3 03-function-library/tf1kb.py event 0x3B
python3 03-function-library/tf1kb.py search "candidate" --reviewed
python3 03-function-library/tf1kb.py reviewed --topic selection
```

Open the matching dossier in `03-function-library/reviewed/`. Extract the
cited source member, line ranges and hashes. Historical members and source
coordinates are preserved under `06-historical-handoff/`, with additional later
evidence in `08-mod-2026-12-21/`. Use the source manifest to find duplicates and
identify the original archive. The inventory includes native address references,
registrations, direct control transfers, command crosswalk, candidate enumerators,
event sites, layouts, test inventory and source references. Commands, event IDs and
operation IDs are distinct namespaces. For a regional match, inspect
`regional_function_crosswalk.csv` and the underlying evidence; even an EXACT_LAYOUT
match requires independent EU/US validation.

For prose search, run `rg -n -i 'EffectContext|CardRef' 01-historical-master 08-mod-2026-12-21/docs`
or use your editor's directory search. Open [TOPIC-INDEX.md](TOPIC-INDEX.md) for
specific domain documents. The oldest source notes have intentionally been retained,
including those later invalidated; never copy their claims blindly into a new contract.

## Evidence and precedence

| Evidence kind | What can be asserted |
|---|---|
| Live runtime | The exercised path produced the recorded behavior on the stated edition and revision |
| Original MIPS replay | The exercised instructions and controlled environment matched; not necessarily an entire game session |
| Static analysis | A specific layout, dataflow or branch contract was established; dynamic timing may remain open |
| Synthetic/host model test | The new implementation satisfies the exercised model contract and fixture |
| Structural association | A reference or role is linked to a function; full function semantics unknown |
| Design-ready/open | A proposal or unanswered question. Do not silently promote it |

When documents conflict, use the most recent **specific** correction for the same
edition and path, while preserving the original evidence. The R6.27 master
synthesis supersedes nested earlier revisions; R6.28–33 extend it with bounded
immunity investigations. Phase 6/7 add operation/battle classifications. The later
5G10.817 mod corpus adds native event and Lua audit work. Current fork documents
define current product contracts, not automatically verified PSP behavior.
The 15 December progress checkpoint is a historical snapshot, not today's PR status.

| Indexed corpus | Recorded historical coverage |
|---|---|
| EU function library v0.2 | 2,488 entries, including 2,463 duel-module entries |
| Semantic review | 88 reviewed source contracts, 2,210 structural associations, 190 references requiring review |
| Evidence inventory | 296 indexed documents, 15,778 sections, 9,424 evidence links |
| Regional mapping | 1,541 exact layout, 256 strong equivalent, 434 probable, 13 related only, 219 unpaired duel entries |
| Native event census 5G10.817 | 622 sites: 100 complete, 470 partial, 0 proven missing, 10 unknown, 42 excluded; 124 Lua symbols reconciled only partially |

These denominators measure different things. Do not add them together or turn them
into a percentage of game completion. The native census explicitly does not establish
the full event universe. No new native replay or live PSP test was executed for
this consolidation.

## 7. Become an independent contributor

1. Select one disputed semantic or approved task. Locate the edition, module,
   definition IDs and source SHA. Record the observed/inferred/unknown distinction.
2. Follow all producers and consumers of the state, including secondary callbacks,
   indirect calls, delayed work, AI shortcuts and cleanup. Find a narrow integration boundary.
3. Write a contract: inputs, outputs, ownership, cardinality, error paths, timing,
   state changes and affected callers. Name unknowns precisely.
4. Construct a positive test and a counterexample (same-ID copies, stale target,
   failed eligibility, capacity, deferred expiry, wrong player, or another edition).
   Compare first divergence, not just final LP or return value.
5. Where possible exercise native evidence separately, then the portable module
   and integration; report actual toolchains, inputs, coverage and limitations.
6. Submit through the current [contribution framework](10-current-fork/docs/engineering/CONTRIBUTION-FRAMEWORK.md).
   Reuse existing verified code; do not merge unsupported rules or guessed ABI into
   the public data-driven interface. Preserve the existing fallback and keep
   claims auditable.

A reader is ready when they can independently investigate a new behavior,
reconstruct a bounded contract with cited evidence, identify a counterexample,
and propose an implementation with measured tests. Memorizing raw addresses is
neither necessary nor sufficient.
