# Yu-Gi-Oh! GX Tag Force 1 EU — Phase 3 Reverse Engineering Handoff

Status: static reverse-engineering handoff  
Target: Yu-Gi-Oh! GX Tag Force 1 European PSP  
Goal: understand the native effect runtime deeply enough to later create new card effects without sacrificing vanilla cards.  
Important constraint: **do not create the custom test card yet**. Continue validating/learning first.

---

## 0. Target binaries and resources

Validated target binaries:

- `libduel_eng.prx`
  - SHA-256: `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`
- decrypted `EBOOT.elf`
  - SHA-256: `3f519d74348a1ec05c66c35624e00d7b2c56ab177cc29282ea4b8da085bb17b5`
- Italian card database `cardinfo_ita.ehp`
  - SHA-256: `92c8febd33f1f410d0be358ebf6f6d3c5ba1d8d6f5de3a51897bd03867bddbfa`

The current uploaded project ZIP also contains English/Italian card resources and artwork packages.

Existing consolidated Phase 1+2 document:
- `TF1_PHASE1_PHASE2_COMPLETE_SPEC_REV1_1.md`

Phase 2 should now be treated as operationally complete for card insertion/play/summon architecture. Phase 3 is about **native effect logic and callback ABI**.

---

# 1. Core architecture already established

The card is not one monolithic object.

```text
External Card ID
   |
   +--> EHP database
   |      CARD_IntID
   |      CARD_Prop
   |      CARD_Genre
   |      CARD_Pass
   |      localized text/index/sort
   |
   +--> artwork packages cardh/cardm
   |
   +--> native effect registrations in libduel_eng.prx
          |
          +--> main CardEffectEntry records
          |
          +--> secondary autonomous-policy tables
```

The Card ID is the numeric join key.

Main effect entry:

```c
typedef struct CardEffectEntry {
    uint32_t card_id;
    void *slot0;
    void *slot1;
    void *slot2;
    void *slot3;
    void *slot4;
} CardEffectEntry; // 24 bytes
```

Four main groups exist; selection is based on effect runtime context, **not card type**.

The lookup is at:

```text
libduel_eng 0x48D74
```

---

# 2. Current main-group interpretation

These names are operational, not original Konami symbols.

```text
group 0
  default / primary activation context
  strongly associated with ordinary Spell/Trap activation

group 1
  field-state/reveal/trigger context
  very strongly associated with formal Flip effects and state-sensitive monster effects

group 2
  special/off-field execution context
  explicitly used by monster effects activated from Hand
  also used by proxy/synthetic contexts such as Diamond Dude

group 3
  face-up field/manual monster effect context
  strongly associated with ignition/manual face-up effects
```

Important:
- same Card ID may have records in multiple main groups;
- groups are runtime effect modes/categories, not Monster/Spell/Trap classes.

---

# 3. Callback ABI — current best model

## slot0

Wrapper:

```text
0x49744
```

Operational signature:

```c
int slot0(EffectContext *current, EffectContext *previous);
```

Role:

```text
resolution coroutine
```

Return behavior:

```text
return 0     => resolution stage completed
return != 0  => keep/resume resolution state
```

Confidence: VERY HIGH.

---

## slot1

Wrapper:

```text
0x48F1C
```

Signature:

```c
int slot1(
    EffectContext *ctx,
    int player,
    int position
);
```

Role:

```text
candidate / target predicate
```

The engine uses it to enumerate player/position combinations and build selection masks.

Confidence: VERY HIGH.

---

## slot2

Wrapper:

```text
0x48ED0
```

Role:

```text
activation / trigger feasibility
```

Example:
- Pot of Greed / Graceful Charity shared callback `0x68F54`
  checks sufficient Deck cards.

For trigger effects, slot2 often explicitly checks `ctx.event_code`.

The exact meaning of its second parameter remains partly OPEN.

Confidence on role: VERY HIGH.

---

## slot3

Wrapper/state machine:

```text
wrapper      0x49644
state machine 0x2F5A4
```

Operational signature:

```c
int slot3(EffectContext *current, EffectContext *previous);
```

