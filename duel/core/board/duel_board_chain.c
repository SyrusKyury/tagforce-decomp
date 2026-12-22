#include <stddef.h>
#include <string.h>

#include "../rules/chain-order/duel_chain_run.h"
#include "../rules/cost/duel_cost.h"
#include "duel_board_internal.h"

_Static_assert(ORDER_SEG_MAX * 4u == 32u, "an order fits in one parameter");

int board_ask(DuelSessionState *s, RuleOutput *out, BoardQuestion question, uint8_t side) {
    DuelBoard *board = &s->board;
    if (decision_id_issue(&board->decisions, &out->decision) != IDS2_OK ||
        core_check_decision(&s->core, out->decision) != SUBMIT_OK) {
        return 0;
    }
    board->fx.question = (uint8_t)question;
    board->fx.asked_side = side;
    out->next = RULE_NEED_DECISION;
    out->actor.value = board_active_seat(board, side);
    return 1;
}

/* The card the open window is about still stands on the field as it did. */
static int window_card_stands(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    return fx->window != BOARD_WINDOW_NONE &&
           ids_ref_check(&board->ids, fx->window_card) == IDS_OK &&
           board_is_at(board, fx->window_card.instance,
                       board_side_zone(fx->window_side, ZONE_MONSTER));
}

int board_open_window(DuelBoard *board, BoardWindow window, uint8_t side, InstanceId card) {
    BoardChain *fx = &board->fx;
    fx->window = (uint8_t)window;
    fx->window_side = side;
    fx->priority = board->turn.player;
    fx->passes = 0u;
    return board_current_ref(board, card, &fx->window_card);
}

/* The slot zone a Spell or Trap card of `side` lies in once it is set or activated. */
static ZoneId spell_place(uint8_t side, const CardFacts *facts) {
    int field = facts->effect_count > 0u && facts->effect[0].placement == EFFECT_IS_FIELD;
    return board_side_zone(side, field ? ZONE_FIELD : ZONE_SPELL_TRAP);
}

/* Field cards cannot be set: they are activated from the hand and replace the one that lies there.
 */
int board_can_set(const DuelSessionState *s, uint8_t side, InstanceId card) {
    CardFacts facts;
    return board_in_hand(&s->board, side, card) && board_facts(s, card, &facts) &&
           !facts.is_monster && facts.effect_count > 0u &&
           facts.effect[0].placement != EFFECT_IS_FIELD &&
           board_free_slots(&s->board, side, ZONE_SPELL_TRAP) > 0u;
}

int board_set_card(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card) {
    DuelBoard *board = &s->board;
    ZoneId zone = board_side_zone(side, ZONE_SPELL_TRAP);
    uint32_t slot = board_free_slot(board, zone);
    CardRef fresh;
    if (!board_put_on_field(board, card, zone, &fresh)) {
        return 0;
    }
    board->face_down[card.value - 1u] = 1u;
    board->set_turn[card.value - 1u] = board->turn.turn;
    return board_emit(ctx, JOURNAL_KIND_SET, board_active_seat(board, side), card.value, slot);
}

/* ---- what may be chosen -------------------------------------------------------------------- */

static int is_in_pool(const DuelSessionState *s, uint8_t side, uint8_t pool, InstanceId card) {
    const DuelBoard *board = &s->board;
    uint8_t foe = (uint8_t)(1u - side);
    uint8_t seat = board_active_seat(board, side);
    int own;
    int other;
    switch (pool) {
    case EFFECT_POOL_OPPONENT_MONSTER:
    case EFFECT_POOL_OWN_MONSTER:
    case EFFECT_POOL_ANY_MONSTER:
        own = board_is_at(board, card, board_side_zone(side, ZONE_MONSTER));
        other = board_is_at(board, card, board_side_zone(foe, ZONE_MONSTER));
        return (own && pool != EFFECT_POOL_OPPONENT_MONSTER) ||
               (other && pool != EFFECT_POOL_OWN_MONSTER);
    case EFFECT_POOL_WINDOW_MONSTER:
        return window_card_stands(board) && board->fx.window_card.instance.value == card.value;
    case EFFECT_POOL_OPPONENT_SPELL_TRAP:
    case EFFECT_POOL_OWN_SPELL_TRAP:
    case EFFECT_POOL_ANY_SPELL_TRAP:
        own = board_is_at(board, card, board_side_zone(side, ZONE_SPELL_TRAP)) ||
              board_is_at(board, card, board_side_zone(side, ZONE_FIELD));
        other = board_is_at(board, card, board_side_zone(foe, ZONE_SPELL_TRAP)) ||
                board_is_at(board, card, board_side_zone(foe, ZONE_FIELD));
        return (own && pool != EFFECT_POOL_OPPONENT_SPELL_TRAP) ||
               (other && pool != EFFECT_POOL_OWN_SPELL_TRAP);
    case EFFECT_POOL_OPPONENT_GRAVE:
    case EFFECT_POOL_OWN_GRAVE:
    case EFFECT_POOL_ANY_GRAVE:
        own = board_is_at(board, card, board_side_zone(side, ZONE_GRAVEYARD));
        other = board_is_at(board, card, board_side_zone(foe, ZONE_GRAVEYARD));
        return (own && pool != EFFECT_POOL_OPPONENT_GRAVE) ||
               (other && pool != EFFECT_POOL_OWN_GRAVE);
    case EFFECT_POOL_OWN_BANISHED:
        return board_is_at(board, card, board_side_zone(side, ZONE_BANISHED));
    case EFFECT_POOL_OWN_HAND:
        return board_is_at(board, card, board_zone(board, seat, ZONE_HAND));
    case EFFECT_POOL_OWN_DECK:
        return board_is_at(board, card, board_zone(board, seat, ZONE_DECK));
    case EFFECT_POOL_FUSION:
        return board_is_at(board, card, board_zone(board, seat, ZONE_EXTRA)) &&
               board_summon_possible(s, BOARD_SUMMON_FUSION, side, card);
    case EFFECT_POOL_RITUAL:
        return board_is_at(board, card, board_zone(board, seat, ZONE_HAND)) &&
               board_summon_possible(s, BOARD_SUMMON_RITUAL, side, card);
    default:
        return 0;
    }
}

