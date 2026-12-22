# Native turn rules and procedures — TF1 EU, 2026-10-16

Exact original SHA and1173 instruction/data anchors: `turn_procedures_abi.json`.
Audit: `python3 tools/audit_turn_procedures.py ORIGINAL_PRX`.
All new live paths remain pending until the user reports this exact artifact.

## Player rules

- Waboku4886,81754..81760: C0AF4(controller,23,1). This is the original
  player-wide battle protection, not a general destruction or effect shield.
- Time Seal4984,84750..84764: C0AF4(opponent,0,1). Draw processing3A98C
  reads the player flag and3AAD0..3AAD8 clears flag0 after the skipped draw.
  Reapplying before consumption is not a stack/queue of skipped phases.
- Meteor Rain5618,8BCA0..8BCE8: C04EC(controller,ctxCardID,1,0).
  C04EC translates to record position11. Piercing consumer43188..431A0
  queries DADC0(player,11,5618). The new adapter uses recognized5618,
  not carrier4344. Native class1 cleanup supplies current-turn duration.

## One Sheep Token

- Scapegoat4818,7F8C8..7FB14: native token table109E30 contains
  5369,5455,5456,5457. Original producer zeroes a four-byte descriptor,
  sets cardID bits0..12 and owner bit13, then219D8(player,&descriptor,1,1,1).
- 219D8 checks/chooses a zone viaE2D00, reads the descriptor immediately,
  fills native summon state and invokes213DC. No descriptor pointer is
  retained by this adapter across a yield. Native Token identity allocation,
  events, card properties and summoning animation are retained.
- E2BB0 free-zone and D8574 summon gates match Scapegoat's initial checks.
  Native C08C4/C0A10 batch boundaries surround the suspended summon.
- This API creates ONE existing Sheep Token, not four. It does not copy the
  independent Scapegoat conditions or flags21/22 preventing other summons.
  Zero zones or disallowed summon dispatch nothing; a failed recheck closes
  the open batch. Context-owned marker prevents stray resumed phases.

## Both Hands redraw

- Card Destruction4821,7FB1C..7FC6C: snapshot each Hand size, discard descending
  indices with C37E8(player,index,opposingCause), return7F; C08C4 then draw
  active player viaBEBFC;7E draw other player, C0A10;7D completion.
- Adapter preserves this ordering with context-owned counts and active-player
  snapshot. All five inline cells are reserved; no other operands/CardRefs
  may share this standalone procedure. Event payload is untouched.
- Remembered size is the original Hand size, not an acknowledgment that every
  card reached the Graveyard. Native discard replacements and draw rules apply.

## Inspect opponent Hand

- Eye of Truth4987,84870: C0528(opponent,1) reveals Hand. Mind Haxorz6221,
  81458..815A4 reveals then restores Hand via C0528(opponent,0), with a human
  inspection UI30EFC(callback81410) or CPU waitC08B0(30). Callback81410
  returns0 without borrowed context/state. The field-reveal loop is omitted.
- C0528(0 mode) recomputes EA504's native continuous visibility policy rather
  than forcing a hidden Hand. This preserves Eye of Truth-type sources.
  No shared selector patches or speculative UI/table modifications are used.

## Delayed return

- Dimension Hole5132,87C64..87F24: CA3B8(ctx,p,pos,0x40) banishes a physical
  field card; non-Tokens obtain original controller throughE74F4(p,pos,1).
  C04EC(controller,5132,class33,originalController+2*serial) schedules return.
- 3F130 queries the5132 player record, removes the consumed record and calls
  49E40 with original5132 and its stored physical payload. Dispatch table
  1004C8 and caller407D0..40820 are audited. Vanilla5132's alternate branch
  checks that the same serial is still in the banished zone, then calls
  C445C and the native return/cleanup route. It is not an ordinary summon.
- New producer retains recognized5132 as delayed policy; carrier4345 is the
  actual immediate source context. Any custom5132 group1 override is rejected
  to preserve the native scheduled callback. No new timing/event admission
  is synthesized on a carrier that lacks that original group.
- Current adapter intentionally requires own face-up non-Token Monster and
  current native targeting/banish gates. Open zones at the return time,
  ownership/control edge cases, repeated delays, removed banished cards and
  other replacements remain native behavior and require separate evidence.

Host suite covers invalid arguments/engine availability, player-policy routing,
summon/batch transitions, zero zones, changed legality, descriptor ownership,
Hand mutations with descending indices, context-isolated counts, zero draws,
visibility/CPU branches, failed banish, physical identity, packed return payload,
and rejection of a custom5132 alternate handler. These tests do not emulate
PPSSPP UI, animations or the complete native delayed scheduler.
