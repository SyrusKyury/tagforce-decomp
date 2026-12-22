#include <stddef.h>
#include <stdint.h>

#include "constants.h"
#include "tf1_api.h"
#include "tf1_deck_tools.h"
#include "tf1_candidate_registry.h"
#include "tf1_engine.h"

typedef int (*Tf1DiscardSelectorFunction)(int, unsigned, int, int);
typedef int (*Tf1CandidateGateFunction)(Tf1EffectContext *, int, int);
typedef int (*Tf1DestroyGateFunction)(Tf1EffectContext *, int, int, int);
typedef int (*Tf1SelectTargetFunction)(Tf1EffectContext *, Tf1EffectContext *);
typedef int (*Tf1ReadFieldOperandFunction)(Tf1EffectContext *, unsigned, uint16_t *);
typedef int (*Tf1RevalidateFunction)(Tf1EffectContext *, int, int);
typedef int (*Tf1FieldOperationFunction)(Tf1EffectContext *, int, int, unsigned);
typedef int (*Tf1DrawFunction)(int, unsigned);
typedef int (*Tf1GainLifePointsFunction)(int, unsigned);
typedef int (*Tf1FixedCostFunction)(int, unsigned);
typedef int (*Tf1ReleaseCountFunction)(int, int);
typedef int (*Tf1ReleaseCostFunction)(int, int, unsigned);
typedef int (*Tf1CandidateCountFunction)(int, uint32_t, uint32_t);
typedef uint32_t (*Tf1SelectionParameterFunction)(Tf1EffectContext *);
typedef int (*Tf1CandidateFeasibilityFunction)(Tf1EffectContext *);
typedef void (*Tf1CandidateInsertFunction)(int, int, int);
typedef uint32_t (*Tf1IdentityOperandReadFunction)(Tf1EffectContext *, unsigned);
typedef uint32_t (*Tf1ResolvePhysicalIdentityFunction)(uint32_t);
typedef int (*Tf1CardPropertyFunction)(uint16_t);
typedef int (*Tf1DeckSelectedToHandFunction)(int, const void *);
typedef int (*Tf1OffFieldEntryToHandFunction)(Tf1EffectContext *, int, const void *);
typedef int (*Tf1SummonCapacityFunction)(int);
typedef int (*Tf1SummonPermissionFunction)(int);
typedef int (*Tf1HandDeckSummonGateFunction)(int, uint16_t, int);
typedef int (*Tf1ZoneSummonGateFunction)(int, int, int);
typedef int (*Tf1SpecialSummonWrapperFunction)(int, const void *, int, uint32_t);

extern int tf1_call_hand_cost_feasibility(
    uintptr_t function_address,
    int player,
    unsigned count,
    int excluded_serial
);

static int engine_ready(void)
{
    return g_tf1_duel_text_addr != 0;
}


static uintptr_t player_state_address(int player)
{
    return tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET)
        + (uintptr_t)player * TF1_DUEL_PLAYER_STATE_STRIDE;
}

static int off_field_zone_layout(
    Tf1OffFieldZone zone,
    uint32_t *count_offset,
    uint32_t *array_offset
)
{
    if (count_offset == NULL || array_offset == NULL) {
        return 0;
    }
    switch (zone) {
    case TF1_ZONE_HAND:
        *count_offset = TF1_DUEL_HAND_COUNT_OFFSET;
        *array_offset = TF1_DUEL_HAND_ARRAY_OFFSET;
        return 1;
    case TF1_ZONE_FUSION_DECK:
        *count_offset = TF1_DUEL_FUSION_DECK_COUNT_OFFSET;
        *array_offset = TF1_DUEL_FUSION_DECK_ARRAY_OFFSET;
        return 1;
    case TF1_ZONE_DECK:
        *count_offset = TF1_DUEL_DECK_COUNT_OFFSET;
        *array_offset = TF1_DUEL_DECK_ARRAY_OFFSET;
        return 1;
    case TF1_ZONE_GRAVEYARD:
        *count_offset = TF1_DUEL_GRAVEYARD_COUNT_OFFSET;
        *array_offset = TF1_DUEL_GRAVEYARD_ARRAY_OFFSET;
        return 1;
    case TF1_ZONE_BANISHED:
        *count_offset = TF1_DUEL_BANISHED_COUNT_OFFSET;
        *array_offset = TF1_DUEL_BANISHED_ARRAY_OFFSET;
        return 1;
    default:
        return 0;
    }
}

static unsigned off_field_zone_count(int player, Tf1OffFieldZone zone)
{
    uint32_t count_offset;
    uint32_t array_offset;

    if (!engine_ready() || !condition_is_valid_player(player)
        || !off_field_zone_layout(zone, &count_offset, &array_offset)) {
        return 0;
    }
    (void)array_offset;
    return *(volatile const uint32_t *)(player_state_address(player)
        + count_offset);
}

static const void *off_field_entry(
    int player,
    Tf1OffFieldZone zone,
    unsigned index
)
{
    uint32_t count_offset;
    uint32_t array_offset;
    unsigned count;

    if (!engine_ready() || !condition_is_valid_player(player)
        || !off_field_zone_layout(zone, &count_offset, &array_offset)) {
        return NULL;
    }
    count = *(volatile const uint32_t *)(player_state_address(player)
        + count_offset);
    if (index >= count) {
        return NULL;
    }
    return (const void *)(player_state_address(player)
        + array_offset + (uintptr_t)index * TF1_DUEL_OFFFIELD_CARD_STRIDE);
}

static uint16_t off_field_entry_card_id(const void *entry)
{
    return entry != NULL
        ? (*(volatile const uint16_t *)entry & TF1_CARD_ID_MASK)
        : 0;
}

static int card_property(uint32_t getter_offset, uint16_t card_id)
{
    Tf1CardPropertyFunction getter;

    if (!engine_ready() || card_id == 0) {
        return 0;
    }
    getter = (Tf1CardPropertyFunction)tf1_engine_address(getter_offset);
    return getter(card_id);
}

