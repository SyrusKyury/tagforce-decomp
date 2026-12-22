#include <stddef.h>
#include <string.h>

#include "../rules/chain-order/duel_chain_run.h"
#include "../rules/cost/duel_cost.h"
#include "../state/stale/duel_stale.h"
#include "../summon/denied/duel_denied.h"
#include "duel_board_internal.h"

/* The most statuses or summons one link can add. The stores for them are never compacted, so an
 * activation keeps room for itself and for every link already on the chain: a chain that was
 * accepted can always resolve. */
#define LINK_RESERVE (EFFECT_MAX_TARGETS * EFFECT_MAX_OPS)

_Static_assert(ORDER_SEG_MAX * 4u == 32u, "an order fits in one parameter");

typedef struct ChainWork {
    DuelSessionState *s;
    StepContext *ctx;
} ChainWork;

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

static int is_at(const DuelBoard *board, InstanceId card, ZoneId zone) {
    ZoneId at = {0u, 0u};
    return zones_locate(&board->zones, card, &at) == ZONES_OK && at.player == zone.player &&
           at.kind == zone.kind;
}

static int in_hand(const DuelBoard *board, uint8_t side, InstanceId card) {
    return is_at(board, card, board_zone(board, board_active_seat(board, side), ZONE_HAND));
}

static uint32_t free_slots(const DuelBoard *board, uint8_t side, ZoneKind kind) {
    return zones_capacity(kind) - zones_count(&board->zones, board_side_zone(side, kind));
}

/* The card the open window is about still stands on the field as it did. */
static int window_card_stands(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    return fx->window != BOARD_WINDOW_NONE &&
           ids_ref_check(&board->ids, fx->window_card) == IDS_OK &&
           is_at(board, fx->window_card.instance, board_side_zone(fx->window_side, ZONE_MONSTER));
}

int board_open_window(DuelBoard *board, BoardWindow window, uint8_t side, InstanceId card) {
    BoardChain *fx = &board->fx;
    fx->window = (uint8_t)window;
    fx->window_side = side;
    fx->priority = board->turn.player;
    fx->passes = 0u;
    return board_current_ref(board, card, &fx->window_card);
}

/* Sets of the hand: the slot must be free and the card must be a Spell or Trap card. */
int board_can_set(const DuelSessionState *s, uint8_t side, InstanceId card) {
    CardFacts facts;
    return in_hand(&s->board, side, card) && board_facts(s, card, &facts) &&
           effect_is_spell_trap(facts.effect.timing) &&
           free_slots(&s->board, side, ZONE_SPELL_TRAP) > 0u;
}

int board_set_card(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card) {
    DuelBoard *board = &s->board;
    ZoneId zone = board_side_zone(side, ZONE_SPELL_TRAP);
    uint32_t slot = board_free_slot(board, zone);
    CardRef fresh;
    if (stale_leave_and_return(&board->ids, &board->zones, card, zone, slot, &fresh) != STALE_OK) {
        return 0;
    }
    board->face_down[card.value - 1u] = 1u;
    board->set_turn[card.value - 1u] = board->turn.turn;
    return board_emit(ctx, JOURNAL_KIND_SET, board_active_seat(board, side), card.value, slot);
}

/* Whether `card` may be a target of `plan` for `side` now. */
static int is_candidate(const DuelSessionState *s, uint8_t side, const EffectPlan *plan,
                        InstanceId card) {
    const DuelBoard *board = &s->board;
    uint8_t foe = (uint8_t)(1u - side);
    CardFacts facts;
    switch (plan->pool) {
    case EFFECT_POOL_OPPONENT_MONSTER:
        return is_at(board, card, board_side_zone(foe, ZONE_MONSTER));
    case EFFECT_POOL_OWN_MONSTER:
        return is_at(board, card, board_side_zone(side, ZONE_MONSTER));
    case EFFECT_POOL_ANY_MONSTER:
        return is_at(board, card, board_side_zone(foe, ZONE_MONSTER)) ||
               is_at(board, card, board_side_zone(side, ZONE_MONSTER));
    case EFFECT_POOL_WINDOW_MONSTER:
        return window_card_stands(board) && board->fx.window_card.instance.value == card.value;
    case EFFECT_POOL_OPPONENT_SPELL_TRAP:
        return is_at(board, card, board_side_zone(foe, ZONE_SPELL_TRAP));
    case EFFECT_POOL_OWN_GRAVE_MONSTER:
    case EFFECT_POOL_ANY_GRAVE_MONSTER:
        if (!is_at(board, card, board_side_zone(side, ZONE_GRAVEYARD)) &&
            (plan->pool == EFFECT_POOL_OWN_GRAVE_MONSTER ||
             !is_at(board, card, board_side_zone(foe, ZONE_GRAVEYARD)))) {
            return 0;
        }
        if (!board_facts(s, card, &facts) || !facts.is_monster) {
            return 0;
        }
        return !facts.special_only || history_revival_allowed(&board->summons, card.value);
    default:
        return 0;
    }
}

