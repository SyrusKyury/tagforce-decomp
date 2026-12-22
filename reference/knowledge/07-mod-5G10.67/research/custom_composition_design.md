# Custom composition probe — 2026-10-18

User steering: keep the same13 card IDs, preserve3 corrections, replace10
native-effect copies with authored compositions and configurable parameters.
Profile custom_composition_probe. No generic-completeness or new live claim.

## Added authoring surface

Tf1TokenBatchPlan: count1..5, own/opponent destination, face-up Attack/Defense,
effective ATK/DEF0..32767. Uses native Sheep base5369 (base0/0), then custom
class3 stat modifiers. Names, race, Attribute and native Token restrictions
are inherited from Sheep, NOT configurable. Plan must remain unchanged across
resumes. It is not an arbitrary Token definition or permanent base-stat edit.
All5 inline scratch cells reserved, no selected operands. Native batch remains
open while one creation is queued per7F, resumed7E. A preexisting occupancy
mask avoids buffing an old same-name Token. Exactly one new Sheep slot must
be visible; capture its physical identity and let stat API revalidate it.
Ambiguous/new non-Sheep arrivals abort/close without rollback. This infers the
single arrival from the isolated native batch; it cannot prove command-origin
identity if another same-name Sheep replaces it in that previously empty slot
before observation. No general creation-event payload API is claimed.

Tf1CountStatPlan: independent zone/player/coefficient for ATK and DEF, plus
recipient side. Counts are bounded native counts, products checked with64-bit
arithmetic, class2 modifiers on live face-up Monsters. Snapshot at resolution,
NOT a continuously reevaluated aura. No dynamic duration or stat layer bypass.

Five resumable procedures reserve scratch operand4 and never retain pointers:
- selected Hand banish -> yield -> same serial still banished -> configured draw;
- selected GY recovery -> yield -> same serial in Hand -> opponent random discard;
- physical source GY recovery -> yield -> same source in Hand -> standard
  face-down Defense Special Summon from Hand (new typed source API);
- living source forced Defense -> yield -> same face-up source in Defense ->
  opponent mill1+min(3,current own Hand count). Already-Defense also satisfies
  the STATE condition; not proof that a position change happened;
- own Deck Spell Set -> yield -> selected serial present face-down in own S/T
  zone -> configured count-stat formula; shuffle searched Deck once regardless
  of later arrival failure after initial Set dispatch.
These prove observed destination/state at continuation, not a universal event
receipt, atomic transaction, 'then' scheduler or rollback system. If the card
has already left that state before observation, the followup is omitted.

Added get_named_card_count_in_zone uses native FC148 name equivalence and
bounded source count. Anima declares a name then computes opponent mill from
matching copies in own GY; it does not copy Archfiend Oath or native search.
New source-Hand summon revalidates cardID/serial/current Hand, Monster property,
player permission/capacity and standard Hand summoning gate. No fake CardRef.

## Card-level custom logic

Curry selects a Fusion copy then rolls die;1..2 sends that selected copy to GY,
3..6 Special Summons it ignoring card conditions, not a proper Fusion Summon.
White stores its actual1..3 counter payment before selection and applies
150*N ATK /250*N DEF at resolution; does NOT recompute N from a changed field.
Its secondary gate mirrors the same face-up own Monster count capped3.
Black pays1 and applies100*opponentHand ATK and75*ownGY DEF area snapshot.
Sega checks living source/state after battle. Tomato checks selected Spell's
physical arrival before area DEF150*ownHand snapshot. Custom recipes are
combinations of SDK primitives; not ten entirely new engine mechanics.

Dian4348, Scintille4349 and Insetto4507 programs are byte-for-byte identical
to expansion_two corrected sources. No native-policy copier on other10 slots.
The earlier wrappers for Ojama Trio, native name lock,400 direct attack etc.
remain in the library as explicitly narrow policies, not active test payloads.

## Evidence

Full host suite, actual API named-count and source-Hand summon tests, Token
single-arrival/old-copy/ambiguity tests, observed movement/state failure paths,
overflow checks, shuffle-once guards and actual White cost/resolve/secondary
policy test PASS. Original native audits: turn_procedures1173 anchors and
expansion_two726 anchors PASS (counts can overlap). Existing stat bridge/ABI
checks remain in host suite. PSPDEV build PASS; live ALL13 pending.
Native addresses remain private; only existing audited creation, movement,
stat and input backends are composed. No new machine-code patches.

Not delivered: arbitrary Token names/race/Attribute, two-of-three custom-text
menus, continuous new auras, arbitrary delayed scheduling/durations, complete
Fusion/Ritual/material procedures or universal success/failure notifications.

Parameterized Token host verification includes own2 Attack1100/700 and
opponent2 Defense500/900 with the actor's field full. Actor permission is
checked separately from destination capacity, so an opponent placement does
not require a free actor slot. These are host cases, not two live confirmations.
Variable counter cost storage is encapsulated in public composition helpers;
card programs do not read/write its private scratch marker directly. The actual
White program and secondary policy are linked with those actual helpers in
the host test, including field change between payment and resolution.


## Feedback live custom_composition — 2026-10-18

PRX SHA256 0b3a5a5dcdc8dd5065327257be2435c0158a5a3c5352190203c60a30c2b14808.
Utente conferma i percorsi Dian, Scintille, Mangia-Uomini, Hinotama, Pozione,
Kozaky, Curry, Anima, Nero, Bianco e Sega. Cura crea due Token ma coperti in
Difesa e0/0, anziché scoperti Attacco1100/700. Pomodoro esegue il Set ma
non applica il bonus. Non promuovere questi ultimi due come riusciti.
Causa Cura: wrapper passava219D8(dest,descriptor,!attack,1,1), invertendo
faceUp e battlePosition. Corretta chiamata a(1,!attack,1); host stub precedente
aveva gli stessi nomi invertiti e quindi non intercettava il difetto.
Pomodoro richiede diagnosi del seguito condizionale, non del solo Set.