Role:

```text
cost / payment / pre-resolution preparation
```

Strong anchor:

```text
0x5C440
```

shared by Raigeki Break, Magic Jammer, Divine Wrath, Phoenix Wing Wind Blast,
Karma Cut, Tribe-Infecting Virus, etc.

This callback initiates discard-cost selection.

Important correction:
- slot3 itself does not necessarily wait until the selected card is physically moved;
- it may initiate a generic selection/payment state machine and return success.

Confidence: VERY HIGH.

---

## slot4

Wrapper/state machine:

```text
wrapper       0x496C4
state machine 0x2F6A4
```

Operational signature:

```c
int slot4(EffectContext *current, EffectContext *previous);
```

Role:

```text
target / operand / operation-context construction
```

Examples:
- `0xA4934` appends the acting player as a scalar operand.
- `0xA4330 -> 0xA4240` performs interactive target selection and persists CardRef(s).

Confidence: VERY HIGH.

---

# 4. slot3 / slot4 / slot0 lifecycle state machines

Each has its own 3-state mini state machine.

Conceptually:

```text
state 0  initialize
state 1  invoke callback
state 2  final notification/advance
```

For slot3/slot4:

```c
r = callback(ctx, previous);

if (r == 0)
    PENDING;

positive_result = (r > 0);
advance();
```

For slot0:

```c
r = callback(ctx, previous);

if (r != 0)
    remain/resume;

if (r == 0)
    resolution complete;
```

The engine therefore distinguishes:
- callback return value;
- outer lifecycle state.

---

# 5. EffectContext — current reconstructed layout

Size:

```text
0x18 bytes
```

Best current model:

```c
typedef struct EffectContext {
    uint16_t card_id;             // +0x00

    uint16_t source_event;        // +0x02
    /*
       bit 0      player
       bits 1..5  location
       bits 6..11 event/timing/execution code
       remaining packed context bits overlap byte-level fields
    */

    uint16_t runtime_flags;       // +0x04
    /*
       bit 0  slot4 completed positively
       bit 1  activation negated
       bit 2  effect suppressed
       bit 3  operation terminal / cleanup required
       bit 4  Fake Trap replacement marker
       bit 5  previous effect intercepted/replaced

       bits 6..14 source runtime serial
    */

    uint8_t cardref_count;        // +0x06
    uint8_t operand_count;        // +0x07

    uint16_t operand[5];          // +0x08 .. +0x10

    uint16_t overflow_base;       // +0x12

    uint32_t event_payload;       // +0x14
} EffectContext;
```

---

# 6. Packed EffectContext descriptor builder

Central builder:

```text
0x49BB0
```

It receives a packed 32-bit descriptor.

Verified bit layout:

```text
bits  0..15  Card ID
bits 16..20  location
bits 21..22  main group
bit      24  context flag
bits 25..30  event / timing / execution code
bit      31  player
```

Additional arguments:
- a 9-bit source runtime serial is written to `ctx+4 bits6..14`;
- the fourth argument is copied completely to `ctx+0x14` as `event_payload`.

This builder is one of the strongest anchors in the current model.

---

# 7. Location coordinate space

Current map:

```c
0x00..0x04  Monster Zones
0x05..0x09  Spell/Trap Zones
0x0A        Field Spell Zone
0x0B        Hand
0x0C        Fusion Deck
0x0D        Deck
0x0E        Graveyard
0x0F        Removed from Play
0x10        virtual / non-physical effect source
```

`0x0A = Field Spell Zone`
is VERY HIGH / effectively confirmed.

`0x10`:
- direct synthetic EffectContexts are constructed with it;
- physical-source cleanup paths skip it;
- best name: `VIRTUAL_EFFECT_SOURCE`.

---

# 8. CardRef format

A target reference is not just `(player, position)`.

Current bit layout:

```c
typedef uint16_t CardRef;

/*
bit 0       player
bits 1..4   live field position
bits 5..13  runtime instance serial (9 bits)
bits 14..15 generation/version tag
*/
```