static uint32_t count_candidates(const DuelSessionState *s, uint8_t side, const EffectPlan *plan) {
    uint32_t n = 0u;
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        n += is_candidate(s, side, plan, (InstanceId){id}) ? 1u : 0u;
    }
    return n;
}

/* Whether every operation has something to act on. A rule of the game only where it says so. */
static int ops_possible(const DuelSessionState *s, uint8_t side, const EffectPlan *plan) {
    const DuelBoard *board = &s->board;
    uint32_t reserve = LINK_RESERVE * (board->fx.chain.count + 1u);
    for (uint32_t i = 0u; i < plan->op_count; i++) {
        const EffectOp *op = &plan->op[i];
        uint8_t who = (uint8_t)(op->who == EFFECT_OPPONENT ? 1u - side : side);
        ZoneId deck = board_zone(board, board_active_seat(board, who), ZONE_DECK);
        if (op->kind == EFFECT_OP_DRAW && zones_count(&board->zones, deck) < (uint32_t)op->amount) {
            return 0; /* nobody may activate a draw that the deck cannot give */
        }
        if (op->kind == EFFECT_OP_SPECIAL_SUMMON &&
            (free_slots(board, side, ZONE_MONSTER) < plan->target_count ||
             board->summons.count + reserve > HISTORY_MAX)) {
            return 0;
        }
        if (op->kind == EFFECT_OP_CHANGE_ATK && (board->statuses.count + reserve > STATUS_MAX ||
                                                 board->schedule.count + reserve > SCHED_MAX)) {
            return 0;
        }
        if (op->kind == EFFECT_OP_DESTROY_MONSTERS) {
            uint32_t own = zones_count(&board->zones, board_side_zone(side, ZONE_MONSTER));
            uint32_t foes =
                zones_count(&board->zones, board_side_zone((uint8_t)(1u - side), ZONE_MONSTER));
            uint32_t hit = op->who == EFFECT_BOTH   ? own + foes
                           : op->who == EFFECT_SELF ? own
                                                    : foes;
            if (hit == 0u) {
                return 0;
            }
        }
    }
    return 1;
}

/* Pays the cost of `plan` in a copy of the resources; the cards to discard are chosen elsewhere. */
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