static int special_summon_authorized(
    int destination_player,
    int source_player,
    Tf1OffFieldZone zone,
    unsigned index,
    uint16_t card_id,
    Tf1SpecialSummonAuthorization authorization
)
{
    Tf1HandDeckSummonGateFunction hand_deck_gate;
    Tf1ZoneSummonGateFunction zone_gate;

    if (!condition_is_valid_player(destination_player)
        || !condition_is_valid_player(source_player)
        || card_id == 0) {
        return 0;
    }
    if (authorization == TF1_SPECIAL_SUMMON_IGNORE_SUMMONING_CONDITIONS) {
        return 1;
    }
    if (authorization != TF1_SPECIAL_SUMMON_STANDARD_EFFECT) {
        return 0;
    }

    switch (zone) {
    case TF1_ZONE_HAND:
    case TF1_ZONE_DECK:
        hand_deck_gate = (Tf1HandDeckSummonGateFunction)tf1_engine_address(
            TF1_DUEL_SPECIAL_SUMMON_HAND_DECK_GATE_OFFSET
        );
        return hand_deck_gate(destination_player, card_id, 0) != 0;
    case TF1_ZONE_GRAVEYARD:
        zone_gate = (Tf1ZoneSummonGateFunction)tf1_engine_address(
            TF1_DUEL_SPECIAL_SUMMON_GRAVEYARD_GATE_OFFSET
        );
        return zone_gate(destination_player, source_player, (int)index) != 0;
    case TF1_ZONE_BANISHED:
        zone_gate = (Tf1ZoneSummonGateFunction)tf1_engine_address(
            TF1_DUEL_SPECIAL_SUMMON_BANISHED_GATE_OFFSET
        );
        return zone_gate(destination_player, source_player, (int)index) != 0;
    default:
        return 0;
    }
}

static Tf1Status apply_field_operation(
    uint32_t operation_offset,
    Tf1EffectContext *context,
    Tf1Target target
)
{
    Tf1FieldOperationFunction operation;

    if (context == NULL) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    if (!engine_ready()) {
        return TF1_STATUS_ENGINE_UNAVAILABLE;
    }
    operation = (Tf1FieldOperationFunction)tf1_engine_address(
        operation_offset
    );
    return operation(context, target.player, target.position, 0u) != 0
        ? TF1_STATUS_OK
        : TF1_STATUS_TARGET_UNAVAILABLE;
}

int condition_is_valid_player(int player)
{
    return player == TF1_PLAYER_FIRST || player == TF1_PLAYER_SECOND;
}

int get_opponent(int player)
{
    return condition_is_valid_player(player) ? player ^ 1 : TF1_INVALID_PLAYER;
}

int get_effect_controller(const Tf1EffectContext *context)
{
    return context != NULL ? (int)(context->source_event & 1u) : -1;
}

int get_effect_opponent(const Tf1EffectContext *context)
{
    return get_opponent(get_effect_controller(context));
}

uint16_t get_effect_card_id(const Tf1EffectContext *context)
{
    return context != NULL ? context->card_id : 0;
}

int get_effect_event_code(const Tf1EffectContext *context)
{
    return context != NULL
        ? ((context->source_event >> TF1_LOOKUP_EVENT_SHIFT_IN_HALFWORD2)
            & TF1_LOOKUP_EVENT_MASK)
        : -1;
}

int get_source_runtime_serial(const Tf1EffectContext *context)
{
    return context != NULL
        ? ((context->runtime_flags >> TF1_RUNTIME_SOURCE_SERIAL_SHIFT)
            & TF1_RUNTIME_SOURCE_SERIAL_MASK)
        : -1;
}

unsigned get_selected_card_count(const Tf1EffectContext *context)
{
    return context != NULL ? context->cardref_count : 0;
}

int get_lifepoints(int player)
{
    uintptr_t address;

    if (!engine_ready() || !condition_is_valid_player(player)) {
        return -1;
    }
    address = tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET)
        + (uintptr_t)player * TF1_DUEL_PLAYER_STATE_STRIDE
        + TF1_DUEL_PLAYER_LIFEPOINTS_OFFSET;
    return *(volatile const int *)address;
}

int get_effect_controller_lifepoints(const Tf1EffectContext *context)
{
    return get_lifepoints(get_effect_controller(context));
}

uint16_t get_field_card_id_in_any_zone(int player, int position)
{
    uintptr_t address;

    if (!engine_ready() || !condition_is_valid_player(player)
        || position < 0 || position >= 11) {
        return 0;
    }
    address = tf1_engine_address(TF1_DUEL_PLAYER_STATE_OFFSET)
        + (uintptr_t)player * TF1_DUEL_PLAYER_STATE_STRIDE
        + TF1_DUEL_FIELD_CARD_ARRAY_OFFSET
        + (uintptr_t)position * TF1_DUEL_FIELD_CARD_STRIDE;
    return *(volatile const uint16_t *)address & TF1_CARD_ID_MASK;
}

uint16_t get_field_card_id(int player,int position)
{
 if(position<0||position>=TF1_FIELD_MONSTER_POSITION_COUNT)return 0;
 return get_field_card_id_in_any_zone(player,position);
}

Tf1FaceState get_field_face_state(int player, int position)
{
    uintptr_t entry;
    unsigned state;
    if (!engine_ready() || !condition_is_valid_player(player) || position < 0 || position >= 11)
        return TF1_FACE_STATE_UNKNOWN;
    entry = player_state_address(player) + TF1_DUEL_FIELD_CARD_ARRAY_OFFSET
        + (unsigned)position * TF1_DUEL_FIELD_CARD_STRIDE;
    if ((*(volatile const uint16_t *)entry & TF1_CARD_ID_MASK) == 0)
        return TF1_FACE_STATE_UNKNOWN;
    /* Native CMD35 handler D1448..D1454 toggles this instance halfword. */
    state = *(volatile const uint16_t *)(entry + 8u);
    return state <= 1u ? (Tf1FaceState)state : TF1_FACE_STATE_UNKNOWN;
}

int get_card_base_type(uint16_t card_id)
{
    return card_property(TF1_DUEL_CARD_BASE_TYPE_OFFSET, card_id);
}

int get_card_base_attribute(uint16_t card_id)
{
    return card_property(TF1_DUEL_CARD_BASE_ATTRIBUTE_OFFSET, card_id);
}

int get_card_base_level(uint16_t card_id)
{
    return card_property(TF1_DUEL_CARD_BASE_LEVEL_OFFSET, card_id);
}

int get_card_icon(uint16_t card_id)
{
    return card_property(TF1_DUEL_CARD_ICON_OFFSET, card_id);
}

int get_card_kind(uint16_t card_id)
{
    return card_property(TF1_DUEL_CARD_KIND_OFFSET, card_id);
}

int get_card_base_atk(uint16_t card_id)
{
    int value = card_property(TF1_DUEL_CARD_BASE_ATK_SENTINEL_OFFSET, card_id);
    return value == 0xFFFF ? -1 : value;
}

int get_card_base_def(uint16_t card_id)
{
    int value = card_property(TF1_DUEL_CARD_BASE_DEF_SENTINEL_OFFSET, card_id);
    return value == 0xFFFF ? -1 : value;
}

int condition_card_is_monster(uint16_t card_id)
{
    return card_property(TF1_DUEL_CARD_IS_MONSTER_OFFSET, card_id) != 0;
}