/* The filter is asked before the pool: looking for the materials of a summon is the slow part. */
int board_is_candidate(const DuelSessionState *s, uint8_t side, InstanceId source,
                       const EffectChoice *choice, InstanceId card) {
    int spells = choice->pool >= EFFECT_POOL_OPPONENT_SPELL_TRAP &&
                 choice->pool <= EFFECT_POOL_ANY_SPELL_TRAP;
    if (spells && card.value == source.value) {
        return 0; /* the card that is being used is not a choice for itself */
    }
    return board_passes_filter(s, source, &choice->filter, card, 0) &&
           is_in_pool(s, side, choice->pool, card);
}

/* A target of an activation; a pick is not a target and ignores the protection. */
static int is_target(const DuelSessionState *s, uint8_t side, InstanceId source,
                     const EffectChoice *choice, InstanceId card) {
    ZoneId at = {0u, 0u};
    if (!board_is_candidate(s, side, source, choice, card)) {
        return 0;
    }
    return zones_locate(&s->board.zones, card, &at) == ZONES_OK &&
           (at.kind != (uint8_t)ZONE_MONSTER || at.player == side ||
            (board_passives(s, card) & EFFECT_PASSIVE_NOT_TARGETED) == 0u);
}

void board_declare(const DuelBoard *board, InstanceId card, DeclaredTarget *out) {
    InstanceId at = {0u};
    memset(out, 0, sizeof *out);
    (void)board_current_ref(board, card, &out->held);
    (void)zones_locate(&board->zones, card, &out->zone);
    while (out->position < zones_capacity((ZoneKind)out->zone.kind) &&
           (zones_at(&board->zones, out->zone, out->position, &at) != ZONES_OK ||
            at.value != card.value)) {
        out->position++;
    }
}

static int is_among(const InstanceId *list, uint32_t count, InstanceId card) {
    for (uint32_t i = 0u; i < count; i++) {
        if (list[i].value == card.value) {
            return 1;
        }
    }
    return 0;
}

static int is_declared(const DeclaredTarget *list, uint32_t count, InstanceId card) {
    for (uint32_t i = 0u; i < count; i++) {
        if (list[i].held.instance.value == card.value) {
            return 1;
        }
    }
    return 0;
}

/* Whether the card of the activation is one of the monsters or hand cards its cost may take. It is
 * not: it pays with itself only through `self_cost`. */
static int can_choose_for_activation(const DuelSessionState *s, uint8_t question, InstanceId card) {
    const BoardActivation *act = &s->board.fx.act;
    CardFacts facts;
    if (!act->active || !board_facts(s, act->card.instance, &facts) ||
        act->effect >= facts.effect_count) {
        return 0;
    }
    const EffectPlan *plan = &facts.effect[act->effect];
    int itself = card.value == act->card.instance.value;
    switch (question) {
    case BOARD_ASK_TARGET:
        return act->target_count < plan->target.count &&
               !is_declared(act->target, act->target_count, card) && !(itself && plan->self_cost) &&
               is_target(s, act->side, act->card.instance, &plan->target, card);
    case BOARD_ASK_TRIBUTE:
        return act->tribute_count < plan->tribute_cost && !itself &&
               !is_among(act->tribute, act->tribute_count, card) &&
               !is_declared(act->target, act->target_count, card) &&
               board_is_at(&s->board, card, board_side_zone(act->side, ZONE_MONSTER)) &&
               (board_passives(s, card) & EFFECT_PASSIVE_NOT_TRIBUTED) == 0u;
    case BOARD_ASK_DISCARD:
        return act->discard_count < plan->discard_cost && !itself &&
               !is_among(act->discard, act->discard_count, card) &&
               board_in_hand(&s->board, act->side, card);
    default:
        return 0;
    }
}

static int can_pick(const DuelSessionState *s, InstanceId card) {
    const BoardChain *fx = &s->board.fx;
    ChainLink top;
    CardFacts facts;
    if (fx->chain.state != CHAIN_RESOLVING || chain_top(&fx->chain, &top) != CHAIN_OK) {
        return 0;
    }
    const BoardLink *entry = &fx->link[fx->chain.count - 1u];
    if (!board_facts(s, entry->card.instance, &facts) || entry->effect >= facts.effect_count) {
        return 0;
    }
    const EffectChoice *pick = &facts.effect[entry->effect].pick;
    return fx->pick.count < pick->count && !is_declared(fx->pick.card, fx->pick.count, card) &&
           board_is_candidate(s, top.controller.value, entry->card.instance, pick, card);
}