/* Cost, targets and operations are possible for `side`. The timing is not looked at. */
static int effect_possible(const DuelSessionState *s, uint8_t side, InstanceId card,
                           const EffectPlan *plan) {
    const DuelBoard *board = &s->board;
    ZoneId hand = board_zone(board, board_active_seat(board, side), ZONE_HAND);
    uint32_t usable = zones_count(&board->zones, hand) - (is_at(board, card, hand) ? 1u : 0u);
    CostPool pool;
    return pay_in_pool(board, side, plan, usable, (ChainLinkId){1u}, &pool) &&
           (plan->target_count == 0u || count_candidates(s, side, plan) >= plan->target_count) &&
           ops_possible(s, side, plan);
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

/* The place and the turn allow this timing. */
static int timing_holds(const DuelBoard *board, uint8_t side, InstanceId card, uint8_t timing) {
    int own_turn = board->turn.player == side;
    int open = board->fx.window == BOARD_WINDOW_NONE && board->fx.chain.state == CHAIN_IDLE;
    int main =
        own_turn && open && (board->turn.phase == PHASE_MAIN1 || board->turn.phase == PHASE_MAIN2);
    uint32_t index = card.value - 1u;
    int hand = in_hand(board, side, card) && free_slots(board, side, ZONE_SPELL_TRAP) > 0u;
    int set = is_at(board, card, board_side_zone(side, ZONE_SPELL_TRAP)) && board->face_down[index];
    int ready = set && board->set_turn[index] < board->turn.turn;
    switch (timing) {
    case EFFECT_NORMAL_SPELL:
        return main && (hand || set);
    case EFFECT_QUICK_SPELL:
        return (own_turn && hand) || ready;
    case EFFECT_TRAP:
    case EFFECT_COUNTER_TRAP:
        return ready;
    case EFFECT_IGNITION:
        return main && is_at(board, card, board_side_zone(side, ZONE_MONSTER)) &&
               board->used_turn[index] != board->turn.turn;
    default:
        return 0; /* trigger effects are offered by the board, never activated freely */
    }
}

int board_can_activate(const DuelSessionState *s, uint8_t side, InstanceId card) {
    const DuelBoard *board = &s->board;
    CardFacts facts;
    if (card.value == 0u || card.value > board->ids.count || !board_facts(s, card, &facts) ||
        !timing_holds(board, side, card, facts.effect.timing) ||
        !when_holds(board, side, facts.effect.when)) {
        return 0;
    }
    if (board->fx.chain.state == CHAIN_BUILDING &&
        (board->fx.chain.count >= CHAIN_MAX_LINKS ||
         !chain_can_respond(&board->fx.chain, effect_speed(facts.effect.timing)))) {
        return 0;
    }
    return effect_possible(s, side, card, &facts.effect);
}

static int can_respond(const DuelSessionState *s, uint8_t side) {
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        if (board_can_activate(s, side, (InstanceId){id})) {
            return 1;
        }
    }
    return 0;
}

int board_begin_activation(DuelSessionState *s, uint8_t side, InstanceId card, int trigger) {
    BoardActivation *act = &s->board.fx.act;
    memset(act, 0, sizeof *act);
    act->active = 1u;
    act->side = side;
    act->trigger = trigger ? 1u : 0u;
    return board_current_ref(&s->board, card, &act->card);
}

static int already_target(const BoardActivation *act, InstanceId card) {
    for (uint32_t i = 0u; i < act->target_count; i++) {
        if (act->target[i].held.instance.value == card.value) {
            return 1;
        }
    }
    return 0;
}

static int already_discard(const BoardActivation *act, InstanceId card) {
    for (uint32_t i = 0u; i < act->discard_count; i++) {
        if (act->discard[i].value == card.value) {
            return 1;
        }
    }
    return 0;
}

/* Whether `card` may be chosen next as a target (or, with `discard`, as a card to discard). */
static int can_choose(const DuelSessionState *s, const EffectPlan *plan, InstanceId card,
                      int discard) {
    const BoardActivation *act = &s->board.fx.act;
    if (discard ? act->discard_count >= plan->discard_cost
                : act->target_count >= plan->target_count) {
        return 0;
    }
    if (discard) {
        return in_hand(&s->board, act->side, card) && card.value != act->card.instance.value &&
               !already_discard(act, card);
    }
    return is_candidate(s, act->side, plan, card) && !already_target(act, card);
}

static int choose(DuelBoard *board, InstanceId card, int discard) {
    BoardActivation *act = &board->fx.act;
    if (discard) {
        act->discard[act->discard_count++] = card;
        return 1;
    }
    DeclaredTarget *t = &act->target[act->target_count++];
    if (!board_current_ref(board, card, &t->held) ||
        zones_locate(&board->zones, card, &t->zone) != ZONES_OK) {
        return 0;
    }
    InstanceId at = {0u};
    while (t->position < zones_capacity((ZoneKind)t->zone.kind) &&
           (zones_at(&board->zones, t->zone, t->position, &at) != ZONES_OK ||
            at.value != card.value)) {
        t->position++;
    }
    return 1;
}

/* Fills one missing choice: asks, or takes the only card that is left. */
static int select_one(DuelSessionState *s, const EffectPlan *plan, uint32_t missing, int discard,
                      RuleOutput *out) {
    uint32_t n = 0u;
    InstanceId first = {0u};
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        if (can_choose(s, plan, (InstanceId){id}, discard)) {
            first.value = n++ == 0u ? id : first.value;
        }
    }
    if (n < missing) {
        return 0;
    }
    if (n == missing) {
        return choose(&s->board, first, discard);
    }
    return board_ask(s, out, discard ? BOARD_ASK_DISCARD : BOARD_ASK_TARGET, s->board.fx.act.side);
}