unsigned candidates_add_from_zone(
    int source_player,
    Tf1OffFieldZone zone,
    Tf1CardPredicate predicate
)
{
    Tf1CandidateInsertFunction add_candidate;
    unsigned count;
    unsigned index;
    unsigned added = 0;

    if (!engine_ready() || !condition_is_valid_player(source_player)) {
        return 0;
    }
    count = off_field_zone_count(source_player, zone);
    add_candidate = (Tf1CandidateInsertFunction)tf1_engine_address(
        TF1_DUEL_CANDIDATE_INSERT_OFFSET
    );
    for (index = 0; index < count; ++index) {
        const void *entry = off_field_entry(source_player, zone, index);
        uint16_t card_id = off_field_entry_card_id(entry);

        if (card_id == 0 || (predicate != NULL && !predicate(card_id))) {
            continue;
        }
        add_candidate(source_player, (int)zone, (int)index);
        ++added;
    }
    return added;
}

int get_off_field_zone_count(int player,Tf1OffFieldZone zone)
{
 uint32_t co,ar,end;unsigned n;
 if(!engine_ready()||g_tf1_duel_text_addr>UINT32_MAX-0x112910u||!condition_is_valid_player(player)||!off_field_zone_layout(zone,&co,&ar))return -1;
 switch(zone){
 case TF1_ZONE_HAND:end=TF1_DUEL_DECK_ARRAY_OFFSET;break;
 case TF1_ZONE_DECK:end=TF1_DUEL_FUSION_DECK_ARRAY_OFFSET;break;
 case TF1_ZONE_FUSION_DECK:end=TF1_DUEL_GRAVEYARD_ARRAY_OFFSET;break;
 case TF1_ZONE_GRAVEYARD:end=TF1_DUEL_BANISHED_ARRAY_OFFSET;break;
 default:end=TF1_DUEL_PLAYER_STATE_STRIDE;break;
 }
 n=off_field_zone_count(player,zone);
 /* Memory bound, not a claim about game-rule deck/hand limits. */
 return n<=(end-ar)/TF1_DUEL_OFFFIELD_CARD_STRIDE?(int)n:-1;
}

unsigned candidates_add_top_deck(int p,unsigned n,Tf1CardPredicate predicate)
{typedef void (*Add)(int,int,int);Add add;unsigned i,added=0;int count=get_off_field_zone_count(p,TF1_ZONE_DECK);
 if(!n||n>32||count<0)return 0;
#ifdef TF1_HOST_TEST
 extern void tf1_host_top_add(int,int,int);add=tf1_host_top_add;
#else
 add=(Add)tf1_engine_address(0xB88B4u);
#endif
 for(i=0;i<n&&i<(unsigned)count;++i){const uint16_t *e=off_field_entry(p,TF1_ZONE_DECK,i);unsigned id=*e&8191u;
  if(id&&(!predicate||predicate(id))){add(p,TF1_ZONE_DECK,i);++added;}}
 return added;}

int condition_can_special_summon_to_player(int player)
{
    Tf1SummonCapacityFunction capacity;
    Tf1SummonPermissionFunction permission;

    if (!engine_ready() || !condition_is_valid_player(player)) {
        return 0;
    }
    capacity = (Tf1SummonCapacityFunction)tf1_engine_address(
        TF1_DUEL_SPECIAL_SUMMON_CAPACITY_GATE_OFFSET
    );
    permission = (Tf1SummonPermissionFunction)tf1_engine_address(
        TF1_DUEL_SPECIAL_SUMMON_PERMISSION_OFFSET
    );
    return capacity(player) > 0 && permission(player) != 0;
}

unsigned candidates_add_special_summon_from_zone(
    int destination_player,
    int source_player,
    Tf1OffFieldZone zone,
    Tf1CardPredicate predicate,
    Tf1SpecialSummonAuthorization authorization
)
{
    Tf1CandidateInsertFunction add_candidate;
    unsigned count;
    unsigned index;
    unsigned added = 0;

    if (!engine_ready()
        || !condition_is_valid_player(destination_player)
        || !condition_is_valid_player(source_player)
        || !condition_can_special_summon_to_player(destination_player)) {
        return 0;
    }
    count = off_field_zone_count(source_player, zone);
    add_candidate = (Tf1CandidateInsertFunction)tf1_engine_address(
        TF1_DUEL_CANDIDATE_INSERT_OFFSET
    );
    for (index = 0; index < count; ++index) {
        const void *entry = off_field_entry(source_player, zone, index);
        uint16_t card_id = off_field_entry_card_id(entry);

        if (card_id == 0 || !condition_card_is_monster(card_id)
            || (predicate != NULL && !predicate(card_id))
            || !special_summon_authorized(
                destination_player,
                source_player,
                zone,
                index,
                card_id,
                authorization
            )) {
            continue;
        }
        add_candidate(source_player, (int)zone, (int)index);
        ++added;
    }
    return added;
}

int condition_can_discard(const Tf1EffectContext *context, unsigned count)
{
    if (!engine_ready() || context == NULL || count == 0) {
        return 0;
    }
    return tf1_call_hand_cost_feasibility(
        tf1_engine_address(TF1_DUEL_HAND_COST_FEASIBILITY_OFFSET),
        get_effect_controller(context),
        count,
        get_source_runtime_serial(context)
    ) != 0;
}

int condition_discard_cost_is_feasible(
    const Tf1EffectContext *context,
    unsigned count
)
{
    if (get_effect_event_code(context)
        == TF1_LOOKUP_GROUP2_PROXY_EVENT_CODE) {
        return 1;
    }
    return condition_can_discard(context, count);
}

int condition_can_pay_lifepoints(
    const Tf1EffectContext *context,
    unsigned amount
)
{
    int lifepoints;

    if (context == NULL || amount == 0) {
        return 0;
    }
    lifepoints = get_effect_controller_lifepoints(context);
    return lifepoints >= 0 && (unsigned)lifepoints > amount;
}

int condition_lifepoint_cost_is_feasible(
    const Tf1EffectContext *context,
    unsigned amount
)
{
    if (get_effect_event_code(context)
        == TF1_LOOKUP_GROUP2_PROXY_EVENT_CODE) {
        return 1;
    }
    return condition_can_pay_lifepoints(context, amount);
}

int condition_can_release(
    const Tf1EffectContext *context,
    unsigned count
)
{
    Tf1ReleaseCountFunction count_candidates;
    int available;

    if (!engine_ready() || context == NULL || count == 0) {
        return 0;
    }
    count_candidates = (Tf1ReleaseCountFunction)tf1_engine_address(
        TF1_DUEL_RELEASE_CANDIDATE_COUNT_OFFSET
    );
    available = count_candidates(
        get_effect_controller(context),
        TF1_NATIVE_NO_EXCLUDED_COORDINATE
    );
    return available >= 0 && (unsigned)available >= count;
}

