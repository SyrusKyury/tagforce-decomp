# Expansion two — 2026-10-18, EU ULES00600

13 existing carriers unchanged. Three corrections and ten new payloads.
All new-artifact paths remain LIVE PENDING. Audit726 original instruction/data
words, exact original module hash pinned in expansion_two_abi.json.

## Invalidated claims and three repairs

The preceding description of BEFF4's fourth BEC04 parameter as a cost flag was
WRONG. BEC E0..F4 explicitly sets destination15 when that parameter is nonzero,
14 otherwise. BEFF4 passes1, BEFEC passes0. Native cost5E01C is top-Deck BANISH
payment, not proof of mill payment. Previous host test mirrored the wrong
semantic interpretation. Preserve BEFF4 under cost_banish_top_deck; actual
cost_mill_top_deck now calls BEFEC during prepare_cost, not forced-banish path.
Preflight condition_can_mill_top_deck_cost verifies count, each nonempty top
entry and D87B8(serial) before dispatch. D87B8 checks D8700 replacement flags,
card type and serial ownership. A send-to-GY payment is infeasible if any of
its cards would be redirected. This is payment-stage dispatch, NOT a claim of
a universal native 'cost' event bit or refund/transaction implementation.
Dian requires4 cards, checks preflight in conditions and again at payment.

The old get_field_card_id deliberately accepts ONLY Monster positions0..4.
The new bulk S/T wrappers called it with5..10, producing an empty mask every
time. Their host fixture had a broader getter, hiding this integration fault.
Added get_field_card_id_in_any_zone0..10; old getter retains its contract.
Bulk wrappers now use the new getter. Native CA5FC/CA0C0 batch calls and source
exclusion are unchanged. New host test links actual reader AND actual batch
wrapper, populates real player-state positions5/10, verifies both masks.

## New off-field primitives

Hand face-down banish: C39D4(player,descriptor,0x80). It emits CMD33 with
source11, preserving A9E94 event1E publication, unlike a raw command-only
adapter. Full flags are forwarded, not boolean-clamped as in C40F4 GY helper.
Hidden flag0x80 follows Capsule producer90F44; visibility is still LIVE PENDING
for the Hand path. Selected serial/count/source descriptor revalidated.

Source GY revival: get_effect_source_off_field proves source ID/physical serial,
then standard Graveyard gate, destination player permission/capacity and
219D8(dest,entry,0,1,0). Kozaky returns face-down Defense, avoiding its immediate
face-up self-destruction loop. No revival-history bypass or fake CardRef.

Fusion Deck summon: original Metamorphosis7C124..184 uses selected Fusion
entry then219D8/21BE4, flags0. New selected Fusion source/serial adapter checks
own source pool, Monster property and player capacity/permission, queues
219D8(dest,entry,1,0,0). Ignores card-specific summoning conditions; this is
NOT a proper Fusion Summon or a material-based Fusion procedure. Proper
revival eligibility is not granted. No material-selection claim.

Set a non-Field Spell from own Deck: Ancient Gear Drill F1AA8 reads FC108;
Field icon2 has a separate overwrite path, deliberately unsupported here.
F1B18..4C queues C440C(sourcePlayer,13,serial,destPlayer,position,0,0).
Adapter chooses only a currently free own S/T position5..9 and revalidates
selected physical entry and non-Field Spell type. Caller yields then shuffles.
Does NOT copy Drill's6574 class1 activation lock. Normal native Set restrictions
still apply, including Quick-Play rules. No overwrite or Field-Spell movement.

Name search: native name equivalence FC148, first matching Deck entry sent to
Hand through already-validated C4248, then yield/shuffle. Not a fake selection
context, no borrowed descriptor across yields. Unfound name moves nothing.

## New named/rule policies and UI

Card-name input uses native selector mode4C, policy5789; A67EC stage1 emits it,
stage2 reads HALFWORD111CB4 and appends that Card ID (A2D00 only appends).
Our standalone resolve80 requests,7F consumes low16 and publishes the name
via2DFC8(opponent,real sourceID,name), matching original stage3. UI policy ID
is explicit, actual EffectContext cardID is never changed. Declaration helper
returns Tf1InputResult; search procedure reserves operand4 and returns7E to
shuffle once. No arbitrary authored text or nested-input support.

Named Spell lock: original Cursed Seal5853 producer969D8 adds
C04EC(player,5853,5,opponent Spell ID), then separately negates. Adapter exposes
ONLY the named class5 lock, not negation. Native6544C checks DAF0C at player11
for5853 and actual activating card ID;697F8 verifies Spell type0x16. Probe
selects own Hand Spell and locks own activations of that name for the duel;
selected card stays in Hand. Does not prevent Setting or arbitrary effect use.

Hand limit seven: Hieroglyph Lithograph5535 producer91010 uses
C04EC(controller,5535,5,0); consumer3D4FC replaces default6 with7. No LP cost
is included. Other native limit/priority rules retained. Not arbitrary hand size.

Owner restoration: original6231 resolve9CA2C emits C14E4(ctx,player,pos,6231,5,0)
for each eligible Monster. E74F4 reads original owner from descriptor bit13;
E7670 recognizes6231 and returns original owner. Adapter captures/revalidates
each live Monster and emits same typed policy. Immunity and later native
control overrides retained. Not a forced immediate generic control primitive.

Direct attack: original5795 shared producer7F2E4 uses class2,value0.
E733C checks5795 on attacking Monster and allows direct attack;43A28 applies
fixed0x190=400 battle damage. Adapter grants this EXACT native combination to
an own live face-up Monster. Not arbitrary direct-attack damage configuration.

## Opponent Token batch

Original Ojama Trio5738:94608 loops IDs from ROM109F9C:5744,5745,5746.
219D8(opponent,&zeroed descriptor,1,1,(5738<<16)|1). Original condition70158
checks source-controller D8574 permission and three candidate opponent zones.
Adapter requires three free opponent zones E2BB0 plus controller permission,
then native batchC08C4, one creation per suspended7F resume, C0A10 closure.
No original source cardID overwritten. Marker/counter belong to this context
operands4/3, no shared iteration variable. Source-independent native Token
creator policy5738 is retained, including native restrictions/lifecycle.
If capacity/permission changes mid-procedure the batch is closed, no rollback.
This does not expose arbitrary IDs, dimensions, token properties or costs.

## Evidence boundary

Host suite checks actual API/reader/batch linkage, native call arguments,
wrong source/serial, insufficient payment/replacement rejection, phase markers,
input halfword handling, conditional policies and one-time final shuffle.
12-byte x86 trampolines previously overlapped adjacent8-byte native veneers;
the expanded actual-API fixture now uses5-byte relative jumps with range check.
This is fixture-only and production code is unchanged by that detail.
Native donor/consumer audit proves specific static anchors, not outcomes.
UI, CPU, events, End Phase/duel cleanup and replacements require live results.
No new claim of total SDK, Fusion/Ritual procedure or event-family coverage.