/* The activated Spell or Trap card lies face up on the field; a monster stays where it is. */
static int reveal(DuelBoard *board, BoardActivation *act) {
    uint32_t index = act->card.instance.value - 1u;
    if (!in_hand(board, act->side, act->card.instance) || act->trigger) {
        board->face_down[index] = 0u;
        return 1;
    }
    ZoneId zone = board_side_zone(act->side, ZONE_SPELL_TRAP);
    return stale_leave_and_return(&board->ids, &board->zones, act->card.instance, zone,
                                  board_free_slot(board, zone), &act->card) == STALE_OK;
}

/* All choices are known: the card joins the chain and its cost is paid. */
static int commit_activation(DuelSessionState *s, StepContext *ctx, const EffectPlan *plan) {
    DuelBoard *board = &s->board;
    BoardChain *fx = &board->fx;
    BoardActivation act = fx->act;
    uint8_t seat = board_active_seat(board, act.side);
    uint8_t speed = effect_speed(plan->timing);
    if (act.trigger && fx->chain.state == CHAIN_BUILDING) {
        speed = 2u; /* simultaneous triggers join one chain, which refuses speed 1 as an answer */
    }
    ChainLinkId link = {0u};
    CostPool pool;
    if (!reveal(board, &act) ||
        chain_add_link(&fx->chain, act.card.instance.value, (PlayerId){act.side}, speed,
                       act.card.instance.value, &link) != CHAIN_OK ||
        !pay_in_pool(board, act.side, plan, act.discard_count, link, &pool) ||
        !board_emit(ctx, JOURNAL_KIND_ACTIVATED, seat, act.card.instance.value, link.value)) {
        return 0;
    }
    BoardLink *entry = &fx->link[fx->chain.count - 1u];
    memset(entry, 0, sizeof *entry);
    entry->card = act.card;
    entry->target_count = act.target_count;
    memcpy(entry->target, act.target, sizeof entry->target);
    if (plan->timing == EFFECT_IGNITION) {
        board->used_turn[act.card.instance.value - 1u] = board->turn.turn;
    }
    memset(&fx->act, 0, sizeof fx->act);
    fx->priority = (uint8_t)(1u - act.side);
    fx->passes = 0u;
    if (!board_lose_life_points(board, ctx, act.side, plan->lp_cost) ||
        board->lp[act.side] != pool.lp[act.side]) {
        return 0;
    }
    for (uint32_t i = 0u; board->finish == BOARD_RUNNING && i < act.discard_count; i++) {
        if (!board_move_card(s, ctx, act.discard[i], ZONE_GRAVEYARD, CAUSE_COST | CAUSE_DISCARD,
                             0)) {
            return 0;
        }
    }
    return 1;
}

static int activation_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out) {
    const BoardActivation *act = &s->board.fx.act;
    CardFacts facts;
    if (!board_facts(s, act->card.instance, &facts)) {
        return 0;
    }
    if (act->target_count < facts.effect.target_count) {
        return select_one(s, &facts.effect, facts.effect.target_count - act->target_count, 0, out);
    }
    if (act->discard_count < facts.effect.discard_cost) {
        return select_one(s, &facts.effect, facts.effect.discard_cost - act->discard_count, 1, out);
    }
    return commit_activation(s, ctx, &facts.effect);
}

static int special_summon(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card,
                          uint32_t link) {
    DuelBoard *board = &s->board;
    ZoneId zone = board_side_zone(side, ZONE_MONSTER);
    uint32_t slot = board_free_slot(board, zone);
    SummonAttempt attempt;
    CardRef fresh;
    if (slot >= ORD_SLOTS || board->summons.count >= HISTORY_MAX) {
        return 1; /* no room any more: the card stays where it is */
    }
    return attempt_init(&attempt, WINDOW_SPECIAL) == ATT_OK &&
           attempt_pay(&attempt, 0u) == ATT_OK &&
           stale_leave_and_return(&board->ids, &board->zones, card, zone, slot, &fresh) ==
               STALE_OK &&
           attempt_complete(&attempt) == ATT_OK &&
           history_record(&board->summons, ctx->journal, &attempt, card.value,
                          fresh.incarnation.value, side, ORIGIN_BY_EFFECT, link) == HISTORY_OK &&
           board_raise(s, EV_SUMMONED, CAUSE_EFFECT, card, side) &&
           (board->fx.window != BOARD_WINDOW_NONE ||
            board_open_window(board, BOARD_WINDOW_SUMMON, side, card));
}