static int can_choose(const DuelSessionState *s, uint8_t question, InstanceId card) {
    if (card.value == 0u || card.value > s->board.ids.count) {
        return 0;
    }
    if (question == BOARD_ASK_MATERIAL) {
        return board_can_use_material(s, card);
    }
    return question == BOARD_ASK_PICK ? can_pick(s, card)
                                      : can_choose_for_activation(s, question, card);
}

static int choose(DuelBoard *board, uint8_t question, InstanceId card) {
    BoardChain *fx = &board->fx;
    BoardActivation *act = &fx->act;
    switch (question) {
    case BOARD_ASK_TARGET:
        board_declare(board, card, &act->target[act->target_count++]);
        return 1;
    case BOARD_ASK_TRIBUTE:
        act->tribute[act->tribute_count++] = card;
        return 1;
    case BOARD_ASK_DISCARD:
        act->discard[act->discard_count++] = card;
        return 1;
    case BOARD_ASK_PICK:
        board_declare(board, card, &fx->pick.card[fx->pick.count++]);
        return 1;
    case BOARD_ASK_MATERIAL:
        fx->summon.material[fx->summon.count++] = card;
        return 1;
    default:
        return 0;
    }
}

int board_select(DuelSessionState *s, RuleOutput *out, BoardQuestion question, uint8_t side,
                 uint32_t missing, int *none) {
    uint32_t n = 0u;
    InstanceId first = {0u};
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        if (can_choose(s, (uint8_t)question, (InstanceId){id})) {
            first.value = n++ == 0u ? id : first.value;
        }
    }
    *none = n < missing;
    if (*none) {
        return 1;
    }
    return n == missing ? choose(&s->board, (uint8_t)question, first)
                        : board_ask(s, out, question, side);
}

/* ---- whether an effect may be used ---------------------------------------------------------- */

int board_condition_holds(const DuelSessionState *s, const CardFacts *facts, InstanceId card,
                          uint8_t effect, uint8_t side, InstanceId event_card, uint8_t event_side) {
    EffectCall call;
    if ((facts->effect[effect].scripted & EFFECT_SCRIPTED_CONDITION) == 0u) {
        return 1;
    }
    memset(&call, 0, sizeof call);
    call.card = card;
    call.effect = effect;
    call.side = side;
    call.event_card = event_card;
    call.event_side = event_side;
    return s->catalog.hooks.condition != NULL &&
           ids_definition_of(&s->board.ids, card, &call.definition) == IDS_OK &&
           s->catalog.hooks.condition(s->catalog.data, s, &call) == 1;
}

/* Pays the life points and counts the discards of `plan` in a copy of the resources. */
static int pay_in_pool(const DuelBoard *board, uint8_t side, const EffectPlan *plan,
                       uint32_t usable_hand, ChainLinkId link, CostPool *pool) {
    CostLedger ledger;
    cost_ledger_init(&ledger);
    memset(pool, 0, sizeof *pool);
    pool->lp[0] = board->lp[0];
    pool->lp[1] = board->lp[1];
    pool->hand[side] = usable_hand;
    PlayerId payer = {side};
    return (plan->lp_cost == 0u ||
            cost_pay(&ledger, pool, link, payer, COST_LP, plan->lp_cost) == COST_OK) &&
           (plan->discard_cost == 0u ||
            cost_pay(&ledger, pool, link, payer, COST_DISCARD, plan->discard_cost) == COST_OK);
}

/* Targets and tributes may compete for the same monsters: with both there must be enough for both
 * whatever the player picks. */
static int enough_monsters(const DuelSessionState *s, uint8_t side, InstanceId card,
                           const EffectPlan *plan) {
    uint32_t targets = 0u;
    uint32_t tributes = 0u;
    uint32_t both = 0u;
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        InstanceId c = {id};
        int target = plan->target.count > 0u && !(plan->self_cost && id == card.value) &&
                     is_target(s, side, card, &plan->target, c);
        int tribute =
            plan->tribute_cost != 0u && id != card.value &&
            board_is_at(&s->board, c, board_side_zone(side, ZONE_MONSTER)) &&
            (board_passives(s, c) & EFFECT_PASSIVE_NOT_TRIBUTED) == 0u;
        targets += target ? 1u : 0u;
        tributes += tribute ? 1u : 0u;
        both += target && tribute ? 1u : 0u;
    }
    uint32_t lost = both < plan->target.count ? both : plan->target.count;
    return targets >= plan->target.count &&
           (plan->tribute_cost == 0u || tributes >= (uint32_t)plan->tribute_cost + lost);
}

/* Cost, targets and operations are possible for `side`. The timing is not looked at. */
static int effect_possible(const DuelSessionState *s, uint8_t side, InstanceId card,
                           const EffectPlan *plan) {
    const DuelBoard *board = &s->board;
    ZoneId hand = board_zone(board, board_active_seat(board, side), ZONE_HAND);
    uint32_t usable = zones_count(&board->zones, hand) - (board_is_at(board, card, hand) ? 1u : 0u);
    CostPool pool;
    if (plan->self_cost && (board_passives(s, card) & EFFECT_PASSIVE_NOT_TRIBUTED) != 0u) {
        return 0; /* a monster of the field pays with itself by a tribute */
    }
    return pay_in_pool(board, side, plan, usable, (ChainLinkId){1u}, &pool) &&
           enough_monsters(s, side, card, plan) && board_ops_possible(s, side, card, plan);
}