int condition_release_cost_is_feasible(
    const Tf1EffectContext *context,
    unsigned count
)
{
    if (get_effect_event_code(context)
        == TF1_LOOKUP_GROUP2_PROXY_EVENT_CODE) {
        return 1;
    }
    return condition_can_release(context, count);
}

int condition_has_off_field_candidates(
    const Tf1EffectContext *context,
    unsigned minimum_count
)
{
    Tf1CandidateCountFunction enumerate;
    Tf1SelectionParameterFunction get_parameter;
    uint32_t parameter;
    int count;

    if (!engine_ready() || context == NULL || minimum_count == 0) {
        return 0;
    }
    get_parameter = (Tf1SelectionParameterFunction)tf1_engine_address(
        TF1_DUEL_SELECTION_PARAMETER_FROM_CONTEXT_OFFSET
    );
    parameter = get_parameter((Tf1EffectContext *)context);
    if (tf1_candidate_has_custom(get_effect_card_id(context))) {
        count = tf1_candidate_dispatch_context_count(
            context,
            get_effect_controller(context),
            parameter
        );
    } else {
        enumerate = (Tf1CandidateCountFunction)tf1_engine_address(
            TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET
        );
        count = enumerate(
            get_effect_controller(context),
            get_effect_card_id(context),
            parameter
        );
    }
    return count >= 0 && (unsigned)count >= minimum_count;
}


int condition_off_field_selection_is_feasible(
    Tf1EffectContext *context,
    int query_argument
)
{
    Tf1CandidateFeasibilityFunction feasible;

    (void)query_argument;
    if (!engine_ready() || context == NULL) {
        return 0;
    }

    /* Custom cards do not enter native 67A50 at all: that helper reaches the
     * vanilla CandidateEnumeratorRegistry through B8C28. Keeping feasibility
     * in C means no persistent activation-scan hook is required. */
    if (tf1_candidate_has_custom(get_effect_card_id(context))) {
        /*
         * slot2 return >=2 tells TF1 that this custom feasibility callback
         * already performed candidate validation. Returning plain 1 would
         * ask the activation engine to validate through the vanilla candidate
         * registry again, where these carrier IDs deliberately have no row.
         */
        return condition_has_off_field_candidates(context, 1) ? 2 : 0;
    }

    feasible = (Tf1CandidateFeasibilityFunction)tf1_engine_address(
        TF1_DUEL_CANDIDATE_FEASIBILITY_OFFSET
    );
    return feasible(context) != 0;
}

int condition_is_destroyable_monster(
    Tf1EffectContext *context,
    int player,
    int position
)
{
    Tf1DestroyGateFunction destruction_legal;

    if (!condition_is_targetable_monster(context, player, position)) {
        return 0;
    }
    destruction_legal = (Tf1DestroyGateFunction)tf1_engine_address(
        TF1_DUEL_EFFECT_DESTROY_LEGALITY_OFFSET
    );
    return destruction_legal(context, player, position, 1) != 0;
}

int condition_is_targetable_monster(
    Tf1EffectContext *context,
    int player,
    int position
)
{
    Tf1CandidateGateFunction source_applies;
    Tf1CandidateGateFunction target_eligible;

    if (!engine_ready() || context == NULL
        || get_field_card_id(player, position) == 0) {
        return 0;
    }
    source_applies = (Tf1CandidateGateFunction)tf1_engine_address(
        TF1_DUEL_SOURCE_CLASS_APPLICABILITY_OFFSET
    );
    target_eligible = (Tf1CandidateGateFunction)tf1_engine_address(
        TF1_DUEL_TARGET_ELIGIBILITY_OFFSET
    );
    return source_applies(context, player, position) == 0
        && target_eligible(context, player, position) != 0;
}

int condition_is_opponent(
    const Tf1EffectContext *context,
    int player
)
{
    return player == get_effect_opponent(context);
}

int condition_is_opponent_destroyable_monster(
    Tf1EffectContext *context,
    int player,
    int position
)
{
    return condition_is_opponent(context, player)
        && condition_is_destroyable_monster(context, player, position);
}

int condition_is_opponent_targetable_monster(
    Tf1EffectContext *context,
    int player,
    int position
)
{
    return condition_is_opponent(context, player)
        && condition_is_targetable_monster(context, player, position);
}

int cost_discard(Tf1EffectContext *context, unsigned count)
{
    Tf1DiscardSelectorFunction discard;

    if (!engine_ready() || context == NULL || count == 0) {
        return 0;
    }
    discard = (Tf1DiscardSelectorFunction)tf1_engine_address(
        TF1_DUEL_DISCARD_SELECTOR_OFFSET
    );
    discard(get_effect_controller(context), count, 0, 0);
    return 1;
}

int cost_pay_lifepoints(Tf1EffectContext *context, unsigned amount)
{
    Tf1FixedCostFunction pay;

    if (!engine_ready() || context == NULL || amount == 0) {
        return 0;
    }
    pay = (Tf1FixedCostFunction)tf1_engine_address(
        TF1_DUEL_FIXED_LP_COST_OFFSET
    );
    pay(get_effect_controller(context), amount);
    return 1;
}

int cost_release(Tf1EffectContext *context, unsigned count)
{
    Tf1ReleaseCostFunction release;

    if (!engine_ready() || context == NULL || count == 0) {
        return 0;
    }
    release = (Tf1ReleaseCostFunction)tf1_engine_address(
        TF1_DUEL_RELEASE_N_COST_OFFSET
    );
    release(
        get_effect_controller(context),
        TF1_NATIVE_NO_EXCLUDED_COORDINATE,
        count
    );
    return 1;
}

int select_target(Tf1EffectContext *current, Tf1EffectContext *previous)
{
    Tf1SelectTargetFunction select;

    if (!engine_ready() || current == NULL) {
        return 0;
    }
    select = (Tf1SelectTargetFunction)tf1_engine_address(
        TF1_DUEL_FIELD_TARGET_SELECT_OFFSET
    );
    return select(current, previous);
}

int select_off_field_cards(
    Tf1EffectContext *current,
    Tf1EffectContext *previous
)
{
    Tf1SelectTargetFunction select;

    if (!engine_ready() || current == NULL) {
        return 0;
    }

    /* Scope every native patch to this single custom callback invocation.
     * Outside this function A45F8/470F0 and free zone browsing are pristine. */
    if (tf1_candidate_has_custom(get_effect_card_id(current))) {
        return tf1_candidate_dispatch_selector_custom(current, previous);
    }

    select = (Tf1SelectTargetFunction)tf1_engine_address(
        TF1_DUEL_MULTI_ZONE_SELECT_OFFSET
    );
    return select(current, previous);
}