static int change_atk(DuelBoard *board, InstanceId card, int32_t amount, uint32_t link,
                      uint8_t position) {
    StatusSpec spec;
    StatusId id;
    memset(&spec, 0, sizeof spec);
    spec.source_effect = link;
    spec.kind = STATUS_ATK;
    spec.value = amount;
    spec.reset = STATUS_RESET_ON_LEAVE;
    spec.position = position;
    return board_current_ref(board, card, &spec.beneficiary) &&
           status_apply(&board->statuses, &spec, &id) == STATUS_OK &&
           sched_add(&board->schedule, id, SCHED_TURN_CLOSE, 0u, 0u, 1u, board->turn.turn, 1) ==
               TIME_OK;
}

static int destroy_monsters(DuelSessionState *s, StepContext *ctx, uint8_t side, uint8_t who) {
    InstanceId doomed[BOARD_SIDES * ORD_SLOTS];
    uint32_t n = 0u;
    for (uint8_t of = 0u; of < BOARD_SIDES; of++) {
        if (who != EFFECT_BOTH && (who == EFFECT_SELF) != (of == side)) {
            continue;
        }
        for (uint32_t slot = 0u; slot < ORD_SLOTS; slot++) {
            if (zones_at(&s->board.zones, board_side_zone(of, ZONE_MONSTER), slot, &doomed[n]) ==
                ZONES_OK) {
                n++;
            }
        }
    }
    for (uint32_t i = 0u; i < n; i++) {
        if (!board_move_card(s, ctx, doomed[i], ZONE_GRAVEYARD, CAUSE_EFFECT, 1)) {
            return 0;
        }
    }
    return 1;
}

/* One operation on one target. A target that an earlier operation of the link moved is skipped. */
static int run_on_target(DuelSessionState *s, StepContext *ctx, const ChainLink *link,
                         const EffectOp *op, uint8_t position, CardRef target) {
    if (ids_ref_check(&s->board.ids, target) != IDS_OK) {
        return 1;
    }
    switch (op->kind) {
    case EFFECT_OP_DESTROY:
        return board_move_card(s, ctx, target.instance, ZONE_GRAVEYARD, CAUSE_EFFECT, 1);
    case EFFECT_OP_BANISH:
        return board_move_card(s, ctx, target.instance, ZONE_BANISHED, CAUSE_EFFECT, 0);
    case EFFECT_OP_RETURN_TO_HAND:
        return board_move_card(s, ctx, target.instance, ZONE_HAND, CAUSE_EFFECT, 0);
    case EFFECT_OP_SPECIAL_SUMMON:
        return special_summon(s, ctx, link->controller.value, target.instance, link->id.value);
    case EFFECT_OP_CHANGE_ATK:
        return change_atk(&s->board, target.instance, op->amount, link->id.value, position);
    default:
        return 0;
    }
}

static int draw_cards(DuelBoard *board, StepContext *ctx, uint8_t side, uint32_t count) {
    for (uint32_t i = 0u; i < count && board->finish == BOARD_RUNNING; i++) {
        if (!board_draw(board, ctx, side)) {
            return 0;
        }
    }
    return 1;
}

