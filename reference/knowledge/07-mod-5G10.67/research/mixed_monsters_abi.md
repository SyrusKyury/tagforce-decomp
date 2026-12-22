# Mixed Monster bundle — 2026-10-17

Pristine TF1 EU SHA/817 new instruction/data anchors: mixed_monsters_abi.json.
Previous turn-procedure audit1173 anchors is also rerun. These are static ABI
checks; all13 programs in this combined PRX require live confirmation.

## Carrier windows and exclusions

All six Monster program groups are preserved from the native primary map:
-5648/5649 group3, manual face-up activation; native automatic Spell Counters
 remain. Replace conditions/cost/resolve, not global trigger construction.
-4507 group1 original Flip admission, with targetless global resolution.
-6599 group1 native battle admission. Native35B10/397E8 and79EDC select this
 family explicitly. No attack-declaration timing is synthesized.
-6420 group2 original destruction admission; native self-destruction and face-up
 requirement remain. Only the original effect-damage resolution is replaced.
-4930 group2 original battle-destruction/GY admission. Prepare5DB3C preserves
 original678B8 capacity/permission gate and5C4D8 optional accept/decline lifecycle.
 Custom contextual candidate route replaces the old DARK/1500 ATK recipe.

Goblin Attack Force5145 is absent from primary registration but has native
hardcoded attack/position paths at917C,34C14,39D3C,39DD8,3D224,E46F8.
Its identity also matches the official card database cid5145:
https://www.db.yugioh-card.com/yugiohdb/card_search.action?cid=5145&ope=2&request_locale=it
A primary row invented for it would not establish a callback/admission path.
Jirai Gumo remains unmapped by name in our inventory. Both remain vanilla,
with no new test assigned. They are not counted among the13 overrides.

## Source counter costs

Magical Marionette5653/Breaker5655 cost5FC58 calls5BEB4 to derive a count,
thenC4F70(sourcePlayer,sourcePosition,-count), returns1. Source Release is
Skilled Magicians' original5DB80→CA7A4(player,position). Backend checks exact
source ID/serial/face, enough counters, and nativeE2F08 actor/Release gate
before dispatching either component. This is bounded prepare-cost composition,
not arbitrary rollback or success acknowledgment. Black pays2/stays/draws1;
White pays1/Releases itself/draws2. Costs are not refunded by later negation.

## Two secondary alternatives

Original secondary group6 entries: Black5649 index162 fileFF9C8 and White5648
index163 fileFF9D0, both15BE0. That handler callsB8C28 on the original Deck
recipe (Dark Magician/Buster Blader), inappropriate for the new effects.
Only these two alternatives are replaced in mixed_monsters_probe. Provider
reads the separately audited opaque secondary source prefix, captures live
identity and checks counter/Release availability. It never casts that context
to EffectContext or retains its pointer. Native automatic counter behavior is
not rewritten. All remaining939 rows are preserved.

Bootstrap first verifies the pristine941 rows with an empty plan as before.
After main-hook success, profile-only code applies the two-row plan atomically
at the registry-manager level (all validation before writes). Failure writes
nothing and is logged; there is no further installation failure after success.
On native-module unload the manager forgets stale addresses before next load.
This is the first live probe of a nonempty secondary plan; log/second-duel
behavior is explicitly pending. Existing host tests cover full image checks,
alternative addressing, ownership and restore behavior.

## Other new adapters

- Gorgon's Eye4799 resolver82B0C callsC04EC(0,4799,1,0). Player0 is intentional:
 native consumersE0BF8,4C3B4,661EC,6705C query global position11 on player0.
 It is native Defense-position effect negation until End Turn, not unrestricted
 permanent monster negation. All six new Monster resolves honor runtime
 EFFECT_NEGATED through the existing chain API; other Spell programs unchanged.
- Eye of Senri5672 resolver93584 checks opposite Deck and human controller,
 then470F0(controller,5,5672,0). Original enumerator is used without persistent
 table patches. Native information UI ends via its own event lifecycle.
- get_effect_source_off_field resolves the context's9-bit physical serial
 throughDEA14, verifies current expected zone, bounded count, card ID and
 descriptor serial. No fabricated selected operand. Return-to-Hand dispatches
 existingC3C08 with actual context/player/descriptor; moved sources fail closed.
- Apprentice Magician5650 branch8271C reads selected descriptor47334 and calls
 219D8(destination,descriptor,face0,Defense1,flags0). Ordinary capacity and
 source-zone summon authorization are retained. This is not a Normal Set or
 ignore-conditions summon. A resumable helper remembers searched-Deck owner
 in reserved operand4, yields, then shuffles that Deck (matching recruiter
 follow-up82784). No descriptor pointer survives the yield.

## Evidence and limits

Full host suite includes source-counter insufficiency, composite Release denied
before any payment, both secondary source/serial/threshold branches, optional
activation status forwarding, global policy/inspection dispatch, recruit
summon→yield→shuffle, and API execution against native-offset test doubles.
The latter verifies physical source ID/serial/zone/index/count guards, output
unchanged on failure, failed movement, fixed face-down Defense parameters and
native summon permission failure. PSP compilation and byte-for-byte agreement
of the seven existing Spell source files are separately checked.

These do not emulate full native timing, replacement outcomes or PPSSPP UI.
No claim of general Monster event admission, arbitrary counter types, all
negations or all summon procedures is made. Narrow native policies remain
explicit. Goblin/Jirai need separately evidenced hardcoded integration.