uint32_t get_selected_card_identity(
    Tf1EffectContext *context,
    unsigned index
)
{
    Tf1IdentityOperandReadFunction read_identity;

    if (!engine_ready() || context == NULL) {
        return 0;
    }
    read_identity = (Tf1IdentityOperandReadFunction)tf1_engine_address(
        TF1_DUEL_IDENTITY_OPERAND_READ_OFFSET
    );
    return read_identity(context, index);
}


Tf1Status get_selected_off_field_card(
    Tf1EffectContext *context,
    unsigned index,
    Tf1OffFieldCard *card
)
{
    Tf1ResolvePhysicalIdentityFunction resolve;
    uint32_t identity;
    uint32_t physical;
    int player;
    Tf1OffFieldZone zone;
    unsigned current_index;
    const void *entry;

    if (context == NULL || card == NULL) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    if (!engine_ready()) {
        return TF1_STATUS_ENGINE_UNAVAILABLE;
    }
    identity = get_selected_card_identity(context, index);
    resolve = (Tf1ResolvePhysicalIdentityFunction)tf1_engine_address(
        TF1_DUEL_RESOLVE_PHYSICAL_IDENTITY_OFFSET
    );
    physical = resolve(identity);
    player = (int)(physical & 0xFFu);
    zone = (Tf1OffFieldZone)((physical >> 8) & 0xFFu);
    current_index = (unsigned)(physical >> 16);

    if (!condition_is_valid_player(player)
        || zone < TF1_ZONE_HAND || zone > TF1_ZONE_BANISHED) {
        return TF1_STATUS_TARGET_UNAVAILABLE;
    }
    entry = off_field_entry(player, zone, current_index);
    if (entry == NULL || off_field_entry_card_id(entry) == 0) {
        return TF1_STATUS_TARGET_UNAVAILABLE;
    }

    card->card_id = off_field_entry_card_id(entry);
    card->player = (uint8_t)player;
    card->zone = (uint8_t)zone;
    card->index = (uint16_t)current_index;
    card->reserved = 0;
    card->identity = identity;
    return TF1_STATUS_OK;
}

Tf1Status get_selected_off_field_card_in_zone(
    Tf1EffectContext *context,
    unsigned index,
    Tf1OffFieldZone expected_zone,
    Tf1OffFieldCard *card
)
{
    Tf1Status status = get_selected_off_field_card(context, index, card);

    if (status != TF1_STATUS_OK) {
        return status;
    }
    return card->zone == (uint8_t)expected_zone
        ? TF1_STATUS_OK
        : TF1_STATUS_TARGET_UNAVAILABLE;
}

Tf1Status get_selected_target(
    Tf1EffectContext *context,
    unsigned index,
    Tf1Target *target
)
{
    Tf1ReadFieldOperandFunction read_operand;
    uint16_t packed = 0;

    if (context == NULL || target == NULL) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    if (!engine_ready()) {
        return TF1_STATUS_ENGINE_UNAVAILABLE;
    }
    read_operand = (Tf1ReadFieldOperandFunction)tf1_engine_address(
        TF1_DUEL_FIELD_OPERAND_READ_OFFSET
    );
    if (read_operand(context, index, &packed) == 0) {
        return TF1_STATUS_TARGET_UNAVAILABLE;
    }
    target->player = (uint8_t)(packed & 0xFFu);
    target->position = (uint8_t)(packed >> 8);
    return TF1_STATUS_OK;
}

Tf1Status get_revalidated_target(
    Tf1EffectContext *context,
    unsigned index,
    Tf1Target *target
)
{
    Tf1Status status = get_selected_target(context, index, target);

    if (status != TF1_STATUS_OK) {
        return status;
    }
    return condition_target_still_accepted(context, *target)
        ? TF1_STATUS_OK
        : TF1_STATUS_TARGET_UNAVAILABLE;
}

int condition_target_still_accepted(
    Tf1EffectContext *context,
    Tf1Target target
)
{
    Tf1RevalidateFunction revalidate;

    if (!engine_ready() || context == NULL) {
        return 0;
    }
    revalidate = (Tf1RevalidateFunction)tf1_engine_address(
        TF1_DUEL_SLOT1_REVALIDATE_OFFSET
    );
    return revalidate(context, target.player, target.position) != 0;
}

Tf1Status effect_draw_for_player(int player, unsigned count)
{
    Tf1DrawFunction draw;

    if (!condition_is_valid_player(player) || count == 0) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    if (!engine_ready()) {
        return TF1_STATUS_ENGINE_UNAVAILABLE;
    }
    draw = (Tf1DrawFunction)tf1_engine_address(TF1_DUEL_DRAW_OFFSET);
    draw(player, count);
    return TF1_STATUS_OK;
}

Tf1Status effect_draw(Tf1EffectContext *context, unsigned count)
{
    if (context == NULL) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    return effect_draw_for_player(get_effect_controller(context), count);
}

Tf1Status effect_gain_lifepoints_for_player(int player, unsigned amount)
{
    Tf1GainLifePointsFunction gain;

    if (!condition_is_valid_player(player) || amount == 0) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    if (!engine_ready()) {
        return TF1_STATUS_ENGINE_UNAVAILABLE;
    }
    gain = (Tf1GainLifePointsFunction)tf1_engine_address(
        TF1_DUEL_GAIN_LIFEPOINTS_OFFSET
    );
    gain(player, amount);
    return TF1_STATUS_OK;
}

Tf1Status effect_gain_lifepoints(
    Tf1EffectContext *context,
    unsigned amount
)
{
    if (context == NULL) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    return effect_gain_lifepoints_for_player(
        get_effect_controller(context),
        amount
    );
}

Tf1Status effect_destroy(Tf1EffectContext *context, Tf1Target target)
{
    return apply_field_operation(
        TF1_DUEL_DESTROY_TARGET_OFFSET, context, target
    );
}

Tf1Status effect_banish(Tf1EffectContext *context, Tf1Target target)
{
    return apply_field_operation(
        TF1_DUEL_BANISH_TARGET_OFFSET, context, target
    );
}

Tf1Status effect_return_to_hand(
    Tf1EffectContext *context,
    Tf1Target target
)
{
    return apply_field_operation(
        TF1_DUEL_RETURN_TARGET_TO_HAND_OFFSET, context, target
    );
}

Tf1Status effect_return_to_deck_top(
    Tf1EffectContext *context,
    Tf1Target target
)
{
    return apply_field_operation(
        TF1_DUEL_RETURN_TARGET_TO_DECK_TOP_OFFSET, context, target
    );
}