The resolver validates serial + generation against the card currently occupying the slot.

Therefore if the original target leaves and another card later occupies the same slot, the saved CardRef becomes invalid.

This is the native identity/revalidation mechanism.

Confidence: VERY HIGH.

---

# 9. Operand storage and overflow

`EffectContext` stores five operands inline:

```text
+08
+0A
+0C
+0E
+10
```

Counts:

```text
ctx+6 = CardRef count
ctx+7 = total operand count
```

If index < 5:

```c
value = ctx->operand[index];
```

Else:

```c
value = global_operand_pool[
    ctx->overflow_base + index - 5
];
```

So TF1 supports more than 5 targets/operands.

`ctx+0x12` is an overflow-pool base/index, not a sixth operand.

---

# 10. Golden mechanical sample: Raigeki Break

Card ID:

```text
5544 / 0x15A8
```

Main package:

```text
slot0 = 0x7835C
slot1 = 0x59DF4
slot2 = 0x67844
slot3 = 0x5C440
slot4 = 0xA4330
```

Mechanically:

```text
slot2
  verify discard cost can be paid

slot3
  initiate discard-cost selection

slot1
  determine valid field targets

slot4
  interactive target selection
  save chosen CardRef into EffectContext

slot0
  recover saved CardRef
  revalidate target
  destroy target if still legal
```

This is the current golden sample for:
- legality;
- cost;
- target enumeration;
- interactive selection;
- persistent target reference;
- revalidation;
- resolution.

---

# 11. Discard vs Send-to-Graveyard

These are natively distinct semantics even though both can be:

```text
Hand -> Graveyard
```

Important wrappers:

```text
0xC37E8  Discard during effect resolution
0xC388C  Discard as cost/pre-resolution

0xC3B08  Send Hand -> GY during effect resolution
0xC3B18  Send Hand -> GY as cost/pre-resolution
```

Anchors:

- Kuriboh / Raigeki Break cost → `0xC388C`
- Magical Reproduction text "Send 2 Spell Cards..." → `0xC3B18`
- Card Destruction → discard-resolution path
- The Creator → send-resolution path

The central mover produces different event classes:

```text
semantic 1 -> event 0x1D = DISCARD
semantic 0 -> event 0x1E = SEND_TO_GRAVEYARD
```

Gameplay proof:
Dark World cards trigger only when:
- semantic event = DISCARD (`0x1D`);
- operation mode = effect resolution (`0`);
not when discarded as cost (`mode 1`).

So, for Hand→GY:

```text
operation_mode 0 = effect-caused transition
operation_mode 1 = cost/pre-resolution transition
operation_mode 2 = rule/maintenance discard
```

Mode 2 is anchored by end-of-turn hand-size enforcement.

---

# 12. Central field mover and destinations

Important path:

```text
0xCA1AC single target wrapper
   -> 0xCA0C0
   -> 0xC9D80
   -> 0xC9564
   -> CMD 0x40
   -> handler 0xCF91C
```

Important correction:
`CMD 0x40` is NOT unreferenced and is NOT simply DESTROY.

The old command-catalog conclusion that it had no producer is REJECTED.

Best operational interpretation:

```text
FIELD_CARD_TRANSITION_WITH_DEST_REASON
```

Destination values:

```text
0x0B Hand
0x0C Fusion Deck
0x0D Deck
0x0E Graveyard
0x0F Removed from Play
```

Deck insertion:

```text
Deck + flags 0          -> top of Deck
Deck + flags 0x800000   -> bottom of Deck
```

Anchors:
- Back to Square One → top
- Spiritual Wind Art - Miyabi → bottom

---

# 13. Transition flags / semantics

Current strong anchors:

```text
0x000002  destruction semantics
0x000008  modifier for destruction caused by negate/counter handling
0x001000  Tribute / Release
0x040000  controller/side transition-related modifier
0x800000  Deck-bottom insertion modifier
```

Example:

```text
0x0A = 0x02 | 0x08
```

is used by:
- Magic Jammer
- Seven Tools
- Solemn Judgment
- Horn of Heaven
- Magic Drain
- My Body as a Shield
- Herald Green/Purple
- etc.