static int run_op(DuelSessionState *s, StepContext *ctx, const ChainLink *link, uint32_t index,
                  const EffectOp *op, const TargetCheck *targets) {
    DuelBoard *board = &s->board;
    uint8_t side = link->controller.value;
    uint8_t who = (uint8_t)(op->who == EFFECT_OPPONENT ? 1u - side : side);
    switch (op->kind) {
    case EFFECT_OP_DESTROY_MONSTERS:
        return destroy_monsters(s, ctx, side, op->who);
    case EFFECT_OP_DAMAGE:
        return board_lose_life_points(board, ctx, who, (uint32_t)op->amount);
    case EFFECT_OP_GAIN_LP:
        return board_gain_life_points(board, ctx, who, (uint32_t)op->amount);
    case EFFECT_OP_DRAW:
        return draw_cards(board, ctx, who, (uint32_t)op->amount);
    case EFFECT_OP_NEGATE:
        if (board->fx.chain.count >= 2u) {
            board->fx.link[board->fx.chain.count - 2u].negated = 1u;
        }
        return 1;
    default:
        break;
    }
    for (uint32_t i = 0u; i < targets->valid_count; i++) {
        CardRef target = {{0u}, {0u}};
        const BoardLink *entry = &board->fx.link[board->fx.chain.count - 1u];
        for (uint32_t k = 0u; k < entry->target_count; k++) {
            if (entry->target[k].held.instance.value == targets->survivor[i].value) {
                target = entry->target[k].held; /* the incarnation that was chosen */
            }
        }
        if (!run_on_target(s, ctx, link, op, (uint8_t)index, target)) {
            return 0;
        }
    }
    return 1;
}

/* A Spell or Trap card that has done its work goes to the graveyard, if it still lies there. */
static int discard_source(DuelSessionState *s, StepContext *ctx, CardRef card) {
    ZoneId at = {0u, 0u};
    if (ids_ref_check(&s->board.ids, card) != IDS_OK ||
        zones_locate(&s->board.zones, card.instance, &at) != ZONES_OK ||
        at.kind != (uint8_t)ZONE_SPELL_TRAP) {
        return 1;
    }
    return board_move_card(s, ctx, card.instance, ZONE_GRAVEYARD, CAUSE_RULE, 0);
}

static int run_link(DuelSessionState *s, StepContext *ctx, const ChainLink *link, int *negated) {
    DuelBoard *board = &s->board;
    BoardLink entry = board->fx.link[board->fx.chain.count - 1u];
    uint8_t seat = board_active_seat(board, link->controller.value);
    CardFacts facts;
    TargetSet set;
    TargetCheck targets;
    *negated = entry.negated != 0u;
    if (entry.negated) {
        return board_emit(ctx, JOURNAL_KIND_RESOLVED, seat, link->id.value, JOURNAL_LINK_NEGATED) &&
               discard_source(s, ctx, entry.card);
    }
    if (!board_facts(s, entry.card.instance, &facts)) {
        return 0;
    }
    memset(&targets, 0, sizeof targets);
    if (entry.target_count > 0u) {
        targets_init(&set, (TargetPolicy)facts.effect.target_policy);
        for (uint32_t i = 0u; i < entry.target_count; i++) {
            const DeclaredTarget *t = &entry.target[i];
            if (targets_declare(&set, t->held, t->zone, t->position) != TARGETS_OK) {
                return 0;
            }
        }
        if (targets_recheck(&set, &board->ids, &board->zones, &targets) != TARGETS_OK) {
            return 0;
        }
        if (!targets.resolves) {
            return board_emit(ctx, JOURNAL_KIND_RESOLVED, seat, link->id.value,
                              JOURNAL_LINK_NO_TARGET);
        }
    }
    for (uint32_t i = 0u; i < facts.effect.op_count && board->finish == BOARD_RUNNING; i++) {
        if (!run_op(s, ctx, link, i, &facts.effect.op[i], &targets)) {
            return 0;
        }
    }
    return board->finish != BOARD_RUNNING ||
           board_emit(ctx, JOURNAL_KIND_RESOLVED, seat, link->id.value, JOURNAL_LINK_DONE);
}

/* LinkResolveFn. Once the duel is over the links that are left do nothing. */
static LinkOutcome resolve_link(const ChainLink *link, void *user) {
    ChainWork *work = (ChainWork *)user;
    int negated = 0;
    if (work->s->board.finish != BOARD_RUNNING) {
        return LINK_RESOLVED;
    }
    if (!run_link(work->s, work->ctx, link, &negated)) {
        return LINK_FAULT;
    }
    return negated ? LINK_NEGATED : LINK_RESOLVED;
}