Tf1Status effect_return_to_deck_bottom(
    Tf1EffectContext *context,
    Tf1Target target
)
{
    return apply_field_operation(
        TF1_DUEL_RETURN_TARGET_TO_DECK_BOTTOM_OFFSET, context, target
    );
}

Tf1Status effect_send_to_graveyard(
    Tf1EffectContext *context,
    Tf1Target target
)
{
    return apply_field_operation(
        TF1_DUEL_SEND_TARGET_TO_GRAVEYARD_OFFSET, context, target
    );
}

Tf1Status effect_move_selected_to_hand(
    Tf1EffectContext *context,
    unsigned operand_index,
    Tf1OffFieldZone expected_source_zone
)
{
    Tf1OffFieldCard card;
    const void *entry;
    Tf1Status status;
    int result;

    if (context == NULL) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    status = get_selected_off_field_card_in_zone(
        context, operand_index, expected_source_zone, &card
    );
    if (status != TF1_STATUS_OK) {
        return status;
    }
    entry = off_field_entry(card.player, expected_source_zone, card.index);
    if (entry == NULL) {
        return TF1_STATUS_TARGET_UNAVAILABLE;
    }

    switch (expected_source_zone) {
    case TF1_ZONE_DECK: {
        Tf1DeckSelectedToHandFunction move =
            (Tf1DeckSelectedToHandFunction)tf1_engine_address(
                TF1_DUEL_DECK_SELECTED_TO_HAND_OFFSET
            );
        result = move(card.player, entry);
        break;
    }
    case TF1_ZONE_GRAVEYARD: {
        Tf1OffFieldEntryToHandFunction move =
            (Tf1OffFieldEntryToHandFunction)tf1_engine_address(
                TF1_DUEL_GRAVEYARD_ENTRY_TO_HAND_OFFSET
            );
        result = move(context, card.player, entry);
        break;
    }
    case TF1_ZONE_BANISHED: {
        Tf1OffFieldEntryToHandFunction move =
            (Tf1OffFieldEntryToHandFunction)tf1_engine_address(
                TF1_DUEL_BANISHED_ENTRY_TO_HAND_OFFSET
            );
        result = move(context, card.player, entry);
        break;
    }
    default:
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    return result != 0 ? TF1_STATUS_OK : TF1_STATUS_TARGET_UNAVAILABLE;
}

Tf1Status effect_special_summon_selected(
    Tf1EffectContext *context,
    unsigned operand_index,
    Tf1OffFieldZone expected_source_zone,
    Tf1SpecialSummonAuthorization authorization
)
{
    Tf1SpecialSummonWrapperFunction summon;
    Tf1OffFieldCard card;
    const void *entry;
    Tf1Status status;
    int destination_player;

    if (context == NULL) {
        return TF1_STATUS_INVALID_ARGUMENT;
    }
    status = get_selected_off_field_card_in_zone(
        context, operand_index, expected_source_zone, &card
    );
    if (status != TF1_STATUS_OK) {
        return status;
    }
    destination_player = get_effect_controller(context);
    if (!condition_can_special_summon_to_player(destination_player)
        || !condition_card_is_monster(card.card_id)
        || !special_summon_authorized(
            destination_player,
            card.player,
            expected_source_zone,
            card.index,
            card.card_id,
            authorization
        )) {
        return TF1_STATUS_TARGET_UNAVAILABLE;
    }
    entry = off_field_entry(card.player, expected_source_zone, card.index);
    if (entry == NULL) {
        return TF1_STATUS_TARGET_UNAVAILABLE;
    }

    summon = (Tf1SpecialSummonWrapperFunction)tf1_engine_address(
        TF1_DUEL_SPECIAL_SUMMON_WRAPPER_A_OFFSET
    );
    (void)summon(destination_player, entry, 1, 0);
    return TF1_STATUS_OK;
}


int select_off_field_cards_with_cardinality(Tf1EffectContext *current,Tf1EffectContext *previous,Tf1SelectionCardinality kind,unsigned count)
{
 if(!current||count!=2||(kind!=TF1_SELECT_EXACT&&kind!=TF1_SELECT_UP_TO)||!engine_ready())return TF1_CANDIDATE_REGISTRY_ERROR_ARGUMENT;
 return kind==TF1_SELECT_EXACT?tf1_candidate_dispatch_selector_exact2(current,previous):tf1_candidate_dispatch_selector_up_to2(current,previous);
}

Tf1Status get_effect_source_off_field(Tf1EffectContext *c,Tf1OffFieldZone expected,Tf1OffFieldCard *out)
{
 Tf1ResolvePhysicalIdentityFunction resolve;Tf1OffFieldCard value;uint32_t physical,raw;const void *entry;unsigned serial;
 if(!c||!out||expected<TF1_ZONE_HAND||expected>TF1_ZONE_BANISHED)return TF1_STATUS_INVALID_ARGUMENT;
 if(!engine_ready())return TF1_STATUS_ENGINE_UNAVAILABLE;
 serial=(unsigned)get_source_runtime_serial(c);
 resolve=(Tf1ResolvePhysicalIdentityFunction)tf1_engine_address(TF1_DUEL_RESOLVE_PHYSICAL_IDENTITY_OFFSET);
 physical=resolve(serial);
 value.player=(uint8_t)physical;value.zone=(uint8_t)(physical>>8);value.index=(uint16_t)(physical>>16);
 if(value.player>1||value.zone!=(unsigned)expected)return TF1_STATUS_TARGET_UNAVAILABLE;
 if(get_off_field_zone_count(value.player,expected)<=(int)value.index)return TF1_STATUS_TARGET_UNAVAILABLE;
 entry=off_field_entry(value.player,expected,value.index);if(!entry)return TF1_STATUS_TARGET_UNAVAILABLE;
 raw=*(const volatile uint32_t *)entry;
 value.card_id=(uint16_t)(raw&TF1_CARD_ID_MASK);value.identity=serial;value.reserved=0;
 if(value.card_id!=c->card_id||(((raw>>13)&1u)|(((raw>>22)&255u)<<1))!=serial)return TF1_STATUS_TARGET_UNAVAILABLE;
 *out=value;return TF1_STATUS_OK;
}
Tf1Status effect_return_source_from_graveyard_to_hand(Tf1EffectContext *c)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;Tf1OffFieldEntryToHandFunction move;
 status=get_effect_source_off_field(c,TF1_ZONE_GRAVEYARD,&card);if(status!=TF1_STATUS_OK)return status;
 entry=off_field_entry(card.player,TF1_ZONE_GRAVEYARD,card.index);
 move=(Tf1OffFieldEntryToHandFunction)tf1_engine_address(TF1_DUEL_GRAVEYARD_ENTRY_TO_HAND_OFFSET);
 return move(c,card.player,entry)?TF1_STATUS_OK:TF1_STATUS_TARGET_UNAVAILABLE;
}
Tf1Status effect_special_summon_selected_facedown(Tf1EffectContext *c,unsigned operand,Tf1OffFieldZone zone)
{
 typedef int (*Summon)(int,const void *,int,int,int);
 Tf1OffFieldCard card;Tf1Status status;const void *entry;int destination;
 if(!c)return TF1_STATUS_INVALID_ARGUMENT;
 status=get_selected_off_field_card_in_zone(c,operand,zone,&card);if(status!=TF1_STATUS_OK)return status;
 destination=get_effect_controller(c);
 if(!condition_can_special_summon_to_player(destination)||!condition_card_is_monster(card.card_id)||
    !special_summon_authorized(destination,card.player,zone,card.index,card.card_id,TF1_SPECIAL_SUMMON_STANDARD_EFFECT))
  return TF1_STATUS_TARGET_UNAVAILABLE;
 entry=off_field_entry(card.player,zone,card.index);if(!entry)return TF1_STATUS_TARGET_UNAVAILABLE;
 (void)((Summon)tf1_engine_address(0x219D8u))(destination,entry,0,1,0);
 return TF1_STATUS_OK;
}