So `0x08` should NOT be called "NEGATE" by itself.
It modifies the resulting destruction/transition after negation.

---

# 14. EffectContext lifecycle flags

Current best operational mapping:

```c
0x01  slot4 positive completion
0x02  activation negated
0x04  effect suppressed
0x08  operation terminal / cleanup required
0x10  Fake Trap replacement
0x20  previous effect intercepted/replaced
```

Causal relation:

```text
activation negated
    bit1
      ↓
effect suppressed
    bit2
      ↓
operation terminal
    bit3
```

But implication is one-way:
- bit3 can be set without bit2;
- bit2 can be set without bit1.

## bit4 / 0x10

Card ID 4696 is Fake Trap.

Fake Trap sets bit4 on the previous EffectContext.

The central field-destruction filter then:
- protects other Trap Cards;
- leaves Fake Trap itself eligible for destruction.

Operational name:

```c
CTXF_FAKE_TRAP_REPLACEMENT = 0x10;
```

VERY HIGH.

## bit5 / 0x20

Set by cards such as:
- Spell of Pain
- Barrel Behind the Door
- Trap of Board Eraser
- Dark Deal
- Ring of Defense

It marks interception/replacement of the previous chain link.

---

# 15. Main mechanical vs secondary autonomous-policy architecture

Critical correction to Phase 2:

The secondary tables are not part of effect resolution.

They are action-selection policy surfaces behind autonomous control.

Control-mode analysis:

```text
control_mode[player] == 1
    -> autonomous selection path
    -> secondary table scans

other mode
    -> interactive/input path
```

This was verified for:
- g0
- g1
- state-table paths containing g2/g3/g4/g5/g7
- g6 as extension/fallback

Therefore:

```text
main slot0..4
    = mechanical effect contract

secondary.g0..g7
    = autonomous action-selection / policy surfaces
```

Use the term **autonomous**, not necessarily `AI`, because the original symbolic enum is unknown.

For a human-playable custom effect, main callbacks are the key mechanical requirement.
Secondary policy is relevant for CPU/partner/autonomous behavior.

---

# 16. Action namespace — latest map

```text
0   Attack
1   internal selection/resource interaction — exact name OPEN
2   self Special Summon
3   Activate
4   Normal Summon
5   Flip Summon
6   Monster Set
7   Spell/Trap Set
8   Change Battle Position variant A
9   Change Battle Position variant B
10  Surrender
```

Action 0 is resolved through the battle state machine rather than the generic action executor.

Action 10 is anchored by the message:
"Puoi arrenderti dall'inizio del 10° turno."

---

# 17. Phase enum

Directly confirmed:

```c
0 Draw
1 Standby
2 Main Phase 1
3 Battle
4 Main Phase 2
5 End
```

The six `SET_PHASE_*` wrappers pass literal values `0..5` to the same central routine.

---

# 18. Event/timing/execution protocol

Important conceptual correction:

The 6-bit field in `EffectContext` is broader than "trigger subtype".

Best model:

```text
event / timing / execution-context code
```

It can represent:
- queued gameplay trigger;
- phase timing;
- direct battle execution context;
- synthetic/proxy execution mode.

---

# 19. Three EffectContext creation paths

## A. queued normal event

```text
gameplay operation
  -> A9E94(event,payload)
  -> global FIFO/batch
  -> 0x49ECC / matcher
  -> slot2 (+ slot1 feasibility)
  -> 0x49BB0
  -> EffectContext
```

## B. direct context

Some battle states build EffectContexts directly via `0x49E40`, bypassing the event FIFO.

Important example:
- event `0x15`.

## C. synthetic/proxy context

Card-specific machinery creates an artificial descriptor.

Important example:
- Diamond Dude `0x23`.

---

# 20. Event FIFO / batch

`A9E94(event_code, payload)` is an enqueue operation.

Current model:

```c
struct EventBatch {
    uint32_t count;
    uint8_t  event[32];
    uint32_t payload[32];
};
```