static int when_holds(const DuelBoard *board, uint8_t side, uint8_t when) {
    const BoardChain *fx = &board->fx;
    ChainLink top;
    switch (when) {
    case EFFECT_WHEN_ANY:
        return 1;
    case EFFECT_WHEN_OPPONENT_ATTACKS:
        return fx->window == BOARD_WINDOW_ATTACK && fx->window_side != side &&
               window_card_stands(board);
    case EFFECT_WHEN_OPPONENT_SUMMONS:
        return fx->window == BOARD_WINDOW_SUMMON && fx->window_side != side &&
               window_card_stands(board);
    case EFFECT_WHEN_OPPONENT_ACTIVATES:
        return fx->chain.state == CHAIN_BUILDING && chain_top(&fx->chain, &top) == CHAIN_OK &&
               top.controller.value != side;
    default:
        return 0;
    }
}

/* The card lies face up on the own field, or in the hand or graveyard the effect works from. */
static int is_in_place(const DuelBoard *board, uint8_t side, InstanceId card, uint8_t place) {
    ZoneId at = {0u, 0u};
    switch (place) {
    case EFFECT_FROM_FIELD:
        return board_on_field(board, card, &at) && at.player == side &&
               !board->face_down[card.value - 1u];
    case EFFECT_FROM_HAND:
        return board_in_hand(board, side, card);
    default:
        return board_is_at(board, card, board_side_zone(side, ZONE_GRAVEYARD));
    }
}

/* The place and the turn allow this timing. */
static int timing_holds(const DuelBoard *board, uint8_t side, InstanceId card,
                        const EffectPlan *plan) {
    int own_turn = board->turn.player == side;
    int open = board->fx.window == BOARD_WINDOW_NONE && board->fx.chain.state == CHAIN_IDLE;
    int main =
        own_turn && open && (board->turn.phase == PHASE_MAIN1 || board->turn.phase == PHASE_MAIN2);
    uint32_t index = card.value - 1u;
    int hand =
        board_in_hand(board, side, card) &&
        (plan->placement == EFFECT_IS_FIELD || board_free_slots(board, side, ZONE_SPELL_TRAP) > 0u);
    int set =
        board_is_at(board, card, board_side_zone(side, ZONE_SPELL_TRAP)) && board->face_down[index];
    int ready = set && board->set_turn[index] < board->turn.turn;
    switch (plan->timing) {
    case EFFECT_NORMAL_SPELL:
        return main && (hand || set);
    case EFFECT_QUICK_SPELL:
        return (own_turn && hand) || ready;
    case EFFECT_TRAP:
    case EFFECT_COUNTER_TRAP:
        return ready;
    case EFFECT_IGNITION:
        return main && is_in_place(board, side, card, plan->place);
    case EFFECT_QUICK:
        return is_in_place(board, side, card, plan->place);
    default:
        return 0; /* trigger effects are offered by the board, never activated freely */
    }
}

static int is_used_up(const DuelBoard *board, InstanceId card, uint32_t effect) {
    return board->used_turn[card.value - 1u] == board->turn.turn &&
           (board->used_effects[card.value - 1u] >> effect & 1u) != 0u;
}

/* An effect of a card that already waits on the chain cannot be stacked on itself. */
static int is_on_chain(const BoardChain *fx, InstanceId card, uint32_t effect) {
    for (uint32_t i = 0u; i < fx->chain.count; i++) {
        if (fx->link[i].card.instance.value == card.value && fx->link[i].effect == effect) {
            return 1;
        }
    }
    return 0;
}

int board_can_activate(const DuelSessionState *s, uint8_t side, InstanceId card, uint32_t effect) {
    const DuelBoard *board = &s->board;
    ZoneId at = {0u, 0u};
    CardFacts facts;
    if (card.value == 0u || card.value > board->ids.count || effect >= CARD_EFFECTS_MAX ||
        zones_locate(&board->zones, card, &at) != ZONES_OK || at.player % BOARD_SIDES != side ||
        at.kind == (uint8_t)ZONE_DECK || at.kind == (uint8_t)ZONE_EXTRA ||
        !board_facts(s, card, &facts) || effect >= facts.effect_count) {
        return 0;
    }
    const EffectPlan *plan = &facts.effect[effect];
    if (!timing_holds(board, side, card, plan) || !when_holds(board, side, plan->when) ||
        (plan->once_per_turn && is_used_up(board, card, effect)) ||
        is_on_chain(&board->fx, card, effect)) {
        return 0;
    }
    if (board->fx.chain.state == CHAIN_BUILDING &&
        (board->fx.chain.count >= CHAIN_MAX_LINKS ||
         !chain_can_respond(&board->fx.chain, effect_speed(plan->timing)))) {
        return 0;
    }
    return board_condition_holds(s, &facts, card, (uint8_t)effect, side, (InstanceId){0u}, 0u) &&
           effect_possible(s, side, card, plan);
}

static int can_respond(const DuelSessionState *s, uint8_t side) {
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        for (uint32_t effect = 0u; effect < CARD_EFFECTS_MAX; effect++) {
            if (board_can_activate(s, side, (InstanceId){id}, effect)) {
                return 1;
            }
        }
    }
    return 0;
}

/* ---- activation ----------------------------------------------------------------------------- */

int board_begin_activation(DuelSessionState *s, uint8_t side, InstanceId card, uint8_t effect) {
    BoardActivation *act = &s->board.fx.act;
    memset(act, 0, sizeof *act);
    act->active = 1u;
    act->side = side;
    act->effect = effect;
    return board_current_ref(&s->board, card, &act->card);
}

