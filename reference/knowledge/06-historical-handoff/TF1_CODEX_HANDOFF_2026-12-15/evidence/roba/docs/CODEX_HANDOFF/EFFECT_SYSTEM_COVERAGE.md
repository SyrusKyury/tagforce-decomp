# Effect-system coverage ledger — 5G10.785

## Events exposed to Lua

The full-feature Lua build exposes **123 subscription symbols**. The host
suite loads every symbol through Lua, checks its exact subscription bit and
verifies eligibility in the Group-1 broker for a compatible vanilla monster.
The default build enables this broker through `NATIVE_TRIGGER_SUBSCRIPTIONS`.
IDs `0x40` through `0x7B` use wire code `0x3F` with distinct payload tags.
Producer and runtime verification varies by route.

The worker additionally exposes `on_duel_start`, `on_duel_result` and
`on_duel_end` as [lifecycle callbacks](MULTI_EFFECT_AUTHORING.md#duel-lifecycle-callbacks).

| Code | Lua symbol |
|---|---|
| `0x01` | `EVENT.DRAW_PHASE` |
| `0x02` | `EVENT.STANDBY_PHASE` |
| `0x03` | `EVENT.MAIN_PHASE_END_EARLY` |
| `0x04` | `EVENT.MAIN_PHASE_END_FINAL` |
| `0x05` | `EVENT.END_PHASE` |
| `0x06` | `EVENT.NORMAL_SUMMON` |
| `0x07` | `EVENT.FLIP_SUMMON` |
| `0x08` | `EVENT.SPECIAL_SUMMON` |
| `0x09` | `EVENT.MONSTER_TURNED_DOWN` |
| `0x0A` | `EVENT.SPELL_TRAP_SET` |
| `0x0B` | `EVENT.POSITION_CHANGED` |
| `0x0C` | `EVENT.MONSTER_REVEALED` |
| `0x0D` | `EVENT.DAMAGE_CALCULATION` |
| `0x0E` | `EVENT.BATTLE_DAMAGE_PENDING` |
| `0x0F` | `EVENT.BATTLE_DAMAGE` |
| `0x10` | `EVENT.EFFECT_DAMAGE` |
| `0x11` | `EVENT.LP_GAINED` |
| `0x12` | `EVENT.ATTACK_DECLARED` |
| `0x13` | `EVENT.BATTLE_STEP` |
| `0x14` | `EVENT.DAMAGE_STEP_STARTED` |
| `0x15` | `EVENT.BATTLE_REVEAL_REQUESTED` |
| `0x16` | `EVENT.BATTLE_DESTROYED` |
| `0x17` | `EVENT.BATTLE_PHASE_END` |
| `0x18` | `EVENT.RELATION_ESTABLISHED` |
| `0x19` | `EVENT.DRAW` |
| `0x1A` | `EVENT.ADDED_TO_HAND` |
| `0x1B` | `EVENT.FIELD_DEPARTURE` |
| `0x1C` | `EVENT.SENT_TO_GRAVEYARD` |
| `0x1D` | `EVENT.HAND_DISCARD` |
| `0x1E` | `EVENT.CARD_BANISHED` |
| `0x1F` | `EVENT.NORMAL_SUMMON_ATTEMPT` |
| `0x20` | `EVENT.FLIP_SUMMON_ATTEMPT` |
| `0x21` | `EVENT.SPECIAL_SUMMON_ATTEMPT` |
| `0x22` | `EVENT.FORCED_ACTIVATION_REQUESTED` |
| `0x23` | `EVENT.DIAMOND_DUDE_PROXY_REQUESTED` |
| `0x24` | `EVENT.DECK_SHUFFLED` |
| `0x25` | `EVENT.CHAIN_LINK_ACCEPTED` |
| `0x26` | `EVENT.CHAIN_LINK_NEGATED` |
| `0x27` | `EVENT.CHAIN_LINK_RESOLUTION_ENDED` |
| `0x28` | `EVENT.MONSTER_SET` |
| `0x29` | `EVENT.CONTROL_CHANGED` |
| `0x2A` | `EVENT.DECK_MILLED` |
| `0x2B` | `EVENT.SPELL_TRAP_REQUEST_ADMITTED` |
| `0x2C` | `EVENT.HAND_EFFECT_REQUEST_ADMITTED` |
| `0x2D` | `EVENT.BATTLE_PARTICIPANT_RETURNED` |
| `0x2E` | `EVENT.BATTLE_PARTICIPANT_BUFFERED` |
| `0x2F` | `EVENT.ADDED_TO_DECK` |
| `0x30` | `EVENT.ADDED_TO_FUSION_DECK` |
| `0x31` | `EVENT.DECK_REORDERED` |
| `0x32` | `EVENT.HAND_SHUFFLED` |
| `0x33` | `EVENT.TURN_CHANGED` |
| `0x34` | `EVENT.BATTLE_PHASE_STARTED` |
| `0x35` | `EVENT.MAIN_PHASE_1_STARTED` |
| `0x36` | `EVENT.MAIN_PHASE_2_STARTED` |
| `0x37` | `EVENT.END_PHASE_STARTED` |
| `0x38` | `EVENT.DRAW_PHASE_STARTED` |
| `0x39` | `EVENT.STANDBY_PHASE_STARTED` |
| `0x3A` | `EVENT.BATTLE_PHASE_SKIPPED` |
| `0x3B` | `EVENT.ATTACK_NEGATED` |
| `0x3C` | `EVENT.DESTRUCTION_REQUESTED` |
| `0x3D` | `EVENT.SPELL_TRAP_ACTIVATED` |
| `0x3E` | `EVENT.SPELL_TRAP_EFFECT_ACTIVATED` |
| `0x3F` | `EVENT.HAND_VISIBILITY_CHANGED` |
| `0x40` | `EVENT.CONTROL_EXCHANGED` |
| `0x41` | `EVENT.DECK_GRAVEYARD_EXCHANGED` |
| `0x42` | `EVENT.LP_PAID` |
| `0x43` | `EVENT.LP_DEDUCTED` |
| `0x44` | `EVENT.CARD_REVEAL_REQUESTED` |
| `0x45` | `EVENT.ATTACK_TARGETED` |
| `0x46` | `EVENT.DIRECT_ATTACK_DECLARED` |
| `0x47` | `EVENT.ATTACK_REDECLARED` |
| `0x48` | `EVENT.DRAW_PHASE_SKIPPED` |
| `0x49` | `EVENT.STANDBY_PHASE_SKIPPED` |
| `0x4A` | `EVENT.MAIN_PHASE_1_SKIPPED` |
| `0x4B` | `EVENT.END_PHASE_SKIPPED` |
| `0x4C` | `EVENT.TURN_SKIP_APPLIED` |
| `0x4D` | `EVENT.TURN_SKIP_CLEARED` |
| `0x4E` | `EVENT.STANDBY_PHASE_ENDED` |
| `0x4F` | `EVENT.DRAW_PHASE_ENDED` |
| `0x50` | `EVENT.END_PHASE_ENDED` |
| `0x51` | `EVENT.MAIN_SEQUENCE_ENDED` |
| `0x52` | `EVENT.BATTLE_PROTECTION_APPLIED` |
| `0x53` | `EVENT.ROCKET_WARRIOR_PENALTY_APPLIED` |
| `0x54` | `EVENT.AMAZONESS_BLOWPIPER_PENALTY_APPLIED` |
| `0x55` | `EVENT.EXARION_UNIVERSE_PENALTY_APPLIED` |
| `0x56` | `EVENT.BATTLE_ATK_PENALTY_APPLIED` |
| `0x57` | `EVENT.TOKEN_PLACED` |
| `0x58` | `EVENT.ATK_PENALTY_APPLIED` |
| `0x59` | `EVENT.TOKEN_REMOVED` |
| `0x5A` | `EVENT.GRAVEYARD_DEPARTURE` |
| `0x5B` | `EVENT.DECK_DEPARTURE` |
| `0x5C` | `EVENT.HAND_DEPARTURE` |
| `0x5D` | `EVENT.FUSION_DECK_DEPARTURE` |
| `0x5E` | `EVENT.BANISHED_DEPARTURE` |
| `0x5F` | `EVENT.FIELD_DEPARTURE_COMMITTED` |
| `0x60` | `EVENT.DRAW_SHORTFALL` |
| `0x61` | `EVENT.DRAW_REQUEST_ADMITTED` |
| `0x62` | `EVENT.DRAW_BATCH_COMPLETED` |
| `0x63` | `EVENT.DRAW_REDIRECTED_TO_FUSION_DECK` |
| `0x64` | `EVENT.COUNTERS_CHANGED` |
| `0x65` | `EVENT.COUNTERS_CLEARED_ON_SET` |
| `0x66` | `EVENT.SPELL_TRAP_FACE_CHANGED` |
| `0x67` | `EVENT.RELATION_REMOVED` |
| `0x68` | `EVENT.TRIBUTE_REQUEST_ADMITTED` |
| `0x69` | `EVENT.TRIBUTE_COMMITTED` |
| `0x6A` | `EVENT.COPIED_SPELL_RESOLUTION_ENDED` |
| `0x6B` | `EVENT.FUSION_MATERIALS_RECORDED` |
| `0x6C` | `EVENT.BATTLE_CLEANUP_COMPLETED` |
| `0x6D` | `EVENT.OFF_FIELD_EFFECT_REQUEST_ADMITTED` |
| `0x6E` | `EVENT.BATTLE_DAMAGE_CANCELLED` |
| `0x6F` | `EVENT.LP_ASSIGNED` |
| `0x70` | `EVENT.FIELD_MONSTERS_SHUFFLED` |
| `0x71` | `EVENT.SOURCE_ZONE_REORDERED` |
| `0x72` | `EVENT.DECKS_REVERSED` |
| `0x73` | `EVENT.COINS_TOSSED` |
| `0x74` | `EVENT.DIE_ROLLED` |
| `0x75` | `EVENT.HAND_CARD_REVEAL_REQUESTED` |
| `0x76` | `EVENT.FIELD_CARD_ID_CHANGED` |
| `0x77` | `EVENT.OFF_FIELD_CARD_ID_CHANGED` |
| `0x78` | `EVENT.BATTLE_BUFFER_CARD_ID_CHANGED` |
| `0x79` | `EVENT.CARD_DESCRIPTOR_ID_CLEARED` |
| `0x7A` | `EVENT.BATTLE_STATE_FLAG_CHANGED` |
| `0x7B` | `EVENT.FIELD_ENVIRONMENT_CHANGED` |

## Open event coverage
- Special Summon methods need separate provenance contracts. Generic
  Special observers use visible mode-2, mode-3 and mode-4 results at
  `0x211E8`. The same site routes mode-2 Flip observers. Replay verifies
  next-tick Group1 promotion for two same-ID observers in mode 2.
- The producer and replacement matrix for draw, field departure,
  Graveyard arrival and banishment remains open. CMD `0x56` uses the
  `DECK_MILLED` and `SENT_TO_GRAVEYARD` commit for Graveyard arrival,
  and the shared `CARD_BANISHED` commit for banishment.
- `CONTROL_CHANGED` covers CMD `0x3D` and swap CMD `0x3E`. A verified
  return route reuses `0x3D`. Native replay covers countdown, unlink of a
  later control override, and one committed return when the surviving
  override changes sides. Linked class-1 ID-4898 precedence is verified.
  Other record classes and in-game delivery remain open.
- Chain acceptance, negation and resolution-end are exposed. Confirmed
  field Spell/Trap cards use the dedicated G0 activation and G3 effect
  activation events. Resolution coverage includes the sender dispatch
  at `0x2F84C` and validated deferred receive frames. The copy dispatcher
  at `0x9BFEC` exposes the terminal copied Spell resolution for a visible
  physical copier. Off-field activation routes remain open.
- A full classification of effect destruction still needs verified links
  between the destruction marker, transfer cause and committed destination.
- The bounded inventory found 146 direct queue calls and 43 notification
  calls, with codes resolved locally for 60 and 34 respectively.
  Remaining calls and indirect routes need further tracing.

See [NATIVE_EVENT_REQUEST_AUDIT.md](NATIVE_EVENT_REQUEST_AUDIT.md)
for offsets, native positive and negative cases, and route contracts.

## Multiple effects per card

**Implemented and host-tested:** 1..8 independent Lua files in `effects/`, private
file environments, disjoint native event masks, transactional loading, one G1 row
per card, request-selected file, no singleton last-event/effect state. Existing
`effect.lua` unchanged. A failing event's prepared commands are discarded and
that trigger is disabled until the next duel; sibling triggers continue.

Not implemented: overlapping triggers as independent activations, manual+G1
bundles, G1 cost/target topology, per-physical-instance Lua closure storage,
once-per-turn, arbitrary chain arbitration. Do not infer those from file separation.
See `MULTI_EFFECT_AUTHORING.md` and `examples/multi_effects/cards/`.

## Primitive coverage

New Lua methods reuse existing original adapters: `banish`, `send_to_graveyard`,
`return_to_deck_top`, `return_to_deck_bottom`, `deal_damage`, `set_facedown`,
`reveal`, `change_to_attack`, `change_to_defense`, `change_counters`,
`discard_random_hand_card`, `exchange_decks_and_graveyards`, `mill_top_deck`,
`shuffle_deck`, `selected_to_hand`, `discard_selected_hand`. Exact binary proofs,
original registrations and failure limits are in `PRIMITIVE_COVERAGE.md`.

Selected monster operands remain authenticated and revalidated; damage uses the
actual native context, relative player recipients and the damage router. Native
success means command dispatch, not guaranteed damage/movement. Worker errors
can discard unexecuted commands; already executed native mutations have no
generic undo. Existing gain LP, draw, destruction, return-to-hand, costs and
selection remain compatible.

Implemented narrow off-field selection: own Hand/GY, one card, manual G0/G3,
static selector and two selected-card operations. See OFFFIELD_LUA_SELECTION.md.
Instantaneous work still pending: broader off-field filters/costs, summon/revive,
Deck operations, control, additional counter channels and richer targeting. These
must use the native gates and selector/yield contracts already partially mapped.

## Continuous and timed effects, including players

These are **not forgotten or declared complete**. Existing C SDK includes class2
End-Turn ATK/DEF records, class3 while-face-up records, battle policies and player
rules (Waboku, piercing, skipped draws and other named restrictions). A wrapper
alone does not establish passive installation, overlapping-source stacking,
source departure, controller changes, duration precedence or cleanup.

Next priority after instantaneous contracts: typed timed-stat operations;
first-class player recipients with explicit rule duration; then source-bound
continuous admission/reinstallation/removal. Never represent player rules as
fake monster effects, infer a continuous source key from arbitrary coordinates,
or claim current C coverage means all game primitives have been reconstructed.

## Verification entry points

```sh
bash scripts/codex/run_checks.sh --full
python3 tests/test_5g5_runtime_context.py
make all
```

The full runner is sequential and includes new binary, bundle, privacy and
primitive suites. Evidence logs are under `build/evidence/5g10_69/` locally;
original private game files are required for static tests and are excluded from
release ZIPs.

## 5G10.70 findings and contracts

REA now supplies genuine bounded MIPS disassembly through the read-only local
PSPDEV reader, with complete Evidence and unchanged PRX hash. Ghidra PRX
pseudocode remains unsupported. See `REA_MCP_2026_11_15.md`.

`TF1_EVENT_SENT_TO_GRAVEYARD` is preserved only as a legacy raw-code alias;
neutral `TF1_EVENT_NATIVE_1E` records the verified multiplexed native value.
Destination14/15 and physical before-move descriptors matter. No new Lua event
was enabled from the misleading old name.

`POSITION_COUNTER_LUA.md` covers actual position/counter adapters and their
limits. `research/native_hand_exchange_review.md` separates primitive behavior
from original card costs/activation conditions. `LUA_TARGET_AUTHENTICATION.md`
records a before-fix failing test and the invocation-identity fix for mutated
or retained ctx.targets; final native CardRef validation remains required.

## 5G10.71 boundaries

DECK_INSTANT_LUA.md records native mill/shuffle and the corrected opposing-cause
ABI. LUA_ALLOCATION_PROTECTION.md records protected construction and duel-scoped
error recovery. NATIVE_SUMMON_ORIGIN_AUDIT.md and NATIVE_G1_QUEUE_LIFETIME.md
exclude unsupported origin shortcuts; they do not enable new summon-method tags.

## 5G10.72 reverse follow-up

See root RAPPORTO_5G10_72.md, NATIVE_DEFERRED_COMMAND_STORAGE.md and
NATIVE_TO_HAND_PATHS.md. Command envelope/import boundary and shared1A
Deck/GY notification proven statically; production plugin unchanged.
New static/parser/algebraic tests included in run_checks.sh --full.
No new event alias or runtime proof.

## 5G10.73 — native consumer CPU verification

See NATIVE_NOTIFICATION_ELIGIBILITY.md and root RAPPORTO_5G10_73.md.
AA0C0 skips1A, table34/native card gates mapped. A9E94 saturation replaces
slot31; command9 replay re-enters publisher. Local Unicorn2.1.2 executes
16490 consumer calls and94 publisher/replay cases with controlled memory.
Imported submission explicitly mocked; no game/runtime/G1 proof.
Runner --full now requires installed Python Unicorn; absence is not PASS.
Production plugin unchanged; no new event alias or optional hook.

## 5G10.74–75 implementation

Static own Deck count1 target enabled for manual G0/G3; selected_to_hand
reuses native physical entry, shuffle remains explicit. New command21
banish_selected_graveyard() consumes own GY selection. No generic filter,
cost, opponent zone, G1 targeting or new event alias.
See OFFFIELD_LUA_SELECTION.md, SELECTED_GRAVEYARD_BANISH_LUA.md and root
RAPPORTO_5G10_74/75.md. Native MIPS CPU tests explicitly mock external
effects; no PPSSPP proof. Legacy scripts/five HERO workflow retained.

## 5G10.76–77 implementation

Added command22 shuffle_selected_into_deck() for own selected Hand/GY and
command23 banish_selected_hand_facedown() for own Hand. Existing native
static count1 G0/G3 selector, real SDK adapters and physical revalidation.
No new filters/cost/opponent/G1 target or timed-return policy. See
SELECTED_SHUFFLE_LUA.md, SELECTED_HAND_FACEDOWN_LUA.md and root reports76/77.
Native CPU tests4100+4096 use explicit external-call mocks; no game proof.

## 5G10.78–79: native kind filters and header dependencies

Optional target.kind="monster" or "spell" on existing own Hand/GY/Deck
count1 G0/G3 selector; native predicate in pool and revalidation. Omitted
kind remains all-card. Unknown kinds/Lua filter callbacks rejected.
See OFFFIELD_KIND_FILTERS.md and root reports78/79. PSP_HEADER_DEPENDENCIES.md
records reproduced missing .d, fix and actual isolated header-touch rebuild.
Static/host/original-CPU-isolated/PSPDEV only; no gameplay proof.

## Current off-field boundary (5G10.82)

Own Hand/GY/Deck,count1/manual G0/G3. Optional kinds:monster,spell,trap,
field_spell,nonfield_spell. Native predicates in pool and physical revalidation.
Selected move-to-Hand,discard,GY banish,Hand facedown banish,Hand/GY shuffle
are implemented with native SDK adapters. Generic callbacks/opponent/cost/G1
targets remain open. NUL descriptor keys/values now rejected. See latest reports.

## 5G10.83–84 Banished boundary

Own Banished count1/manual G0/G3, unfiltered only; native recovery to Hand or
return-to-Deck/main-Deck shuffle. Both preserve native alternate destinations.
No classified hidden-card filters or secret ctx.targets. Original phased
shuffle timing is not reproduced by generic batch dispatch. See
BANISHED_SELECTION_LUA.md.

## 5G10.86 native phased procedure

One standalone builtin now delegates the original both-player Banished-return
phase machine, preserving native begin/end and exact return codes. Manual
G0/G3 only; no arbitrary continuation composition or callback replay. Existing
single-card batch APIs keep their documented timing limitation. Contract and
native evidence:NATIVE_PHASED_BANISHED_PROCEDURE.md.

## Native continuation research87–88

Native stage6 frame/slot0/phase and deferred completion ownership now have
original-MIPS integration evidence, including previous-frame arguments and
command0x19 payload24/48. See NATIVE_RESOLVER_CONTINUATIONS.md and
NATIVE_DEFERRED_RESOLVER_PROTOCOL.md. No author-facing event/primitive coverage
increase is claimed from this research; admission/cleanup/replay and arbitrary
nested phase ownership still block generic composable continuations.

## 5G10.89–90 — resolver command consumers and admission

See [NATIVE_RESOLVER_COMMAND_REPLAY.md](NATIVE_RESOLVER_COMMAND_REPLAY.md).
Original command18/F01FC,65BF0/49808 and command19/F0328 now have bounded
CPU evidence: prepare/index/signature gate, work-bit handshake, exact envelope,
last-frame restore and phase clear. Controlled transport/setup/classification
imports remain; no game proof or public Lua coverage increase. Source signature
is9bits (field high8 + low1), including high-value positive/negative tests.
Tests: test_native_resolver_command_replay_mips.py and
test_native_resolver_prepare_mips.py, both included in run_checks.sh --full.
Native frame topology/lifetime, setup486FC, cleanup and nested phase ownership
remain open before general composable continuations.

## 5G10.91–92 — setup writes and initial cleanup source gate

See [NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md](NATIVE_RESOLVER_SETUP_AND_SOURCE_CLEANUP.md).
Original486FC + counter helpers:47 CPU cases; original stage7 source gate +4A6AC:
84 cases. DB imports/C0B88 endpoint controlled. Setup is not idempotent, and
source cleanup is gated by9-bit physical identity plus native policy. No full
cleanup, nested lifetime or game proof; no new public Lua primitive claimed.
Tests:test_native_resolver_setup_mips.py and test_native_stage7_source_gate_mips.py.

## 5G10.93–94 — source status request and stage7 exit

See [NATIVE_SOURCE_STATUS_AND_STAGE7_EXIT.md](NATIVE_SOURCE_STATUS_AND_STAGE7_EXIT.md).
C0B88/D8044/action2A/D5E0C status-bit path:72 CPU cases plus84 integrated
source-gate cases. It is not proven movement.24 bounded full stage7 frame paths
reach100 without frame release. Queue/DB/signal imports controlled; other scans
and later teardown remain open. Tests integrated in run_checks.sh --full; no
public Lua feature or game proof added.

## 5G10.95–96 — final frame lifecycle and action39

See [NATIVE_FRAME_RELEASE_AND_ACTION39.md](NATIVE_FRAME_RELEASE_AND_ACTION39.md).
Actual states100–104 and action39 consumer tested with explicit CPU24Kc,
executing original standard EXT without rewriting.101 pops/restarts remaining
frames at1; last pop executes102, then103 barrier/104 latch clear. Shared
scratch not restored on observed pop. Actual action39 clears occupied wait bit
and enables101; queue/busy/record/DB/signal endpoints controlled. No full game
scheduler or composable Lua continuation claim. Test_native_frame_release_mips.py
(default and --consume39) is included in full runner.

## 5G10.97–98 — keyed cleanup and actual unlink

See [NATIVE_CLEANUP_RECORD_WALKERS.md](NATIVE_CLEANUP_RECORD_WALKERS.md).
C16C8 lookup and action37 select matching low-class<6 records;64 mixed-class
cases/negative lists verified. --native-unlink executes D8AE0 alias scans and
zero/repair, including0/511 boundaries and adjacent removals.72 CA8C8 descriptor
cases stop at controlledC9D80. Queue/zero/signal endpoints controlled; allocator,
class durations/full cleanup/game remain open. No generic remover/Lua API added.
Full runner includes test_native_cleanup_records_mips.py in both modes.

## 5G10.99–100 — masked actions and actual admission

See [NATIVE_MASKED_ACTION_AND_ADMISSION.md](NATIVE_MASKED_ACTION_AND_ADMISSION.md).
C9D80/C7A50/native batch execute192 matrix cases per mode. Native-admission mode
also runs C77F4 and DADC0/DAAC8 guard5395. Source-side conventions,flags,order,
conversion/XOR tracker and no-op batch counterexamples documented. C7B2C/C9564
remain controlled, so no full movement/replacement/rollback/game or new Lua
primitive claim. Full runner includes both test_native_masked_action_mips.py modes.

## 5G10.101 — implemented Lua resolution release

See [LUA_RELEASE_TARGET.md](LUA_RELEASE_TARGET.md). New RESOLVE
`ctx:release(ctx.targets[1])`, opcode24 ->actual release SDK,real context,
identity/gate revalidation and0E/1000 native lowering. Legacy COST release(int)
preserved. Exact manifest-only example,G0 registry and SDK host integration
tested; native30-case ABI test. No game proof/G1 selector/new cost semantics.
Default five HERO unchanged; optional custom Normal Spell demo variant included.

## 5G10.102 — implemented selected Deck face-down banish

See [LUA_SELECTED_DECK_FACEDOWN_BANISH.md](LUA_SELECTED_DECK_FACEDOWN_BANISH.md).
New `ctx:banish_selected_deck_facedown()`, own native Deck/count1 G0/G3,opcode25,
real API key revalidation ->BF72C(player,key,80hex). No Capsule delayed return
or implicit shuffle. Host Lua/actual SDK and4096 original-MIPS cases verified;
consumer/game remains unproven. Optional demo and default five HERO preserved.

## 5G10.103 — Lua selected Deck Spell Set

Implemented opcode26 ctx:set_selected_deck_spell(), native own Deck/count1,
physical identity and mandatory non-Field Spell/type/owner/free-S/T guards.
One Set per reply; native C440C packet verified in5120 original-MIPS cases.
Separate activation lock and deferred shuffle are not supplied by this primitive.
Host/static+PSPDEV verification; no game proof. Details and reproducible tests:
[LUA_SET_SELECTED_DECK_SPELL.md](LUA_SET_SELECTED_DECK_SPELL.md).

## 5G10.104 — specific Set/shuffle continuation

Implemented resolve={native="set_deck_spell_and_shuffle"}, mandatory own Deck/
count1/nonfield_spell. Native selector and G0/G3 reused; per-context pending
marker,80->7F->0, no worker replay/duplicate commands. Original Drill phases
and C05F8 shuffle packet verified; no activation lock supplied. Host/static+
PSPDEV scope, consumer/game completion unproven.
[LUA_SET_DECK_SPELL_AND_SHUFFLE.md](LUA_SET_DECK_SPELL_AND_SHUFFLE.md).

## 5G10.105 — Lua Hand/GY Spell or Trap Set

Added ctx:set_selected_spell_trap(),operation27,own Hand/GY count1,G0/G3.
Native type/owner/free-S/T checks plus new checked selected getter prevent a
same-ID/stale-key SDK request. Duplicate Set reply rejected before dispatch.
16 Lua combinations,48 actual SDK requests and10240 MIPS packet cases tested.
No implicit shuffle/Trap timing override; native consumer remains unproven.
[LUA_SET_SELECTED_SPELL_TRAP.md](LUA_SET_SELECTED_SPELL_TRAP.md).

## 5G10.106 — Selected off-field reveal request

Added ctx:reveal_selected(),operation28,own Hand/GY/Deck/Banished count1,G0/G3.
SDK now uses105 checked physical getter. Native command table2B->CDBAC->D6580
forwards first parameter to UI event36;512 original-handler cases tested.
Matching literal2B in other UI calls is explicitly a different namespace.
Lua/API host tests and PSPDEV validation; no new game visibility/admission proof.
[LUA_REVEAL_SELECTED_OFFFIELD.md](LUA_REVEAL_SELECTED_OFFFIELD.md).

## 5G10.107 — Two mass Spell/Trap operations

Added return_all_spells_traps_to_hand()/destroy_all_spells_traps(),opcodes29/30.
Real SDK builds one both-player S/T+Field mask, excludes matching live source;
same-ID replacements remain included. Empty set stops following operations.
CA5FC/CA0C0 preserve C9D80 destination/flags and real ctx. Host/native-wrapper
validation + PSPDEV scope, no game batch completion/replacement proof.
[LUA_MASS_SPELL_TRAP_ACTIONS.md](LUA_MASS_SPELL_TRAP_ACTIONS.md).

## 5G10.108 — Selected standard Special Summon request

Added ctx:special_summon_selected_facedown(),operation31,own four-zone/count1
selector,mandatory Monster and standard native permission gates. Checked
physical selection before/after queries; duplicate request per reply rejected.
Native219D8 may override face0; negative slot is a separate constructor exit.
17 SDK invocations/120 rejected states and288 original constructor cases tested.
No proper Fusion/Ritual label, success receipt or new observer proof.
[LUA_SELECTED_SPECIAL_FACEDOWN.md](LUA_SELECTED_SPECIAL_FACEDOWN.md).

## 5G10.109 — Face-up Special Summon with native position policy

Added ctx:special_summon_selected(),opcode32,existing own four-zone/count1
selector. Lua uses standard authorization and21BE4 face1/flags0/position2.
Shared checked/query seam preserves108 facedown behavior. Mixed31/32 duplicate
reply rejected; advanced C authorization not exposed to Lua. Host/SDK/288 native
wrapper-constructor cases; no actual position UI/arrival/proper-method proof.
[LUA_SELECTED_SPECIAL_FACEUP.md](LUA_SELECTED_SPECIAL_FACEUP.md).

## 5G10.110 — Deck Summon / shuffle native sequences

Added native special_summon_deck_and_shuffle and
special_summon_deck_facedown_and_shuffle (procedures3/4). Strict ownDeck/count1/
Monster; shared per-context state,80->7F->7E->0, one request/one shuffle attempt.
Legacy Set2 keeps80->7F->0. Original32 native phase chains +12 enumerator
cases establish source/timing comparisons, not queue drain/arrival. Standard
SDK reused; no named-card mode1/filter/activation policy or proper method tag.
[LUA_DECK_SUMMON_AND_SHUFFLE.md](LUA_DECK_SUMMON_AND_SHUFFLE.md).


## 5G10.111–112 — consumer and queue evidence, product unchanged
Original CMD54 consumer/permutation/RNG followed through real CD700/CE07C/
CD8C4 FIFO lifecycle. Busy retries,256 capacity/compaction,stage reset and
bit3 completion handshake covered. No new event/operation coverage or game
proof; alternative transport remains unexecuted. See
[NATIVE_COMMAND_QUEUE_LIFECYCLE.md](NATIVE_COMMAND_QUEUE_LIFECYCLE.md).


## 5G10.113 — alternate action mailbox and framing

REA+original-MIPS tests cover CD870->CE07C/CDF90->dispatcher/consumer,
outgoing header7, completion8 and original EF8DC/EFA80/EF910 framing/counter.
10 received+6 outgoing cases, busy/handshake/no replay, local FIFO preservation,
mailbox overwrite/truncation and96 counter cases PASS. Product unchanged;
transport/UI endpoints controlled, no network/game proof. Details:
[NATIVE_ALTERNATE_ACTION_DELIVERY.md](NATIVE_ALTERNATE_ACTION_DELIVERY.md).


## 5G10.114 — native draw movement and physical trigger subject

REA+original MIPS: BEBFC/BE2B8 request,CMD55/D4CBC consumer,DFAD0/DF934
Deck pop,E9E0C Hand append,DE644 word copy.192 consumer combinations,
40 producer cases,prevention/shortfall/property/redirect negatives PASS.
Watapon6092 group2 record and9A8BC/DF088 physical-key resolver:16 cases PASS.
Collector25 is prepared before movement, not arrival receipt; admission controlled.
No generic custom draw trigger/API added; product unchanged. Details:
[NATIVE_DRAW_TRANSFER_AND_SUBJECT.md](NATIVE_DRAW_TRANSFER_AND_SUBJECT.md).


## 5G10.115 — draw eligibility and native Watapon admission/prepare

Original65AE0->654B0->49520->678B8/6779C tested with real group2 row;
72 cases preserve event25/location16/key/payload and XOR effectiveplayer.
Shared5C4D8 prepare phases, exact0/1/FFFFFFFF returns and A8C30 callback
covered. Notification eligibility25 exhaustively limited to IDs4947/5404.
Lookup/gates/UI controlled; no custom Group1 draw trigger or game proof.
[NATIVE_DRAW_ADMISSION_AND_PREPARE.md](NATIVE_DRAW_ADMISSION_AND_PREPARE.md).


## 5G10.116 — real registry lookup and pending draw request insertion

48D74 binary search tested across65536 group/event/ID combinations; native
lookup bounds are last indices (765/455/176/214 actual rows). Group2/event35
routesgroup0.72 original49E40->admission->lookup->condition->49BB0 cases
and2 same-ID queue sequences preserve full24-byte context/key/payload.
No simulated lookup/insertion on this path; native resource/gate/zeroing imports
remain controlled. No new custom Group1 event or game proof.
[NATIVE_REGISTRY_LOOKUP_AND_DRAW_QUEUE.md](NATIVE_REGISTRY_LOOKUP_AND_DRAW_QUEUE.md).


## 5G10.117 — native serial0/1 fallback identity

DEDA4 real ID-table search:preferred side first,then other;lowest matching
index per side,no location/liveness proof.1024 direct searches+96 queue
cases and boundary/duplicate cases PASS.49E40/49BB0 can derive twice and
no-match0 may still insert under allowed gates. Rawplayer vs route-XOR
condition separated. No native permissive fallback adopted for custom identity.
[NATIVE_SERIAL_NORMALIZATION.md](NATIVE_SERIAL_NORMALIZATION.md).


## 5G10.118 — promoted draw entry to physical resolver

Actual49E40/admission/lookup/insertion->4DE54->49744->9A8BC/DF088
verified with two same-ID requests and separate keys/payloads.18 cases include
reorder between resolutions,missing/replaced cards,player routing and gates.
Four filtered4DF78 cases show at most one selected entry/call. Constructor/
queries/copy/filter predicate controlled; full scheduler/game not executed.
[NATIVE_DRAW_QUEUE_TO_RESOLVER.md](NATIVE_DRAW_QUEUE_TO_RESOLVER.md).


## 5G10.119 — original outer-frame selected stages

Real4BA48 frame prologue selects last activeentry, passes previouspointer;
stages5/6 ownership/phase/Watapon resolution linked to constructed queue.
12 two-entry cases+2 preflight negatives,101 pop/empty102/103 barrier/104
default PASS. Earlier0..4 and7..100 explicitly fixture-skipped;4AC60 outer
selector only statically inspected. No full scheduler or game/custom-event proof.
[NATIVE_DRAW_OUTER_FRAME_STAGES.md](NATIVE_DRAW_OUTER_FRAME_STAGES.md).


## 5G10.120 — active selector and prepare-result correction

Actual4AC60 stages0..3,real49690/49644/5C4D8/registry/condition:16
controller/route/cursor/outcome combinations+blocker+4 arranged handoffs PASS.
Caller treats prepare1 positively,FFFFFFFF negatively;111CB4 is not simply
busy.115 description corrected, native measured results unchanged. Initial
subtest stops3; natural extension below covers selected0..8.11..14/UI
acquisition/group0 scan remain unexecuted; no new Lua event.
[NATIVE_DRAW_ACTIVE_SELECTOR.md](NATIVE_DRAW_ACTIVE_SELECTOR.md).

120 natural extension:16 additional two-entry cases follow original0..8 with
actual cursor advance/keep-or-remove compaction/postprepare callback and
key/payload flags;stop11 or all-rejected exit. No cursor/terminal arrangement
in this extension. Action12 submission and blockers remain controlled;11..14
not executed. See NATIVE_DRAW_ACTIVE_SELECTOR.md natural-extension section.


## 5G10.121 — natural late-selector handoff to frame0

32 sourceplayer/routebit/turnplayer/outcome combinations follow original
selector0..8/11..15 to frame0 or all-rejected exit. Actual4A524/4A800
entry/earlyreturn; fixed routeword1 and controlled responsequery0. Field scan
turnplayer order separate from opposite/self response query order. Key/payload
preserved. No arranged cursor/terminal/frame phase in natural test.
[NATIVE_DRAW_NATURAL_HANDOFF.md](NATIVE_DRAW_NATURAL_HANDOFF.md).


## 5G10.122 — natural selector to first frame resolver

64 sourceplayer/routebit/turnplayer/outcome/Hand-order combinations connect
actual selector to actual4BA48 stages0..6,real dispatcher/Hand lookup,reach7
without arranged phases/cursor. Zero-target/source-unmarked path,controlled
66ED0/486FC/65BF0/constructor and other query/UI boundaries remain explicit.
All-negative exit andlast-retained key/payload/previouspointer verified.
[NATIVE_DRAW_NATURAL_FRAME_ENTRY.md](NATIVE_DRAW_NATURAL_FRAME_ENTRY.md).


## Continuation123–125: bounded original draw-frame cycle

Three steps completed:123 follows frame7 to100 (position16, group2, zero
targets, FC108=0);124 verifies busy/idle100->101 with original47D40 on
zero snapshots;125 executes native pop/restart1, remaining physical Hand
lookup, empty102 cleanup,103/104 completion and original outer pump4E0A0
through idle0. Four focused64-case matrices PASS; final sequential full
suite and make all PASS. Five HERO scripts remain staged.

REA original EU disassembly and instruction/field evidence are indexed in
[NATIVE_DRAW_COMPLETE_FRAME_CYCLE.md](NATIVE_DRAW_COMPLETE_FRAME_CYCLE.md),
with separate stage7/barrier documents. This is host execution of original
MIPS with controlled imports, not a complete native draw implementation or
PPSSPP proof. Constructor21BE4 remains a nonmutating capture; source,
preflight, query, UI, command, busy and snapshot endpoints remain controlled.
No new Lua API/event and no product C/header/assembly modification.
Next priority: replace controlled dependencies with evidenced native paths,
then extend independently proven event families; all-event/all-primitive
coverage remains incomplete. Reproduce with the four test_native_draw_*
completion/cycle wrappers listed in the linked document, then
`bash scripts/codex/run_checks.sh --full` and `make all` sequentially.


## Continuation126–129: four native dependencies integrated

Actual65BF0/49808 preflight,486FC bookkeeping,47BB0 with47A90/47B1C guards,
and66ED0 source policy now execute cumulatively in the bounded natural draw
outer-pump cycle.384 focused cycles and109 boundary cases PASS. The new
source-policy and snapshot cases include positive/negative branches, actual
packed writes and110454 side effect. Classification and rule-query providers
remain controlled; constructor does not mutate state. No new product C/Lua
API or game proof. Existing123–125 tests retain dependency level0 by default.
Detailed addresses/opcodes/callers, REA IDs, explicit remaining mocks and
reproduction: [NATIVE_DRAW_NATIVE_DEPENDENCIES.md](NATIVE_DRAW_NATIVE_DEPENDENCIES.md).
Final cumulative regression/build status is recorded in CODEX_PROGRESS.md.


## Continuation130–139: nine native query bodies and integrated state tests

Ten reverse steps completed,1810 focused scenarios PASS: global countE0F04,
first-indexE0988,per-player countE0C90,Hand predicate countEA298,position
filterDAF9C,occupied Monster countE2354,target/context maskDDB88,effective
field IDDF3F0,linked-record traversalDAB1C,then integration.64 natural cycles
and22 native snapshot/source integrations are part of that total. Distinct
return/filter/exclusion semantics and native ID branches are preserved;
count/index/mask/effective ID are not interchangeable with physical actor keys.

Detailed contract, addresses/opcodes/callers, counterexamples, controlled
providers, REA identities and reproduction:
[NATIVE_STATE_QUERY_HELPERS.md](NATIVE_STATE_QUERY_HELPERS.md).
Original DB/property leavesFC0F0/FC108/FC148/FC150/FC158 remain unresolved
libehsys imports; no provider among22 supplied PRXs. Exact NIDs recorded.
Constructor21BE4,UI/transport/busy/zero/copy remain controlled. No new product
C/Lua change or game proof; all-event/all-primitive coverage stays incomplete.
Cumulative full-suite/build result is recorded in CODEX_PROGRESS.md.


## Continuation140–149: constructor and protocol boundaries

Ten reverse steps,8744 focused scenarios PASS (8192 are the small1D54C
ID-domain test;552 cover other routes). Native slot policy/preference,physical
locator,constructor,side-inversion predicate,player flag writer/submission,
protocol15/16 receiver and action22 consumer tested. Integrated149 runs48
natural cycles with <=1 accepted request per independent case and16 controlled
constructor/record/receiver paths. Native action remains pending after G1 pump
idle0; this does NOT prove movement/source removal/Summon arrival.

Details,opcode/offset/caller evidence,positive/negative cases and REA IDs:
[NATIVE_CONSTRUCTOR_AND_PROTOCOL.md](NATIVE_CONSTRUCTOR_AND_PROTOCOL.md).
Provider leaves,transport/UI,busy and zero/copy remain controlled. No C/Lua
product change or new event/API;physical identity remains separate from IDs.
Next boundary is the pending-action consumer/movement state machine, not more
nominal frame completion tests. Full cumulative suite/build result in progress.


## Continuation150–159: native Hand-to-Monster memory transfer

Ten reverse steps,732 focused scenarios PASS. Actual pending scheduler20530
routes constructor kind3 to1F324; Special phases0/1/2 produce0x60/0x2D.
Native descriptor getter/copy/equality,Hand deletion/compaction,source wrapper,
Monster placement and actual0x2D consumerCC428 now execute with identity intact.
Integrated159 captures the native move packet,reindexes Hand,delivers it through
originalCD8C4/CC428 and verifies requested6092 key258/511 on field while the
other same-ID copy remains in Hand. Source count2->1 and descriptor shifts are
native mutations; final tail zero is performed by a controlled imported leaf.

Limits:CD700 enqueue/delivery,DB/UI/busy/zero/copy leaves remain controlled;
other emitted actions0x60/0x45 are not consumed. Stop at Special phase9,
before collector/G1 admission/0x200A0. No game or generic observer proof,no
public Lua/API or product C change. Same-controller Hand->Monster only.
Detailed offsets/opcodes/callers/REA/positive-negatives/reproduction:
[NATIVE_PENDING_MOVEMENT.md](NATIVE_PENDING_MOVEMENT.md).
Next priorities:phase9 admission,actual native FIFO ordering,other source zones.
Full cumulative regressions/build status is in CODEX_PROGRESS.md.

## Binary RE continuation160–179 (2026-11-18)

Twenty steps and1041 focused scenarios are documented in
[NATIVE_POST_MOVE_G1_AND_FIFO.md](NATIVE_POST_MOVE_G1_AND_FIFO.md) and
[report179](../STORICO/RAPPORTI_175.md#rapporto-5g10-179). Native FIFO/dispatch and commands
22/60/2D/45 now compose with five source arrays and original Special producer
into G1 pending insertion. Condition leaves D8914/B8C28 remain controlled; no
resolve,all-event coverage,Fusion/Ritual provenance or game proof follows.
Native array deletion,field admission,record queries and cleanup selection
were tested separately.169 adds a pointer-alias counterexample after GY/banish
compaction: controlled free receives the next/stale descriptor's matching
record. Preserve pointer ownership explicitly in future primitives; do not
label this a reachable game defect without caller and runtime evidence.
No product C/Lua changes. Current scope remains binary RE,not PPSSPP.

## Binary RE continuation180–183 (2026-11-18)

[NATIVE_G1_CONDITION_QUERIES.md](NATIVE_G1_CONDITION_QUERIES.md):542 focused
scenarios across side/rule gate D8914, original table lookup B8B58, query B8C28
and callback6550 B64DC, appender B88B4, and native G1 admission. Whole-function
D8914/B8C28 stubs removed from the183 path only; inner rule queries and imported
classification remain controlled. Counter restore is not buffer rollback;
saturation511 still writes cell511. Lookup sentinel65535 is index364.
No product C/Lua change, prepare/resolve or game proof. See progress for final
cumulative regression/build results. The179 five-source integration is retained
as its own test;183 extends the condition boundary rather than that entire FIFO.

## Binary RE continuation184–186 (2026-11-18)

[NATIVE_FIELD_RULE_G1_PROMOTION.md](NATIVE_FIELD_RULE_G1_PROMOTION.md):1504
focused cases execute E0C90/E0F04/DF3F0 inside original6550 condition and
admission,then promote two admitted copies with original4DE54. All48 record
bytes and distinct actor keys258/511 survive,same/different owners. A changed
terrain predicate is not rerun by this promotion;later checks remain unstudied.
Catalog FC150/FC108/FC0F0 imports remain controlled:stub jr-ra/nop is not the
provider. Rechecked22 local modules,no libehsys export. No ISO/EBOOT interaction.
No product C/Lua change,prepare/resolve or game proof. Final verification in
CODEX_PROGRESS.md. This is composition of known query/promotion bodies with the
new condition path,not first discovery of those functions.

187 adds30 direct originalA5A54 stage0–3 tests,total184–187=1534. Native
slot4 registry verified at VA1072A4/file107304. UI/selection/A300C controlled;
no actual scheduler entry or completed effect. See the same boundary report.

## Binary RE continuation188–191 (2026-11-18)

[NATIVE_SELECTION_OPERANDS_AND_FIFO.md](NATIVE_SELECTION_OPERANDS_AND_FIFO.md):
262 focused cases,original47820 ranked getter,A300C/A2E18 operand,C45C8
request,stage3 up to actualCD700 queue and470F0 initializer with B8BC8 query.
Getter miss returns one-past-count,notNULL. Context operands truncate low9 key
and low4 zone while packets retain low16;these helpers are not bounds-safe
custom API entrypoints. Ranking and UI replies remain test inputs. UI/catalog/
imported zero and F7468 remain controlled. No command29 consumer,actual movement
or completed effect proof. All four wrappers registered before full regression;
final status in CODEX_PROGRESS.md. Product C/Lua unchanged.

## Binary RE continuation192–195 (2026-11-18)

[NATIVE_COMMAND29_SOURCE_REORDER.md](NATIVE_COMMAND29_SOURCE_REORDER.md):136
focused cases execute full9-bit source lookup, GY/banish reorder with sidecar,
consumerD1D80 phases and native stage3->FIFO->dispatch29 composition. Source
counts stay unchanged;no banishment or completed effect proof. Earlier prose
using bits22..27/7bit was incorrect:shift18/24 extracts8bit,bits22..29;owner
bit13 gives9bit. Four added high-bit scenarios verify distinct references.
UI/notifies/imports remain controlled. A missing subject can still notify16,
so consumer is not sufficient validation for a future custom API. Final suite
status (including retained initial FAIL) is in CODEX_PROGRESS.md. Product C/Lua
unchanged; no PPSSPP within current binary-only scope.