Observed:
- max 32 events;
- insertion order matters;
- for one candidate source, matcher scans events in order;
- the first event accepted by normal eligibility wins for that pass.

`0x49ECC` does not enumerate all cards globally.
It receives a concrete candidate source and tries it against the current event batch.

---

# 21. Two EffectContext lists

`0x49BB0(mode, ...)` selects one of two arrays:

```text
mode 0
base  0x10C9E0
count 0x10CE70

mode 1
base  0x10CCE0
count 0x10CE60
```

Distance:

```text
0x300 = 32 * 0x18
```

Therefore:

```c
EffectContext list0[32];
EffectContext list1[32];
```

Current operational meaning:

```text
list0 = pending / eligible effect contexts
list1 = active Chain / effect stack
```

`0x4DE54` promotes/copies contexts from list0 to list1 and compacts list0.

The resolution state machine works on list1 and obtains:

```text
current
previous = current - 0x18
```

This directly explains the callback ABI second parameter.

Confidence:
- list1 active chain/effect stack: VERY HIGH
- list0 pending/eligible queue: STRONG/VERY HIGH

---

# 22. Event map — current working specification

## Phase timing

```text
0x00  no specific event / ordinary manual activation context   STRONG/VERY HIGH
0x01  Draw Phase timing                                      VERY HIGH
0x02  Standby Phase timing                                   VERY HIGH
0x03  Main Phase end — early window                          STRONG
0x04  Main Phase end — final window                          STRONG
0x05  End Phase timing                                       VERY HIGH/working
```

`0x03` and `0x04` are NOT Main1 vs Main2.
Both can occur in phase 2 or phase 4.

---

## Successful Summons

```text
0x06  Normal Summon successful
0x07  Flip Summon successful
0x08  Special Summon successful
```

Strong anchors:
- Trap Hole accepts 0x06/0x07.
- Torrential Tribute accepts 0x06/0x07/0x08.

---

## Field state

```text
0x09  Monster Set / turned face-down
0x0A  Spell/Trap Set
0x0B  Battle Position Changed
0x0C  Monster Revealed Face-Up
```

`0x0C` is separate from successful Flip Summon (`0x07`).

---

## Battle

```text
0x0D  Damage Calculation
0x0E  Battle Damage Pending / before LP subtraction
0x0F  Battle Damage Applied
0x10  Effect Damage Applied
0x11  LP Gained / Recovered
0x12  Attack Declared
0x13  Battle Step
0x14  Damage Step Started
0x15  battle-specific reveal/face-up effect processing context — exact name OPEN
0x16  Monster battle-destroyed and sent
0x17  Battle Phase Ending
```

---

## Relation / movement

```text
0x18  Equip / card relation established
0x19  Draw
0x1A  Card added/returned to Hand
0x1B  Field card left Field
0x1C  Deck -> Graveyard
0x1D  Discard
0x1E  Send to Graveyard
```

Important correction:
old label `0x1C = moved to Deck` is REJECTED.
Central event→DLG switch identifies it as Deck→Graveyard.

---

## Summon-attempt / negation windows

```text
0x1F  Normal Summon attempt / negation window
0x20  Flip Summon attempt / negation window
0x21  Special Summon attempt / negation window
```

Anchors:
- Solemn Judgment
- Horn of Heaven
- Forced Back

These are distinct from successful Summon events `0x06..0x08`.

---

## Direct/synthetic contexts

```text
0x22  forced-activation context, anchored by Decoy Doll
0x23  Diamond Dude proxy/no-normal-activation context
0x24  Deck-state update/invalidation queued event — exact semantics OPEN
```

---

# 23. Central event → DLG switch

Important address:

```text
0xAA9B4
```

It maps events roughly in range `< 0x22` to generic duel messages.

This independently confirmed many semantics.

Examples from Italian DLG:

```text
Draw Phase
Standby Phase
Before end of Main Phase
Monster Set
Damage Step started
battle position changed
monster revealed face-up
Battle Step
attack declared
battle-destroyed monster
monster equipped
draw
returned to Hand
Deck -> Graveyard
discard
send to Graveyard
```