/* The activated Spell or Trap card lies face up on the field; any other card stays where it is. */
static int reveal(DuelSessionState *s, StepContext *ctx, BoardActivation *act,
                  const CardFacts *facts) {
    DuelBoard *board = &s->board;
    InstanceId old = {0u};
    if (facts->is_monster || act->effect != 0u) {
        return 1;
    }
    if (!board_in_hand(board, act->side, act->card.instance)) {
        board->face_down[act->card.instance.value - 1u] = 0u;
        return 1;
    }
    ZoneId zone = spell_place(act->side, facts);
    if (zone.kind == (uint8_t)ZONE_FIELD && zones_at(&board->zones, zone, 0u, &old) == ZONES_OK &&
        !board_move_card(s, ctx, old, ZONE_GRAVEYARD, CAUSE_RULE, 1)) {
        return 0;
    }
    return board_put_on_field(board, act->card.instance, zone, &act->card);
}

static int pay_with_cards(DuelSessionState *s, StepContext *ctx, const BoardActivation *act,
                          const EffectPlan *plan) {
    const DuelBoard *board = &s->board;
    for (uint32_t i = 0u; i < act->tribute_count; i++) {
        if (!board_move_card(s, ctx, act->tribute[i], ZONE_GRAVEYARD, CAUSE_COST, 0)) {
            return 0;
        }
    }
    for (uint32_t i = 0u; i < act->discard_count; i++) {
        if (!board_move_card(s, ctx, act->discard[i], ZONE_GRAVEYARD, CAUSE_COST | CAUSE_DISCARD,
                             0)) {
            return 0;
        }
    }
    if (!plan->self_cost) {
        return 1;
    }
    uint32_t causes = board_in_hand(board, act->side, act->card.instance)
                          ? CAUSE_COST | CAUSE_DISCARD
                          : CAUSE_COST;
    return board_move_card(s, ctx, act->card.instance,
                           plan->place == EFFECT_FROM_GRAVEYARD ? ZONE_BANISHED : ZONE_GRAVEYARD,
                           causes, 0);
}

/* All choices are known: the card joins the chain and its cost is paid. */
static int commit_activation(DuelSessionState *s, StepContext *ctx, const CardFacts *facts) {
    DuelBoard *board = &s->board;
    BoardChain *fx = &board->fx;
    BoardActivation act = fx->act;
    const EffectPlan *plan = &facts->effect[act.effect];
    uint8_t seat = board_active_seat(board, act.side);
    uint8_t speed = effect_speed(plan->timing);
    if (act.trigger && fx->chain.state == CHAIN_BUILDING) {
        speed = 2u; /* simultaneous triggers join one chain, which refuses speed 1 as an answer */
    }
    ChainLinkId link = {0u};
    CostPool pool;
    if (!reveal(s, ctx, &act, facts) ||
        chain_add_link(&fx->chain, act.card.instance.value, (PlayerId){act.side}, speed,
                       act.effect + 1u, &link) != CHAIN_OK ||
        !pay_in_pool(board, act.side, plan, act.discard_count, link, &pool) ||
        !board_emit(ctx, JOURNAL_KIND_ACTIVATED, seat, act.card.instance.value,
                    link.value << 2 | act.effect)) {
        return 0;
    }
    BoardLink *entry = &fx->link[fx->chain.count - 1u];
    fx->link_count = fx->chain.count;
    memset(entry, 0, sizeof *entry);
    entry->card = act.card;
    entry->effect = act.effect;
    entry->event_card = act.event_card;
    entry->event_side = act.event_side;
    entry->target_count = act.target_count;
    memcpy(entry->target, act.target, sizeof entry->target);
    uint32_t index = act.card.instance.value - 1u;
    if (plan->once_per_turn) {
        if (board->used_turn[index] != board->turn.turn) {
            board->used_effects[index] = 0u;
        }
        board->used_turn[index] = board->turn.turn;
        board->used_effects[index] |= (uint8_t)(1u << act.effect);
    }
    memset(&fx->act, 0, sizeof fx->act);
    fx->priority = (uint8_t)(1u - act.side);
    fx->passes = 0u;
    if (!board_lose_life_points(board, ctx, act.side, plan->lp_cost) ||
        board->lp[act.side] != pool.lp[act.side]) {
        return 0;
    }
    return board->finish != BOARD_RUNNING || pay_with_cards(s, ctx, &act, plan);
}

static int activation_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out) {
    const BoardActivation *act = &s->board.fx.act;
    CardFacts facts;
    int none = 0;
    int done = 1;
    if (!board_facts(s, act->card.instance, &facts) || act->effect >= facts.effect_count) {
        return 0;
    }
    const EffectPlan *plan = &facts.effect[act->effect];
    if (act->target_count < plan->target.count) {
        done = board_select(s, out, BOARD_ASK_TARGET, act->side,
                            plan->target.count - act->target_count, &none);
    } else if (act->tribute_count < plan->tribute_cost) {
        done = board_select(s, out, BOARD_ASK_TRIBUTE, act->side,
                            plan->tribute_cost - act->tribute_count, &none);
    } else if (act->discard_count < plan->discard_cost) {
        done = board_select(s, out, BOARD_ASK_DISCARD, act->side,
                            plan->discard_cost - act->discard_count, &none);
    } else {
        return commit_activation(s, ctx, &facts);
    }
    return done && !none;
}

/* ---- responses ------------------------------------------------------------------------------ */