static int resolve_chain(DuelSessionState *s, StepContext *ctx) {
    BoardChain *fx = &s->board.fx;
    ChainWork work = {s, ctx};
    uint32_t links = fx->chain.count;
    if (chain_run(&fx->chain, resolve_link, &work, NULL) != CHAIN_RUN_OK) {
        return 0;
    }
    for (uint32_t i = links; i > 0u && s->board.finish == BOARD_RUNNING; i--) {
        if (!discard_source(s, ctx, fx->link[i - 1u].card)) {
            return 0;
        }
    }
    memset(fx->link, 0, sizeof fx->link);
    memset(fx->chain.link, 0, sizeof fx->chain.link);
    fx->passes = 0u;
    fx->priority = s->board.turn.player;
    return 1;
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
        return resolve_chain(s, ctx);
    }
    uint8_t closed = fx->window;
    int attack = closed == BOARD_WINDOW_ATTACK;
    int done = !attack || board_resolve_attack(s, ctx);
    fx->window = BOARD_WINDOW_NONE;
    memset(&fx->window_card, 0, sizeof fx->window_card);
    memset(&fx->attack_target, 0, sizeof fx->attack_target);
    fx->attack_slot = 0u;
    fx->passes = 0u;
    return done;
}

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

/* The next trigger of the queue: dropped when it is impossible now, asked for when optional. */
static int trigger_step(DuelSessionState *s, RuleOutput *out) {
    BoardChain *fx = &s->board.fx;
    const BoardTrigger *next = &fx->queue[0];
    CardFacts facts;
    if (!board_facts(s, next->card.instance, &facts)) {
        return 0;
    }
    uint8_t side = next->pending.controller;
    if (ids_ref_check(&s->board.ids, next->card) != IDS_OK || fx->chain.count >= CHAIN_MAX_LINKS ||
        !effect_possible(s, side, next->card.instance, &facts.effect)) {
        (void)take_trigger(fx);
        return 1;
    }
    if (!next->pending.mandatory) {
        return board_ask(s, out, BOARD_ASK_TRIGGER, side);
    }
    BoardTrigger taken = take_trigger(fx);
    return board_begin_activation(s, side, taken.card.instance, 1);
}

int board_chain_busy(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    return fx->act.active || fx->queue_count > 0u || fx->waiting_count > 0u ||
           fx->chain.state != CHAIN_IDLE || fx->window != BOARD_WINDOW_NONE;
}

