# TF1 Effects C API

Include:

```c
#include "tf1_api.h"
```

The author-facing layer uses gameplay concepts. Raw MIPS addresses, private
movement flags and the native `slot0..slot4` record are backend details.

## Naming contract

| Prefix | Meaning | Side effects |
|---|---|---|
| `get_*` | reads effect/duel/card state | none |
| `condition_*` | reusable predicate or legality question | none |
| `candidates_*` | emits native selectable candidates from a card-owned enumerator | candidate-list mutation |
| `cost_*` | pays an activation cost | yes |
| `select_*` | runs native UI/CPU selection and persists operands | yes |
| `effect_*` | changes duel state during resolution | yes |

`Tf1Status` distinguishes invalid arguments, unavailable engine state and a
selected card that has become stale/illegal.

## Context and players

```c
int      condition_is_valid_player(int player);
int      get_opponent(int player);
int      get_effect_controller(const Tf1EffectContext *context);
int      get_effect_opponent(const Tf1EffectContext *context);
uint16_t get_effect_card_id(const Tf1EffectContext *context);
int      get_effect_event_code(const Tf1EffectContext *context);
int      get_source_runtime_serial(const Tf1EffectContext *context);
unsigned get_selected_card_count(const Tf1EffectContext *context);
int      get_lifepoints(int player);
int      get_effect_controller_lifepoints(const Tf1EffectContext *context);
uint16_t get_field_card_id(int player, int position);
```

Never retain a raw `Tf1EffectContext *` after a callback returns. Persisted
CardRefs/physical identities are the stable bridge between selection and
resolution.

## CARD_Prop queries

```c
int get_card_base_type(uint16_t card_id);
int get_card_base_attribute(uint16_t card_id);
int get_card_base_level(uint16_t card_id);
int get_card_icon(uint16_t card_id);
int get_card_kind(uint16_t card_id);
int get_card_base_atk(uint16_t card_id);
int get_card_base_def(uint16_t card_id);
int condition_card_is_monster(uint16_t card_id);
```

ATK/DEF use the sentinel-preserving native getters and convert unknown `?`
(`0xFFFF`) to `-1`. Numeric predicates should therefore reject negative values
before comparing a maximum/minimum. This prevents unknown ATK/DEF from being
silently treated as zero.

## Field candidate conditions

```c
int condition_is_targetable_monster(ctx, player, position);
int condition_is_destroyable_monster(ctx, player, position);
int condition_is_opponent(ctx, player);
int condition_is_opponent_targetable_monster(ctx, player, position);
int condition_is_opponent_destroyable_monster(ctx, player, position);
int condition_target_still_accepted(ctx, target);
```

`condition_is_destroyable_monster` composes occupied Monster Zone, source
applicability, target eligibility and destruction legality. `targetable` is
intentionally weaker because non-destruction moves must not inherit destruction
semantics.

## Costs

```c
int condition_can_discard(context, count);
int condition_discard_cost_is_feasible(context, count);
int cost_discard(context, count);

int condition_can_pay_lifepoints(context, amount);
int condition_lifepoint_cost_is_feasible(context, amount);
int cost_pay_lifepoints(context, amount);

int condition_can_release(context, count);
int condition_release_cost_is_feasible(context, count);
int cost_release(context, count);
```

The `*_cost_is_feasible` wrappers understand TF1's activation-proxy query and
belong in `Tf1Effect.check_feasibility`. LP payment follows TF1's strict rule:
current LP must be greater than the amount paid.

## Field selection and persistence

```c
int       select_target(current, previous);
Tf1Status get_selected_target(context, index, &target);
Tf1Status get_revalidated_target(context, index, &target);
```

`get_revalidated_target` recovers the persisted physical field target and then
re-runs the current effect's `accept_candidate` callback against live state.

## Off-field zones

```c
typedef enum Tf1OffFieldZone {
    TF1_ZONE_HAND        = 0x0B,
    TF1_ZONE_FUSION_DECK = 0x0C,
    TF1_ZONE_DECK        = 0x0D,
    TF1_ZONE_GRAVEYARD   = 0x0E,
    TF1_ZONE_BANISHED    = 0x0F
} Tf1OffFieldZone;
```

A card may now own its candidate enumerator instead of borrowing the carrier's
vanilla Card-ID callback:

```c
static void enumerate(
    int requesting_player,
    uint32_t effect_card_id,
    uint32_t parameter
)
{
    (void)effect_card_id;
    (void)parameter;
    candidates_add_from_zone(
        requesting_player,
        TF1_ZONE_DECK,
        condition_card_is_monster
    );
}

TF1_DEFINE_VANILLA_OVERRIDE_WITH_CANDIDATES(
    4344, "Deck search", effects, enumerate
);
```

Public helpers:

```c
unsigned candidates_add_from_zone(
    int source_player,
    Tf1OffFieldZone zone,
    Tf1CardPredicate predicate
);

int condition_off_field_selection_is_feasible(
    Tf1EffectContext *context,
    int query_argument
);
int condition_has_off_field_candidates(context, minimum_count);
int select_off_field_cards(current, previous);
uint32_t get_selected_card_identity(context, index);
Tf1Status get_selected_off_field_card(context, index, &card);
Tf1Status get_selected_off_field_card_in_zone(
    context, index, expected_zone, &card
);
```

The plugin does not relocate TF1's native CandidateEnumeratorRegistry and does not keep any candidate/list hook installed. Custom feasibility is computed directly from the card-owned C enumerator. During a custom `select_off_field_cards()` call only, `A45F8` call sites `A466C/A46CC` are redirected; inside the A46CC branch only, `470F0(mode=6)` call sites `47158/5A34` are redirected. Each scope restores the original `jal` words before returning. Vanilla/UI paths therefore always use `B8B58`, the original 364-row table, and pristine generic list code.

Selection still uses native `A45F8`; persistence uses the engine's physical
identity, and `get_selected_off_field_card*` re-resolves that identity through
`DEA14`. Code must not keep the original list index as a permanent reference.

## Selected off-field movement

```c
Tf1Status effect_move_selected_to_hand(
    context,
    operand_index,
    expected_source_zone
);
```

The current safe profiles are:

- Deck -> Hand through `C4248`;
- Graveyard -> Hand through `C3C08`;
- Banished -> Hand through `C3E40`.

The selected physical identity is re-resolved before movement. Hand/Fusion
Deck -> Hand and arbitrary raw destination/reason combinations are not exposed
as fake generic operations.

## Special Summon

```c
typedef enum Tf1SpecialSummonAuthorization {
    TF1_SPECIAL_SUMMON_STANDARD_EFFECT = 0,
    TF1_SPECIAL_SUMMON_IGNORE_SUMMONING_CONDITIONS = 1
} Tf1SpecialSummonAuthorization;

int condition_can_special_summon_to_player(int player);

unsigned candidates_add_special_summon_from_zone(
    int destination_player,
    int source_player,
    Tf1OffFieldZone zone,
    Tf1CardPredicate predicate,
    Tf1SpecialSummonAuthorization authorization
);

Tf1Status effect_special_summon_selected(
    context,
    operand_index,
    expected_source_zone,
    authorization
);
```

These are **semantic authorization profiles**, not a public integer passed to a
raw engine flag:

- `STANDARD_EFFECT` keeps global capacity/permission gates and ordinary native
  card/zone summon authorization (`D85B8` for Hand/Deck, `E9A88` for GY,
  `E9C9C` for Banished);
- `IGNORE_SUMMONING_CONDITIONS` keeps global capacity/permission gates but
  deliberately omits ordinary card-specific/procedure authorization.

Resolution rechecks current location, global gates and the selected profile,
then uses native `21BE4`. That wrapper retains TF1's ordinary position policy.
Explicit position/provenance/history controls are a later API and must not be
modelled by exposing guessed raw `219D8` flags.

Fusion Deck Special Summon is not yet a published profile.

## One-shot field operations

```c
Tf1Status effect_draw(context, count);
Tf1Status effect_draw_for_player(player, count);
Tf1Status effect_gain_lifepoints(context, amount);
Tf1Status effect_gain_lifepoints_for_player(player, amount);
Tf1Status effect_destroy(context, target);
Tf1Status effect_banish(context, target);
Tf1Status effect_return_to_hand(context, target);
Tf1Status effect_return_to_deck_top(context, target);
Tf1Status effect_return_to_deck_bottom(context, target);
Tf1Status effect_send_to_graveyard(context, target);
```

Destruction, sending to GY, banishing and returning are intentionally distinct
semantic operations.

## Example: constrained Deck Special Summon

```c
static int candidate(uint16_t card_id)
{
    int atk = get_card_base_atk(card_id);
    return condition_card_is_monster(card_id)
        && atk >= 0
        && atk <= 1700
        && get_card_base_level(card_id) <= 4;
}

static void enumerate(int player, uint32_t card_id, uint32_t parameter)
{
    (void)card_id;
    (void)parameter;
    candidates_add_special_summon_from_zone(
        player, player, TF1_ZONE_DECK, candidate,
        TF1_SPECIAL_SUMMON_STANDARD_EFFECT
    );
}
```

## Intentionally not public yet

- raw movement reason/destination flags;
- raw `219D8` arguments;
- explicit Special Summon position/provenance/history manipulation;
- stable generic Fusion Deck movement/summoning profiles;
- continuous/passive RuntimeEffectRecord authoring;
- secondary autonomous/CPU policy tables.

The rule is deliberate: a public function is added only when its gameplay
contract is understood well enough that card code does not need native magic
numbers.


## Off-field feasibility return contract

For a card-owned enumerator, `condition_off_field_selection_is_feasible()` performs candidate validation directly in C. On success it returns `2`, not `1`: in the native slot2 contract this marks candidate validation as already handled and prevents the activation path from immediately re-validating the custom carrier through the vanilla CandidateEnumeratorRegistry. Zero still means unavailable. Vanilla cards retain the native feasibility wrapper.