int condition_can_mill_top_deck_cost(Tf1EffectContext *c,unsigned count)
{
 unsigned i,raw,serial;int player;const uint32_t *entry;
 if(!c||!engine_ready()||!count||count>65535u)return 0;
 player=get_effect_controller(c);
 if(get_off_field_zone_count(player,TF1_ZONE_DECK)<(int)count)return 0;
 for(i=0;i<count;++i){
  entry=off_field_entry(player,TF1_ZONE_DECK,i);if(!entry)return 0;
  raw=*entry;if(!(raw&TF1_CARD_ID_MASK))return 0;
  serial=((raw>>13)&1u)|(((raw>>22)&255u)<<1);
  if(!((int (*)(unsigned))tf1_engine_address(0xD87B8u))(serial))return 0;
 }
 return 1;
}
int cost_mill_top_deck(Tf1EffectContext *c,unsigned count)
{
 if(!condition_can_mill_top_deck_cost(c,count))return 0;
 ((void (*)(int,unsigned,int))tf1_engine_address(0xBEFECu))(get_effect_controller(c),count,0);
 return 1;
}
/* Preserve the old operation under its correct name. BEFF4 forces banish;
 * no native cost bit is invented. Payment timing is the prepare_cost stage. */
int cost_banish_top_deck(Tf1EffectContext *c,unsigned count)
{
 int player;
 if(!c||!engine_ready()||!count||count>65535u)return 0;
 player=get_effect_controller(c);if(get_off_field_zone_count(player,TF1_ZONE_DECK)<(int)count)return 0;
 ((void (*)(int,unsigned,int))tf1_engine_address(0xBEFF4u))(player,count,0);
 return 1;
}
Tf1Status effect_banish_selected_deck_facedown(Tf1EffectContext *c,unsigned operand)
{
 typedef void (*Banish)(int,unsigned,unsigned);
 Tf1OffFieldCard card;Tf1Status status;const uint32_t *entry;uint32_t raw;
 status=get_selected_off_field_card_in_zone(c,operand,TF1_ZONE_DECK,&card);
 if(status!=TF1_STATUS_OK)return status;
 if(get_off_field_zone_count(card.player,TF1_ZONE_DECK)<=(int)card.index)return TF1_STATUS_TARGET_UNAVAILABLE;
 entry=off_field_entry(card.player,TF1_ZONE_DECK,card.index);if(!entry)return TF1_STATUS_TARGET_UNAVAILABLE;
 raw=*entry;
 if((((raw>>13)&1u)|(((raw>>22)&255u)<<1))!=card.identity)return TF1_STATUS_TARGET_UNAVAILABLE;
 ((Banish)tf1_engine_address(0xBF72Cu))(card.player,card.identity,0x80u);
 return TF1_STATUS_OK;
}

/* Revalidate split serial before applying a command bound to an off-field copy. */
static Tf1Status checked_selected_entry(Tf1EffectContext *c,unsigned operand,
 Tf1OffFieldZone zone,Tf1OffFieldCard *card,const void **entry)
{
 uint32_t raw;Tf1Status status=get_selected_off_field_card_in_zone(c,operand,zone,card);
 if(status!=TF1_STATUS_OK)return status;
 if(get_off_field_zone_count(card->player,zone)<=(int)card->index)return TF1_STATUS_TARGET_UNAVAILABLE;
 *entry=off_field_entry(card->player,zone,card->index);if(!*entry)return TF1_STATUS_TARGET_UNAVAILABLE;
 raw=*(const uint32_t *)*entry;
 if((((raw>>13)&1u)|(((raw>>22)&255u)<<1))!=card->identity)return TF1_STATUS_TARGET_UNAVAILABLE;
 return TF1_STATUS_OK;
}
Tf1Status effect_send_selected_fusion_deck_to_graveyard(Tf1EffectContext *c,unsigned operand)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;
 status=checked_selected_entry(c,operand,TF1_ZONE_FUSION_DECK,&card,&entry);
 if(status!=TF1_STATUS_OK)return status;
 ((void (*)(int,unsigned,int))tf1_engine_address(0xBEFFCu))(card.player,card.identity,0);
 return TF1_STATUS_OK;
}
Tf1Status effect_special_summon_selected_deck_to_opponent(Tf1EffectContext *c,unsigned operand)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;int dest;
 status=checked_selected_entry(c,operand,TF1_ZONE_DECK,&card,&entry);
 if(status!=TF1_STATUS_OK)return status;
 dest=1-get_effect_controller(c);
 if(card.player!=get_effect_controller(c)||!condition_can_special_summon_to_player(dest)||
 !condition_card_is_monster(card.card_id)||!special_summon_authorized(dest,card.player,TF1_ZONE_DECK,
 card.index,card.card_id,TF1_SPECIAL_SUMMON_STANDARD_EFFECT))return TF1_STATUS_TARGET_UNAVAILABLE;
 ((void (*)(int,const void *,int,int,int))tf1_engine_address(0x219D8u))(dest,entry,1,1,0);
 return TF1_STATUS_OK;
}
Tf1Status effect_set_selected_hand_level_until_end_turn(Tf1EffectContext *c,unsigned operand,unsigned level)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;
 if(level<1||level>12)return TF1_STATUS_INVALID_ARGUMENT;
 status=checked_selected_entry(c,operand,TF1_ZONE_HAND,&card,&entry);
 if(status!=TF1_STATUS_OK)return status;
 if(!condition_card_is_monster(card.card_id))return TF1_STATUS_TARGET_UNAVAILABLE;
 /* Native Level Conversion Lab records are global at player0 position11. */
 ((void (*)(int,unsigned,unsigned,unsigned))tf1_engine_address(0xC04ECu))(
 0,6361u,1u,card.identity|(level<<12));
 return TF1_STATUS_OK;
}

