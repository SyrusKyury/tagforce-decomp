# Historical research for the US port

The complete archive behind this summary, including R6.28 to R6.33 and the Phase 6 and 7 studies, is in
[reference/knowledge](../../reference/knowledge/START-HERE.md).

This curated transfer uses the EU master knowledge compilation through R6.27, its final corrections, and the later [TF1Effects snapshot](../../reference/TF1Effects/README.md). Historical runtime observations are bounded by the exercised EU path. They do not qualify a US implementation. Original binaries, traces, private prompts and installation details are excluded.

## How to apply the evidence

Read the [field map](CARD-DATABASE.md) before assigning a name. For every transferred rule, identify the US reader and writer, capture the same inputs and a negative control, and report the first difference. Record unknowns instead of importing addresses. Keep base statistics, current field statistics and the state of a physical instance separate. Never use a definition ID to identify a specific copy.

| Destination | Historical result | US acceptance experiment |
|---|---|---|
| W03, W07 | Base Type comes from the printed record. Effects may change current Type | Change one of two same-ID instances, query both on field and after departure |
| W08 | A summon has eligibility, resources, placement, event and history stages. A generic Special Summon event does not establish its method | Compare regular, effect-driven and failed placements. Require a trace of history before and after each transition |
| W08, W13 | Genre 33 is a search category. Observed enforcement involved class and ID rules | Hold the category constant and vary a verified procedure. Never grant or deny legality based on the flag alone |
| W08 | EU descriptors use 0x4000 in some revival checks, alongside class and card-specific rules | Compare properly summoned and directly discarded copies. Do not equate US b14 with sufficient legality without tracing its producer and consumer |
| W08, W13 | Standard EU Fusion table has 94 records of four u16 fields. The first is the result. For each material, zero is unused, 1–20 select Type, larger values enter the specific-material path | Exercise repeated materials, one generic selector and an exceptional contact route. A missing row does not imply an impossible summon |
| W08, W13 | Standard EU Ritual table has 26 nonzero u32 entries and a zero terminator. Low 13 bits identify the monster, the next 13 the spell | Check the pairing and separate payment and history. Preserve unclassified high bits |
| W09 | Spell/Trap icons affect timing, Set restrictions and persistence. Counter responses and Quick-Play timing use different paths | Verify activation from hand, Set this turn, next turn, negation, cleanup and equip relation removal |
| W06, W09 | Secondary registration groups can serve different mechanics. A group number alone does not identify a summon or script callback | Trace check, selection, costs, invocation and resolution. A failed eligibility check must consume nothing |
| W09 | Historical CMD 0x50 was also used for ordinary Spell/Trap placement. 0x4F participates in monster instantiation. 0x52 alone did not establish Special Summon | Locate equivalent US transitions by effects and input state. Do not hard-code EU command numbers into the public API |

## Corrections that supersede early reports

R6.13 automatic passive lifecycle experiments failed in runtime testing. The historical baseline was corrected in R6.25. R6.26 and R6.27 were focused probes. Do not treat all experiments as one deployable build.

| EU identifier | Scope of observed evidence | Required counterexample before broadening |
|---|---|---|
| 0x6004, 0x6005 | Effect targeting and destruction restrictions respectively | Non-targeting effects and removal without destruction |
| 0x6006 | Banishment prevented even when a target remained selectable | Check both selection and the actual destination |
| 0x6007 | Partial Spell-source gate. Final Destiny was blocked while Stim-Pack still applied | Test equipment, relation creation and derived statistics separately |
| 0x6008 | Partial Trap-source gate. An immediate ATK increase was blocked but a later Standby decrease persisted | Trace the deferred application through the next phase and source departure |
| 0x6009 | Control change restriction reached during selection | Distinguish target unavailability from a rejected transfer at resolution |
| 0x600A | Release restriction on the exercised Tribute path | Exercise cost and effect-driven releases separately |
| 0x600B, 0x600C | Battle destruction protection and second attack in the exercised battle scenarios | Test removal by effect and attack replay before generalizing |

Do not publish universal Spell or Trap immunity from these partial gates. Any future Lua capability must describe its precise scope, expiry, reset behavior and interaction with already scheduled operations. Consult the [later event census](../../reference/TF1Effects/docs/CODEX_HANDOFF/NATIVE_EVENT_CENSUS.md) for subsequent hypotheses and gaps.

## Provenance for maintainers

The retained local research file is TF1_MASTER_KNOWLEDGE_BASE_COMPLETE_FROM_BEGINNING_TO_R627.txt. Relevant anchors are R4-16.1 for static getters, database chapters 5–16, summon chapters 23–30, activation chapters 31–38, recipes 39–40, corrections 44, and the final R6.27 overrides. The public [packing specification](../../reference/TF1Effects/docs/CARD_TOML_TECHNICAL_SPEC_5A.md) section 5.3 independently documents the write side. A contributor can reproduce the synthetic tests without the historical file.
