> CORREZIONE 2026-10-18: le affermazioni precedenti su BEFF4 come flag
> di costo sono invalidate: forza BANISH. Inoltre il getter Monster-only
> rendeva vuoti i batch S/T. Evidenza e correzioni: expansion_two_abi.md.

# Extended mixed bundle — EU ABI evidence, 2026-10-17

Profile extended_mixed_probe;13 IDs4344..4350,4507,4930,5648,5649,6420,6599.
All are diagnostic programs with original main-group admission retained.
All paths of this new artifact are LIVE PENDING, not certified by host tests.

## Four native turn policies

C04EC(player,policy,lifetime,value) addresses player record position11.
Cost Down5575 producer8BCA0 passes class1,value0. Hand Level consumerEA128
finds5575 at player11 and subtracts2 with minimum1; EEC34 also covers the
field-side Level layer. API intentionally names the Hand use needed by probe;
native policy applicability is retained and not limited by an invented hook.
No original discard cost is imposed by this effect adapter.
Threatening Roar6278 producer8D010 uses class1,value0; E5AD8 checks6278 in
attack declaration legality. Thunder of Ruler5616 uses the same producer;
31E50 checks5616 in Battle Phase admission. These are different native gates,
not individual-Monster attack immunity. Both probes affect their controller
and should be activated before Battle Phase.
Cold Wave5127 producer878F8 uses player0,class17,value0. DE450 recognizes
its global lock;30380 adjusts action availability. Preserve native expiry,
Spell/Trap Set/activation restrictions and exceptions; class17 is NOT class1.
No source record is attached to Anima; leaving the field does not remove lock.

## Bulk field operations

Original4910 resolve81EB0 obtains a field mask and calls CA5FC(ctx,mask).
Original destruction resolver7837C calls CA0C0(ctx,mask). Masks use bit
position+16*player. CA5FC enters C9D80 with destination11/flags0, CA0C0 with
14/flags2. C7A50/C77F4 revalidate the batch through native per-card legality;
C9D80 keeps original batch/replacement processing. Public wrappers build
only occupied Spell/Trap/Field positions5..10, both players. They exclude
only a currently revalidated physical resolving source, not a stale slot.
No loop of individual movement commands, success count, or universal
simultaneity promise is substituted for the native batch protocol.

## Source Attribute choice

Homunculus6203 resolve9BE8C requests2DFDC(controller,sourceID,1,
0xFF xor currentAttributeBit). Phase7F reads111D1E and queues
C4E64(player,position,attribute), then C14B4(player,position,6203,3,stamp).
Stamp is111C5C. EF590 class3 consumer recognizes policy6203, compares stamp
and reads stored field attribute; it does not require the source name6203.
Adapter re-captures source card ID/serial on each phase, rejects facedown,
changed identities, invalid result and zero stamp. No fake context/cardID.
Native UI, including CPU and available labels, is retained. Native class3
lifetime applies while the record remains applicable; not End Turn.

## Hand Level

Level Conversion Lab6361 producer9E0B8 queues C04EC(0,6361,1,
serial | level<<12). Consumer E9FCC matches low12 physical serial and
extracts high nibble Level; it is not keyed by current Hand index or name.
API validates selected Hand location, bounded count, split descriptor serial,
Monster property and Level1..12. No die/destruction branch is inherited.
White Magician probe pays1 native counter, remains on field, selects Hand
Monster and sets4. Native Level layers, including concurrent Cost Down, can
interact; test separately before testing combinations.

## Fusion Deck movement

Dogra4512 at7C720 reads selected Fusion card and calls BF298(player,id,0,0).
BF428 reconstructs physical serial and calls BEFFC(player,serial,0).
BEFFC checks FC1C8 to select native source12 for Fusion instead of13 forDeck.
New helper directly queues that serial-bound command after selected
Fusion Deck location/count/descriptor checks. Fusion -> GY is not a proper
Fusion Summon and does not grant revival eligibility. Chainsaw battle
trigger hosts this test; no old draw/inspection payload.

## Opponent destination recruit

219D8(destination,descriptor,face,position,flags) allocates destination via
E2D00 and packs face atbit5/position atbits6..7. Use(1,1,0) for face-up
Defense, unlike previous facedown test(0,1,0). Descriptor preserves ownership.
Candidate authoring now has opponent_destination default0. Actual destination
is passed to standard authorization and free-zone gates, separately from
source pool. get_selected_off_field_card re-resolves serial; dispatch helper
rechecks count, descriptor, Monster and destination gates. Own Deck only.
Generic optional5C4D8 replaces recruiter's5DB3C, whose gate tests OWN field.
Native Tomato battle-GY trigger still admits the effect. Phase80 queues,
7F shuffles original Deck owner; scratch operand4 holds only a tagged player,
never a borrowed pointer. No arbitrary summon authorization is added.

## Secondary policies and evidence limits

Two group6 alternatives only:5648/5649 require1 source counter, neither
self-releases. Opaque policy context remains distinct from EffectContext;
real source ID/serial is captured and checked. Native automatic counters stay.
Other939 secondary rows untouched. Same unload lifecycle as mixed_monsters.
583 new static instruction anchors plus104 Deck cost/hidden-banish anchors.
Host tests cover policy dispatch/lifetimes, invalid players, field masks and
source exclusion, Attribute suspension/source invalidation, serial guards,
Fusion/Hand movement, candidate destination, opponent capacity rejection,
optional statuses and single shuffle after yield. Not proof of native UI,
CPU, turn expiry, replacement exceptions, battle triggers or all card effects.