static int close_window(DuelSessionState *s, StepContext *ctx) {
    BoardChain *fx = &s->board.fx;
    int done = fx->window != BOARD_WINDOW_ATTACK || board_resolve_attack(s, ctx);
    fx->window = BOARD_WINDOW_NONE;
    memset(&fx->window_card, 0, sizeof fx->window_card);
    memset(&fx->attack_target, 0, sizeof fx->attack_target);
    fx->attack_slot = 0u;
    fx->passes = 0u;
    return done;
}

static int response_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out) {
    BoardChain *fx = &s->board.fx;
    if (fx->passes < BOARD_SIDES) {
        if (can_respond(s, fx->priority)) {
            return board_ask(s, out, BOARD_ASK_RESPONSE, fx->priority);
        }
        fx->passes++;
        fx->priority = (uint8_t)(1u - fx->priority);
        return 1;
    }
    if (fx->chain.state == CHAIN_BUILDING) {
        return chain_begin_resolution(&fx->chain) == CHAIN_OK;
    }
    return close_window(s, ctx);
}

/* ---- triggers ------------------------------------------------------------------------------- */

static int same_segment(const OrderSegment *segment, const BoardTrigger *trigger) {
    return segment->controller == trigger->pending.controller &&
           segment->mandatory == trigger->pending.mandatory;
}

/* The plan for the triggers that wait, with the choices made so far. `taken` marks the ones that
 * fit; a segment that is full leaves the rest for the next window. */
static int build_order(const DuelBoard *board, OrderPlan *plan, uint8_t taken[BOARD_TRIGGERS_MAX]) {
    const BoardChain *fx = &board->fx;
    PendingTrigger pending[ORDER_SEGMENTS * ORDER_SEG_MAX];
    uint32_t n = 0u;
    if (order_begin(plan, NULL, 0u, board->turn.player, 1u) != ORDER_OK) {
        return 0;
    }
    uint32_t used[ORDER_SEGMENTS] = {0u};
    for (uint32_t i = 0u; i < fx->waiting_count; i++) {
        taken[i] = 0u;
        for (uint32_t seg = 0u; seg < ORDER_SEGMENTS; seg++) {
            if (same_segment(&plan->seg[seg], &fx->waiting[i]) && used[seg] < ORDER_SEG_MAX) {
                used[seg]++;
                taken[i] = 1u;
                pending[n++] = fx->waiting[i].pending;
            }
        }
    }
    if (order_begin(plan, pending, n, board->turn.player, 1u) != ORDER_OK) {
        return 0;
    }
    for (uint32_t seg = 0u; seg < ORDER_SEGMENTS; seg++) {
        uint8_t perm[ORDER_SEG_MAX];
        for (uint32_t i = 0u; i < ORDER_SEG_MAX; i++) {
            perm[i] = (uint8_t)(fx->order_of[seg] >> (4u * i) & 15u);
        }
        if (fx->ordered[seg] && order_choose(plan, seg, perm, plan->seg[seg].count) != ORDER_OK) {
            return 0;
        }
    }
    return 1;
}

static int order_step(DuelSessionState *s, RuleOutput *out) {
    BoardChain *fx = &s->board.fx;
    OrderPlan plan;
    uint8_t taken[BOARD_TRIGGERS_MAX];
    PendingTrigger sequence[ORDER_SEGMENTS * ORDER_SEG_MAX];
    uint32_t n = 0u;
    if (!build_order(&s->board, &plan, taken)) {
        return 0;
    }
    int open = order_next_choice(&plan);
    if (open >= 0) {
        return board_ask(s, out, BOARD_ASK_ORDER, plan.seg[open].controller);
    }
    if (order_finish(&plan, sequence, ORDER_SEGMENTS * ORDER_SEG_MAX, &n) != ORDER_OK) {
        return 0;
    }
    memset(fx->queue, 0, sizeof fx->queue);
    for (uint32_t k = 0u; k < n; k++) {
        for (uint32_t i = 0u; i < fx->waiting_count; i++) {
            if (fx->waiting[i].pending.seq == sequence[k].seq) {
                fx->queue[k] = fx->waiting[i];
            }
        }
    }
    fx->queue_count = n;
    uint32_t kept = 0u;
    for (uint32_t i = 0u; i < fx->waiting_count; i++) {
        if (!taken[i]) {
            fx->waiting[kept++] = fx->waiting[i];
        }
    }
    memset(&fx->waiting[kept], 0, (BOARD_TRIGGERS_MAX - kept) * sizeof fx->waiting[0]);
    fx->waiting_count = kept;
    memset(fx->ordered, 0, sizeof fx->ordered);
    memset(fx->order_of, 0, sizeof fx->order_of);
    return 1;
}

static BoardTrigger take_trigger(BoardChain *fx) {
    BoardTrigger first = fx->queue[0];
    fx->queue_count--;
    memmove(&fx->queue[0], &fx->queue[1], fx->queue_count * sizeof fx->queue[0]);
    memset(&fx->queue[fx->queue_count], 0, sizeof fx->queue[0]);
    return first;
}

static uint8_t effect_of_key(uint32_t key) {
    return (uint8_t)(key % CARD_EFFECTS_MAX);
}

static int begin_trigger(DuelSessionState *s) {
    BoardTrigger t = take_trigger(&s->board.fx);
    if (!board_begin_activation(s, t.pending.controller, t.card.instance,
                                effect_of_key(t.pending.key))) {
        return 0;
    }
    s->board.fx.act.trigger = 1u;
    s->board.fx.act.event_card = t.event_card;
    s->board.fx.act.event_side = t.event_side;
    return 1;
}