Events `0x22+` do not use the same ordinary generic-message path.

---

# 24. Battle damage payload

Events `0x0E` and `0x0F` use the same payload format.

Current model:

```c
typedef struct BattleDamagePayload {
    uint32_t damage          : 16;

    uint32_t attacker_player : 1;
    uint32_t attacker_pos    : 4;

    uint32_t defender_player : 1;
    uint32_t defender_pos    : 4;

    uint32_t reserved        : 6;
} BattleDamagePayload;
```

Anchor:
- Nutrient Z.
- battle state producer.

`0x0E` and `0x0F` differ by timing, not payload format.

Direct-attack target sentinel:
- current strong hypothesis: `5`
- not yet frozen.

---

# 25. FIELD_CARD_LEFT_FIELD payload (`event 0x1B`)

Current decoded fields:

```text
bits  0..8   runtime serial
bit      9   player
bits 10..13  original field position

bit     14   state metadata             OPEN
bit     15   DESTROYED                  CONFIRMED
bit     16   zero in observed producer
bit     17   state metadata             OPEN
bit     18   ownership/side metadata    OPEN

bits 19..22  destination                CONFIRMED

bit     23   negate/counter-destruction modifier  VERY HIGH

bits 24..31  zero in observed producer
```

Independent UI-reader proof:
- bit15 => "cards on Field destroyed";
- otherwise destination 0x0E => sent to GY;
- destination 0x0B => returned to Hand.

---

# 26. event `0x15` — latest state

Important correction:
`0x15` is NOT a normal queued event produced by `A9E94`.

True producer:
- Battle state machine;
- direct packed EffectContext construction;
- descriptor constant includes:
  - main group 1;
  - event code `0x15`.

It is produced in the battle handler around:

```text
0x35858 ... 0x364AC
```

after Damage Calculation-related processing and before the next battle state.

Before constructing it, the engine calls:

```text
PRX 0xFC1C0
 -> EBOOT 0x491B8
```

This classifier returns:

```text
0
1
2
```

Current classification semantics:

```text
return 1
  = formal Flip Effect Monster
```

This is VERY HIGH / effectively confirmed by Nobleman of Crossout:
its extra behavior only occurs if `FC1C0(target) == 1`,
matching the text "if the monster is a Flip Effect Monster".

`return 2`:
- still considered reveal/face-up-sensitive by battle paths;
- NOT considered formal Flip Effect by Nobleman;
- contains special lifecycle/reveal/state-sensitive monsters.

Current operational interpretation:

```text
class 1 = formal Flip Effect Monster
class 2 = non-Flip reveal/face-up lifecycle special class
```

Class 2 exact canonical semantics remain OPEN.

Best current interpretation of event `0x15`:

```text
battle-specific post-Damage-Calculation
reveal/face-up effect-processing context
```

Cyber Jar and Fiber Jar check `ctx.event_code == 0x15`
inside their slot0 resolution to perform extra battle-state repair after their massive field changes.

This is NOT their initial activation trigger.

Confidence:
- direct battle context nature: CONFIRMED
- exact semantic name: STRONG / nearing VERY HIGH

---

# 27. event `0x22` — forced activation

Direct context, not normal queued event.

Anchor:
- Decoy Doll.

Decoy Doll forces a face-down Trap to activate even outside normal timing.

Its slot0 constructs a new EffectContext for the target Trap with:

```text
event_code = 0x22
```

and inserts it directly into the active effect path.

Therefore:

```c
EVENT_FORCED_ACTIVATION_CONTEXT = 0x22;
```

is a strong operational name.

Need still verify reuse outside Decoy Doll.

---

# 28. event `0x23` — Diamond Dude proxy execution

Anchor:
- Destiny HERO - Diamond Dude.

Synthetic context:

```text
location   = Graveyard (0x0E)
main group = 2
event      = 0x23
```

Many slot2/slot3 callbacks bypass ordinary activation/cost handling when event/context code is `0x23`.

Best current meaning:

```text
proxy / no-normal-activation execution context
```

