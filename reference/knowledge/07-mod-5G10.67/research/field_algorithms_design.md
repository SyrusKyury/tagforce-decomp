# Field algorithms — 2026-10-18

Same13 existing IDs. No native trigger/table/selector patch changes. Reuse the
already studied main registrations and two Magician secondary policies.
New profile field_algorithms_probe;11 new authored recipes and2 open cases.

New reusable authoring operations in tf1_field_algorithms.h:
- field snapshot collection by relative side, face/battle state and source
  exclusion; max10 Monster identities, no retained native pointer;
- bounded sums of database metrics (count, printed Level/ATK/DEF), overflow and
  unknown-value rejection; NOT current mutable stats;
- min/max reduction returning ALL ties, stable order, in-place output allowed;
- bounded Hand convergence with a fixed initial target, one native draw/random
  discard per yield, stop on observed no-progress and at12 dispatches;
- Hand copy shuffle -> same serial in Deck -> draw based on field count;
- source GY recovery -> same serial in Hand -> own area posture transition.
These are query/composition primitives, not new engine event families. Native
movement/protection/count restrictions remain authoritative. No universal
outcome receipt or rollback/atomicity guarantee. Native rank selection is not
used: this is resolution-time untargeted aggregation, then native actions.
Collection does not itself prove applicability; action APIs revalidate each
snapshot and retain native gates. Do not use a count as proof that an effect
changed that many cards. Dead/replaced sources and moved copies are rejected.

Cura exact ABI correction:219D8 arguments are(player,descriptor,faceUp,
battlePosition,flags), confirmed producer219F8..21A44 and parameter packing.
Old wrapper emitted(0,1) for Attack => faceDOWN Defense. Now emits(1,0).
The old host mock named these two arguments in reverse order and accepted the
same wrong convention. Corrected mock models the actual face/position state;
class3 modifiers now assert the recipient is face-up. Underlying base0/0 is
unchanged and class3 modifiers still require native applicability/live testing.

Pomodoro: Set80 ->7F shuffle ->7E physical arrival check ->stat snapshot,
with a diagnostic reporting serial/found/Hand count/recipient count/stat status.
Old no-buff root cause remains UNRESOLVED. This is a timing candidate and
instrumented live probe, not a proven fix. Strict same-serial face-down arrival
requirement is retained; no silent grant on dispatch success.
Native CMD41 dispatch table10A21C entry41 ->CDD0C ->D0138; handler callsE07F8,
S/T branchDE84C copies descriptor and stores face state at+8 (DE8F0). Native
Set producerF1B48 yields before its subsequent modifier stage. No direct memory
mutation or fabricated context was added.

Host tests cover maximum ties across sides, minimum, empty sets, duplicate and
stale snapshots, unknown/overflow sums, source exclusion, position filtering,
Hand target freezing, draw/discard and no-progress, failed/wrong-copy arrivals,
no duplicate followup, and invoke actual new Sparks/Bug/White/Black/Chainsaw
programs linked to the actual query/reduction implementation. PSP ABI/live
semantics remain a separate gate. Full13 source validation/syntax required.