int board_chain_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out) {
    BoardChain *fx = &s->board.fx;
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

int board_answer_legal(const DuelSessionState *s, const Action *action) {
    const BoardChain *fx = &s->board.fx;
    InstanceId card = {action->param[0]};
    CardFacts facts;
    if (action->param[1] != 0u) {
        return 0;
    }
    switch (fx->question) {
    case BOARD_ASK_RESPONSE:
        return (action->kind == BOARD_ACTION_PASS && card.value == 0u) ||
               (action->kind == BOARD_ACTION_ACTIVATE &&
                board_can_activate(s, fx->asked_side, card));
    case BOARD_ASK_TRIGGER:
        return (action->kind == BOARD_ACTION_PASS && card.value == 0u) ||
               (action->kind == BOARD_ACTION_ACTIVATE && fx->queue_count > 0u &&
                card.value == fx->queue[0].card.instance.value);
    case BOARD_ASK_TARGET:
    case BOARD_ASK_DISCARD:
        return action->kind == BOARD_ACTION_CHOOSE && fx->act.active &&
               board_facts(s, fx->act.card.instance, &facts) &&
               can_choose(s, &facts.effect, card, fx->question == BOARD_ASK_DISCARD);
    case BOARD_ASK_ORDER:
        return action->kind == BOARD_ACTION_ORDER && order_answer_valid(&s->board, card.value);
    default:
        return 0;
    }
}

int board_apply_answer(DuelSessionState *s, StepContext *ctx, const Action *action) {
    BoardChain *fx = &s->board.fx;
    InstanceId card = {action->param[0]};
    OrderPlan plan;
    uint8_t taken[BOARD_TRIGGERS_MAX];
    (void)ctx;
    switch (fx->question) {
    case BOARD_ASK_RESPONSE:
        if (action->kind == BOARD_ACTION_ACTIVATE) {
            return board_begin_activation(s, fx->asked_side, card, 0);
        }
        fx->passes++;
        fx->priority = (uint8_t)(1u - fx->priority);
        return 1;
    case BOARD_ASK_TRIGGER: {
        BoardTrigger trigger = take_trigger(fx);
        return action->kind == BOARD_ACTION_PASS ||
               board_begin_activation(s, trigger.pending.controller, trigger.card.instance, 1);
    }
    case BOARD_ASK_TARGET:
    case BOARD_ASK_DISCARD:
        return choose(&s->board, card, fx->question == BOARD_ASK_DISCARD);
    case BOARD_ASK_ORDER: {
        int open = build_order(&s->board, &plan, taken) ? order_next_choice(&plan) : -1;
        if (open < 0) {
            return 0;
        }
        fx->ordered[open] = 1u;
        fx->order_of[open] = card.value;
        return 1;
    }
    default:
        return 0;
    }
}

static int ref_known(const DuelBoard *board, CardRef card) {
    return card.instance.value != 0u && card.instance.value <= board->ids.count &&
           card.incarnation.value != 0u &&
           card.incarnation.value <= board->ids.incarnation[card.instance.value - 1u].value;
}

static int targets_known(const DuelBoard *board, const DeclaredTarget *target, uint32_t count) {
    for (uint32_t i = 0u; i < EFFECT_MAX_TARGETS; i++) {
        if (i < count ? !ref_known(board, target[i].held) : target[i].held.instance.value != 0u) {
            return 0;
        }
    }
    return 1;
}

static int triggers_known(const DuelBoard *board, const BoardTrigger *list, uint32_t count) {
    for (uint32_t i = 0u; i < count; i++) {
        const PendingTrigger *p = &list[i].pending;
        if (!ref_known(board, list[i].card) || p->key != list[i].card.instance.value ||
            p->group != 1u || p->controller >= BOARD_SIDES || p->mandatory > 1u || p->seq == 0u ||
            p->seq > board->fx.next_arrival) {
            return 0;
        }
    }
    return 1;
}

static int chain_holds(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    if (fx->chain.state == CHAIN_RESOLVING ||
        (fx->chain.state == CHAIN_IDLE) != (fx->chain.count == 0u) ||
        fx->chain.count > CHAIN_MAX_LINKS) {
        return 0;
    }
    for (uint32_t i = 0u; i < fx->chain.count; i++) {
        const ChainLink *link = &fx->chain.link[i];
        const BoardLink *entry = &fx->link[i];
        if (!ref_known(board, entry->card) || link->source != entry->card.instance.value ||
            link->controller.value >= BOARD_SIDES || link->id.value == 0u ||
            link->id.value > fx->chain.ids.last || entry->negated ||
            entry->target_count > EFFECT_MAX_TARGETS ||
            !targets_known(board, entry->target, entry->target_count)) {
            return 0;
        }
    }
    return 1;
}

int board_chain_invariant_holds(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    const BoardActivation *act = &fx->act;
    if (fx->question > BOARD_ASK_ORDER || fx->asked_side >= BOARD_SIDES ||
        fx->window > BOARD_WINDOW_ATTACK || fx->window_side >= BOARD_SIDES ||
        fx->priority >= BOARD_SIDES || fx->passes > BOARD_SIDES ||
        (fx->window != BOARD_WINDOW_NONE && !ref_known(board, fx->window_card)) ||
        (fx->attack_target.instance.value != 0u && !ref_known(board, fx->attack_target)) ||
        fx->attack_slot >= ORD_SLOTS || fx->waiting_count > BOARD_TRIGGERS_MAX ||
        fx->queue_count > ORDER_SEGMENTS * ORDER_SEG_MAX ||
        !triggers_known(board, fx->waiting, fx->waiting_count) ||
        !triggers_known(board, fx->queue, fx->queue_count) || !chain_holds(board)) {
        return 0;
    }
    if (act->active > 1u || act->side >= BOARD_SIDES || act->target_count > EFFECT_MAX_TARGETS ||
        act->discard_count > EFFECT_MAX_DISCARD || (act->active && !ref_known(board, act->card)) ||
        !targets_known(board, act->target, act->target_count)) {
        return 0;
    }
    for (uint32_t i = 0u; i < act->discard_count; i++) {
        if (act->discard[i].value == 0u || act->discard[i].value > board->ids.count) {
            return 0;
        }
    }
    return 1;
}