Diamond Dude is the only explicit static producer found so far,
though dynamic propagation may exist.

---

# 29. event `0x24` — latest state

Important methodological correction:
do not mix:

```text
A9E94(code,payload)            queued event
48508/48574/48688(index,...)  occurrence/state counters
F7588(code,...)               notification/protocol commands
```

The same numeric constant may exist in all three namespaces.

True queued `A9E94(0x24,0)` producers exist.

Observed properties:
- payload zero in found producers;
- appears after Deck/Fusion-Deck content/order changes;
- examples involve Foolish Burial, Nobleman, Fiber Jar, Reload,
  Pot of Avarice, top/bottom Deck operations, etc.;
- ordinary event→DLG switch does not handle it;
- among all 476 distinct main.slot2 callbacks, no callback was found
  explicitly comparing `ctx.event_code == 0x24`.

Important:
the FIFO consumer does NOT filter out codes >= 0x22,
so `0x24` technically passes through the standard matcher.

Current best interpretation:

```text
DECK_CONTENT_CHANGED / DECK_STATE_INVALIDATION pulse
```

rather than a normal card-specific trigger.

Confidence:
- queued event exists: CONFIRMED
- Deck-state relation: STRONG/VERY HIGH
- exact semantic name: OPEN

Current unresolved check:
determine whether `A9E94(0x24)` is emitted only on true shuffle branches
or unconditionally after broader Deck mutations.

Do NOT call it SHUFFLE yet.

---

# 30. Secondary autonomous-policy tables

Latest correction should be carried into all future work:

```text
secondary tables are NOT required for the mechanical resolver.
```

They are behind autonomous selection paths.

Therefore, when studying Phase 3 mechanics:
- prioritize main slots;
- treat secondary tables as autonomous decision policy;
- do not infer mechanical legality from strategic heuristics inside secondary callbacks.

Example:
Raigeki Break secondary handler contains board-evaluation logic,
which would be inappropriate as human activation legality.

---

# 31. PRX expansion constraints already discovered

Do not generate code yet, but preserve these constraints.

Loaded file-backed region ends around:

```text
VA 0x10C080
```

but current LOAD `p_memsz` extends to approximately:

```text
VA 0x112910
```

So:

```text
0x10C080 .. 0x112910
```

is existing runtime/BSS/global space.

Do NOT append new code immediately after the last current file-backed byte.

Conservative future new-code VA:
approximately aligned after old `p_memsz`, e.g.

```text
0x112920
```

Possible conservative strategy:
- materialize the existing BSS gap as zero file bytes;
- place new code/data after old `p_memsz`;
- increase existing LOAD `p_filesz/p_memsz`;
- move non-loaded ELF metadata later in the file;
- preserve all vanilla VAs.

No custom card code has been generated yet.

---

# 32. MIPS relocation requirements for future work

Observed PRX relocation types:

```text
R_MIPS_26
R_MIPS_HI16
R_MIPS_LO16
R_MIPS_32
```

Future requirements:

```text
new jal                -> R_MIPS_26
new callback pointer   -> R_MIPS_32
new lui/lo address     -> HI16 + LO16 pair
```

The module does not rely on `$gp` in the relevant observed effect code;
direct `jal` calls are common.

New code around `0x112920` remains inside the same 256 MB MIPS jump region.

Hardware-PSP relocation compatibility strategy remains OPEN and should be validated before real patching.

---

# 33. Important corrections / rejected old interpretations

Do not reuse these old conclusions:

```text
main groups = Monster/Spell/Trap
    REJECTED

secondary tables = required mechanical effect registrations
    REJECTED
    current: autonomous action-selection policy surfaces

CMD 0x40 = unreferenced
    REJECTED

CMD 0x40 = Destroy
    REJECTED
    current: generic field-card transition primitive

0x1C event = moved to Deck
    REJECTED
    current: Deck -> Graveyard

0x15 = generic Flip event
    REJECTED
    current: direct battle-specific effect-processing context

0x17 = generic protection/interception
    REJECTED false positive
    current: Battle Phase Ending

0x24 = Shuffle
    NOT PROVEN / do not use

location 0x10 = simulation slot
    REJECTED
    current: virtual/non-physical effect source
```