/* The next trigger of the queue: dropped when it is impossible now, asked for when optional. */
static int trigger_step(DuelSessionState *s, RuleOutput *out) {
    BoardChain *fx = &s->board.fx;
    const BoardTrigger *next = &fx->queue[0];
    uint8_t effect = effect_of_key(next->pending.key);
    CardFacts facts;
    if (!board_facts(s, next->card.instance, &facts) || effect >= facts.effect_count) {
        return 0;
    }
    uint8_t side = next->pending.controller;
    const EffectPlan *plan = &facts.effect[effect];
    if (ids_ref_check(&s->board.ids, next->card) != IDS_OK || fx->chain.count >= CHAIN_MAX_LINKS ||
        (plan->once_per_turn && is_used_up(&s->board, next->card.instance, effect)) ||
        !effect_possible(s, side, next->card.instance, plan)) {
        (void)take_trigger(fx);
        return 1;
    }
    return next->pending.mandatory ? begin_trigger(s) : board_ask(s, out, BOARD_ASK_TRIGGER, side);
}

/* ---- the order of things --------------------------------------------------------------------- */

int board_chain_busy(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    return fx->act.active || fx->summon.kind != BOARD_SUMMON_NONE || fx->queue_count > 0u ||
           fx->waiting_count > 0u || fx->chain.state != CHAIN_IDLE ||
           fx->window != BOARD_WINDOW_NONE;
}

int board_chain_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out) {
    BoardChain *fx = &s->board.fx;
    if (fx->chain.state == CHAIN_RESOLVING) {
        return board_resolve_step(s, ctx, out);
    }
    if (fx->summon.kind != BOARD_SUMMON_NONE) {
        return board_summon_step(s, ctx, out, 0u);
    }
    if (fx->act.active) {
        return activation_step(s, ctx, out);
    }
    if (fx->queue_count > 0u) {
        return trigger_step(s, out);
    }
    if (fx->waiting_count > 0u && fx->chain.state == CHAIN_IDLE) {
        return order_step(s, out);
    }
    return response_step(s, ctx, out);
}

/* ---- answers -------------------------------------------------------------------------------- */

static int order_answer_valid(const DuelBoard *board, uint32_t packed) {
    OrderPlan plan;
    uint8_t taken[BOARD_TRIGGERS_MAX];
    uint8_t perm[ORDER_SEG_MAX];
    if (!build_order(board, &plan, taken)) {
        return 0;
    }
    int open = order_next_choice(&plan);
    if (open < 0) {
        return 0;
    }
    uint32_t count = plan.seg[open].count;
    for (uint32_t i = 0u; i < ORDER_SEG_MAX; i++) {
        perm[i] = (uint8_t)(packed >> (4u * i) & 15u);
        if (i >= count && perm[i] != 0u) {
            return 0;
        }
    }
    return order_choose(&plan, (uint32_t)open, perm, count) == ORDER_OK;
}

uint32_t board_order_triggers(const DuelSessionState *s, InstanceId out[ORDER_SEG_MAX]) {
    OrderPlan plan;
    uint8_t taken[BOARD_TRIGGERS_MAX];
    if (s == NULL || !s->core.pending.active || s->board.fx.question != BOARD_ASK_ORDER ||
        !build_order(&s->board, &plan, taken)) {
        return 0u;
    }
    int open = order_next_choice(&plan);
    if (open < 0) {
        return 0u;
    }
    for (uint32_t i = 0u; i < plan.seg[open].count; i++) {
        out[i].value = plan.seg[open].item[i].key / CARD_EFFECTS_MAX;
    }
    return plan.seg[open].count;
}

int board_answer_legal(const DuelSessionState *s, const Action *action) {
    const BoardChain *fx = &s->board.fx;
    InstanceId card = {action->param[0]};
    if (action->kind != BOARD_ACTION_ACTIVATE && action->param[1] != 0u) {
        return 0;
    }
    int passes = action->kind == BOARD_ACTION_PASS && card.value == 0u;
    switch (fx->question) {
    case BOARD_ASK_RESPONSE:
        return passes || (action->kind == BOARD_ACTION_ACTIVATE &&
                          board_can_activate(s, fx->asked_side, card, action->param[1]));
    case BOARD_ASK_TRIGGER:
        return passes || (action->kind == BOARD_ACTION_ACTIVATE && fx->queue_count > 0u &&
                          card.value == fx->queue[0].card.instance.value &&
                          action->param[1] == effect_of_key(fx->queue[0].pending.key));
    case BOARD_ASK_ORDER:
        return action->kind == BOARD_ACTION_ORDER && order_answer_valid(&s->board, card.value);
    default:
        return action->kind == BOARD_ACTION_CHOOSE && can_choose(s, fx->question, card);
    }
}