int condition_card_is_spell(uint16_t id)
{return card_property(TF1_DUEL_CARD_BASE_TYPE_OFFSET,id)==0x16;}
int condition_card_is_nonfield_spell(uint16_t id)
{return condition_card_is_spell(id)&&card_property(0xFC108u,id)!=2;}
int condition_has_free_spell_trap_zone(int player)
{
 unsigned pos;
 if(!engine_ready()||!condition_is_valid_player(player))return 0;
 for(pos=5;pos<10;++pos)if(!get_field_card_id_in_any_zone(player,(int)pos))return 1;
 return 0;
}
Tf1Status effect_banish_selected_hand_facedown(Tf1EffectContext *c,unsigned operand)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;
 status=checked_selected_entry(c,operand,TF1_ZONE_HAND,&card,&entry);
 if(status!=TF1_STATUS_OK)return status;
 /* Hand wrapper retains its native event0x1E publication after CMD33. */
 ((void (*)(int,const void *,unsigned))tf1_engine_address(0xC39D4u))(
 card.player,entry,0x80u);
 return TF1_STATUS_OK;
}
Tf1Status effect_revive_source_facedown(Tf1EffectContext *c)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;int dest;
 status=get_effect_source_off_field(c,TF1_ZONE_GRAVEYARD,&card);
 if(status!=TF1_STATUS_OK)return status;
 dest=get_effect_controller(c);
 if(!condition_card_is_monster(card.card_id)||!condition_can_special_summon_to_player(dest)||!special_summon_authorized(dest,
 card.player,TF1_ZONE_GRAVEYARD,card.index,card.card_id,TF1_SPECIAL_SUMMON_STANDARD_EFFECT))return TF1_STATUS_TARGET_UNAVAILABLE;
 entry=off_field_entry(card.player,TF1_ZONE_GRAVEYARD,card.index);
 ((void (*)(int,const void *,int,int,int))tf1_engine_address(0x219D8u))(dest,entry,0,1,0);
 return TF1_STATUS_OK;
}
Tf1Status effect_special_summon_selected_fusion_deck(Tf1EffectContext *c,unsigned operand)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;int dest;
 status=checked_selected_entry(c,operand,TF1_ZONE_FUSION_DECK,&card,&entry);
 if(status!=TF1_STATUS_OK)return status;
 dest=get_effect_controller(c);
 if(card.player!=dest||!condition_can_special_summon_to_player(dest)||!condition_card_is_monster(card.card_id))return TF1_STATUS_TARGET_UNAVAILABLE;
 ((void (*)(int,const void *,int,int,int))tf1_engine_address(0x219D8u))(dest,entry,1,0,0);
 return TF1_STATUS_OK;
}
Tf1Status effect_set_selected_deck_spell(Tf1EffectContext *c,unsigned operand)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;unsigned pos;int player;
 status=checked_selected_entry(c,operand,TF1_ZONE_DECK,&card,&entry);
 if(status!=TF1_STATUS_OK)return status;
 player=get_effect_controller(c);
 if(card.player!=player||!condition_card_is_nonfield_spell(card.card_id))return TF1_STATUS_TARGET_UNAVAILABLE;
 for(pos=5;pos<10;++pos)if(!get_field_card_id_in_any_zone(player,(int)pos))break;
 if(pos==10)return TF1_STATUS_TARGET_UNAVAILABLE;
 ((void (*)(int,int,unsigned,int,unsigned,unsigned,unsigned))tf1_engine_address(0xC440Cu))(
 player,TF1_ZONE_DECK,card.identity,player,pos,0,0);
 return TF1_STATUS_OK;
}
Tf1Status effect_add_named_deck_card_to_hand(Tf1EffectContext *c,uint16_t name)
{
 int player,n;unsigned i;const void *entry;
 if(!c||!name||name>8191)return TF1_STATUS_INVALID_ARGUMENT;
 if(!engine_ready())return TF1_STATUS_ENGINE_UNAVAILABLE;
 player=get_effect_controller(c);n=get_off_field_zone_count(player,TF1_ZONE_DECK);
 if(n<0)return TF1_STATUS_TARGET_UNAVAILABLE;
 for(i=0;i<(unsigned)n;++i){
  entry=off_field_entry(player,TF1_ZONE_DECK,i);
  if(((int (*)(uint16_t,uint16_t))tf1_engine_address(0xFC148u))(off_field_entry_card_id(entry),name)){
   return ((int (*)(int,const void *))tf1_engine_address(TF1_DUEL_DECK_SELECTED_TO_HAND_OFFSET))(
    player,entry)?TF1_STATUS_OK:TF1_STATUS_TARGET_UNAVAILABLE;
  }
 }
 return TF1_STATUS_TARGET_UNAVAILABLE;
}

int get_named_card_count_in_zone(int player,Tf1OffFieldZone zone,uint16_t name)
{
 int n,count=0;unsigned i;const void *entry;
 if(!name||name>8191)return -1;
 n=get_off_field_zone_count(player,zone);if(n<0)return -1;
 for(i=0;i<(unsigned)n;++i){entry=off_field_entry(player,zone,i);
  if(entry&&((int (*)(uint16_t,uint16_t))tf1_engine_address(0xFC148u))(off_field_entry_card_id(entry),name))++count;
 }
 return count;
}
Tf1Status effect_special_summon_source_hand_facedown(Tf1EffectContext *c)
{
 Tf1OffFieldCard card;const void *entry;Tf1Status status;int dest;
 status=get_effect_source_off_field(c,TF1_ZONE_HAND,&card);if(status!=TF1_STATUS_OK)return status;
 dest=get_effect_controller(c);
 if(!condition_card_is_monster(card.card_id)||!condition_can_special_summon_to_player(dest)||
 !special_summon_authorized(dest,card.player,TF1_ZONE_HAND,card.index,card.card_id,TF1_SPECIAL_SUMMON_STANDARD_EFFECT))return TF1_STATUS_TARGET_UNAVAILABLE;
 entry=off_field_entry(card.player,TF1_ZONE_HAND,card.index);
 ((void (*)(int,const void *,int,int,int))tf1_engine_address(0x219D8u))(dest,entry,0,1,0);
 return TF1_STATUS_OK;
}