---

# 34. Recommended next reverse-engineering steps

Continue validating. Do NOT create the custom card yet.

Priority order:

## A. Finish `event 0x15`

1. classify all cards returning class 2 from `EBOOT 0x491B8`;
2. locate callers that distinguish `==1` from `==2`;
3. determine the exact semantic rule for class 2;
4. then freeze a final name for event `0x15`.

Goal:
understand exactly why the battle path accepts both class 1 and class 2.

---

## B. Finish `event 0x24`

1. inspect all five true `A9E94(0x24,0)` producers;
2. determine whether publication is:
   - unconditional after Deck mutation;
   - only after shuffle;
   - after any content/order invalidation;
3. identify whether generic slot2 callbacks can respond to it indirectly;
4. trace what engine state is recomputed after it.

Do NOT call it SHUFFLE unless producer branching proves that.

---

## C. Normalize remaining event namespace

Still useful to verify:
- exact role of event `0x00` as no-specific-event/manual activation context;
- exact End Phase code `0x05` from producer + DLG;
- whether `0x22` is reused outside Decoy Doll;
- direct-attack target sentinel (current strong candidate: `5`).

---

## D. Complete `FIELD_CARD_LEFT_FIELD` payload

Still OPEN:
- payload bit14;
- payload bit17;
- payload bit18.

Use:
- ownership-changing effects;
- face-up/down state transitions;
- control-change scenarios;
- destroy vs non-destroy transitions.

---

## E. Broaden transition flags

Need reliable anchors for:
- battle destruction;
- effect destruction;
- tribute;
- discard/send;
- return;
- banish;
- control transfer;
- Deck top/bottom;
- any ownership/temporary-relocation flags.

Keep destination, semantic event, operation mode and transition flags separate.

---

## F. Delay code generation

Before custom MIPS, still validate:
- exact import-stub ABI for helpers that a new callback would call;
- PRX relocation extension compatible with real PSP loader;
- safest expansion of main effect tables and counts;
- exact callback package required for the first custom effect.

No code generation yet.

---

# 35. Suggested next golden samples

After event normalization, useful vanilla effects:

## Nobleman of Crossout
Excellent for:
- formal Flip classifier;
- banish;
- set-card target handling;
- Deck search/removal implications.

## Decoy Doll
Excellent for:
- event `0x22`;
- forced activation;
- direct insertion of another card's EffectContext.

## Cyber Jar / Fiber Jar
Excellent for:
- event `0x15`;
- massive field/deck reconstruction;
- battle-state repair after disruptive effects.

## Dark World family
Excellent for:
- discard vs send;
- effect-caused vs cost-caused transitions;
- event payload/operation-mode semantics.

## Appropriate / Forced Requisition
Excellent for:
- event payload consumers;
- Draw `0x19`;
- Discard `0x1D`.

---

# 36. Current high-level Phase 3 model

```text
GAME STATE OPERATION
      │
      ├── queued event
      │       ↓
      │    Event FIFO
      │       ↓
      │    candidate source
      │       ↓
      │    slot2 / slot1 feasibility
      │       ↓
      │    pending EffectContext
      │
      ├── direct battle context
      │
      └── synthetic/proxy context
              ↓
        ACTIVE CHAIN STACK
              ↓
      current / previous context
              ↓
          slot3 cost/prep
              ↓
          slot4 targets/operands
              ↓
          slot0 resolution
              ↓
     primitive engine operations
              ↓
     new gameplay events produced
```

This is currently the best working model of the native TF1 effect engine.

---

## Final instruction for the next chat

Continue static reverse engineering from this point.

Do **not** restart Phase 1/2.
Do **not** assume old rejected labels are still valid.
Do **not** create the custom card yet.

The immediate next target is:

```text
1. finish class 2 of EBOOT 0x491B8 / event 0x15
2. finish producer semantics of queued event 0x24
3. then update the Phase 3 event-system specification
```