int board_apply_answer(DuelSessionState *s, StepContext *ctx, const Action *action) {
    BoardChain *fx = &s->board.fx;
    InstanceId card = {action->param[0]};
    OrderPlan plan;
    uint8_t taken[BOARD_TRIGGERS_MAX];
    int open;
    (void)ctx;
    switch (fx->question) {
    case BOARD_ASK_RESPONSE:
        if (action->kind == BOARD_ACTION_ACTIVATE) {
            return board_begin_activation(s, fx->asked_side, card, (uint8_t)action->param[1]);
        }
        fx->passes++;
        fx->priority = (uint8_t)(1u - fx->priority);
        return 1;
    case BOARD_ASK_TRIGGER:
        if (action->kind == BOARD_ACTION_ACTIVATE) {
            return begin_trigger(s);
        }
        (void)take_trigger(fx);
        return 1;
    case BOARD_ASK_ORDER:
        open = build_order(&s->board, &plan, taken) ? order_next_choice(&plan) : -1;
        if (open < 0) {
            return 0;
        }
        fx->ordered[open] = 1u;
        fx->order_of[open] = card.value;
        return 1;
    default:
        return choose(&s->board, fx->question, card);
    }
}

/* ---- invariants ----------------------------------------------------------------------------- */

static int ref_known(const DuelBoard *board, CardRef card) {
    return card.instance.value != 0u && card.instance.value <= board->ids.count &&
           card.incarnation.value != 0u &&
           card.incarnation.value <= board->ids.incarnation[card.instance.value - 1u].value;
}

static int cards_known(const DuelBoard *board, const InstanceId *card, uint32_t count,
                       uint32_t max) {
    if (count > max) {
        return 0;
    }
    for (uint32_t i = 0u; i < count; i++) {
        if (card[i].value == 0u || card[i].value > board->ids.count) {
            return 0;
        }
    }
    return 1;
}

static int targets_known(const DuelBoard *board, const DeclaredTarget *target, uint32_t count) {
    if (count > EFFECT_MAX_TARGETS) {
        return 0;
    }
    for (uint32_t i = 0u; i < count; i++) {
        if (!ref_known(board, target[i].held)) {
            return 0;
        }
    }
    return 1;
}

static int triggers_known(const DuelBoard *board, const BoardTrigger *list, uint32_t count,
                          uint32_t max) {
    if (count > max) {
        return 0;
    }
    for (uint32_t i = 0u; i < count; i++) {
        const PendingTrigger *p = &list[i].pending;
        if (!ref_known(board, list[i].card) ||
            p->key / CARD_EFFECTS_MAX != list[i].card.instance.value || p->group != 1u ||
            p->controller >= BOARD_SIDES || p->mandatory > 1u || p->seq == 0u ||
            p->seq > board->fx.next_arrival || list[i].event_side >= BOARD_SIDES ||
            list[i].event_card.value > board->ids.count) {
            return 0;
        }
    }
    return 1;
}

static int chain_holds(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    if ((fx->chain.state == CHAIN_IDLE) != (fx->chain.count == 0u) ||
        fx->link_count > CHAIN_MAX_LINKS || fx->link_count < fx->chain.count ||
        (fx->chain.state != CHAIN_RESOLVING && fx->link_count != fx->chain.count)) {
        return 0;
    }
    for (uint32_t i = 0u; i < fx->link_count; i++) {
        const BoardLink *entry = &fx->link[i];
        if (!ref_known(board, entry->card) || entry->effect >= CARD_EFFECTS_MAX ||
            entry->event_card.value > board->ids.count || entry->event_side >= BOARD_SIDES ||
            !targets_known(board, entry->target, entry->target_count)) {
            return 0;
        }
    }
    for (uint32_t i = 0u; i < fx->chain.count; i++) {
        const ChainLink *link = &fx->chain.link[i];
        if (link->source != fx->link[i].card.instance.value ||
            link->controller.value >= BOARD_SIDES || link->id.value == 0u ||
            link->id.value > fx->chain.ids.last) {
            return 0;
        }
    }
    return 1;
}

int board_chain_invariant_holds(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    const BoardActivation *act = &fx->act;
    const BoardSummon *summon = &fx->summon;
    if (fx->question > BOARD_ASK_MATERIAL || fx->asked_side >= BOARD_SIDES ||
        fx->window > BOARD_WINDOW_ATTACK || fx->window_side >= BOARD_SIDES ||
        fx->priority >= BOARD_SIDES || fx->passes > BOARD_SIDES ||
        (fx->window != BOARD_WINDOW_NONE && !ref_known(board, fx->window_card)) ||
        (fx->attack_target.instance.value != 0u && !ref_known(board, fx->attack_target)) ||
        fx->attack_slot >= ORD_SLOTS || !chain_holds(board) ||
        !triggers_known(board, fx->waiting, fx->waiting_count, BOARD_TRIGGERS_MAX) ||
        !triggers_known(board, fx->queue, fx->queue_count, ORDER_SEGMENTS * ORDER_SEG_MAX) ||
        !targets_known(board, fx->pick.card, fx->pick.count)) {
        return 0;
    }
    if (act->active > 1u || act->side >= BOARD_SIDES || act->effect >= CARD_EFFECTS_MAX ||
        act->event_side >= BOARD_SIDES || act->event_card.value > board->ids.count ||
        (act->active && !ref_known(board, act->card)) ||
        !targets_known(board, act->target, act->target_count) ||
        !cards_known(board, act->tribute, act->tribute_count, EFFECT_MAX_COST_CARDS) ||
        !cards_known(board, act->discard, act->discard_count, EFFECT_MAX_COST_CARDS)) {
        return 0;
    }
    return summon->kind <= BOARD_SUMMON_CONTACT && summon->side < BOARD_SIDES &&
           (summon->kind == BOARD_SUMMON_NONE || ref_known(board, summon->monster)) &&
           cards_known(board, summon->material, summon->count, SOLVER_MAX_POSITIONS);
}
