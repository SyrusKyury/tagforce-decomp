#include <stddef.h>
#include <string.h>

#include "duel_board_internal.h"

/* The cards one operation acts on, with the incarnation that was chosen. */
typedef struct Subjects {
    uint32_t count;
    CardRef card[2u * EFFECT_MAX_TARGETS + 1u];
} Subjects;

/* What every operation of the resolving link needs. */
typedef struct Resolving {
    ChainLink link;
    BoardLink entry;
    CardFacts facts; /* of the card whose effect this is */
    const EffectPlan *plan;
    Subjects targets; /* the ones that are still valid */
} Resolving;

/* ---- is there something to act on ------------------------------------------------------------ */

static uint32_t count_field(const DuelBoard *board, uint8_t side, uint8_t who, ZoneKind kind) {
    uint32_t own = zones_count(&board->zones, board_side_zone(side, kind));
    uint32_t foes = zones_count(&board->zones, board_side_zone((uint8_t)(1u - side), kind));
    return who == EFFECT_BOTH ? own + foes : who == EFFECT_SELF ? own : foes;
}

static int enough_picks(const DuelSessionState *s, uint8_t side, InstanceId card,
                        const EffectPlan *plan) {
    uint32_t n = 0u;
    for (uint32_t id = 1u; plan->pick.count > 0u && id <= s->board.ids.count; id++) {
        InstanceId c = {id};
        int gone = id == card.value && (plan->self_cost || effect_is_spell_trap(plan->timing));
        n += !gone && board_is_candidate(s, side, card, &plan->pick, c) ? 1u : 0u;
    }
    /* the cards that pay the cost cannot be picked from the hand any more */
    uint32_t paid = plan->pick.pool == EFFECT_POOL_OWN_HAND ? plan->discard_cost : 0u;
    return n >= plan->pick.count + paid || plan->pick.count == 0u;
}

int board_ops_possible(const DuelSessionState *s, uint8_t side, InstanceId card,
                       const EffectPlan *plan) {
    const DuelBoard *board = &s->board;
    if (!enough_picks(s, side, card, plan)) {
        return 0;
    }
    for (uint32_t i = 0u; i < plan->op_count; i++) {
        const EffectOp *op = &plan->op[i];
        uint8_t who = (uint8_t)(op->who == EFFECT_OPPONENT ? 1u - side : side);
        ZoneId deck = board_zone(board, board_active_seat(board, who), ZONE_DECK);
        /* a tribute, or the card itself, makes room */
        uint32_t room = board_free_slots(board, side, ZONE_MONSTER) + plan->tribute_cost;
        switch (op->kind) {
        case EFFECT_OP_DRAW:
            if (zones_count(&board->zones, deck) < (uint32_t)op->amount) {
                return 0; /* nobody may activate a draw that the deck cannot give */
            }
            break;
        case EFFECT_OP_SPECIAL_SUMMON:
            if (room == 0u || board->summons.count >= HISTORY_MAX ||
                (op->on == EFFECT_ON_SOURCE && !board_may_be_special_summoned(s, card))) {
                return 0;
            }
            break;
        case EFFECT_OP_DESTROY_MONSTERS:
            if (count_field(board, side, op->who, ZONE_MONSTER) == 0u) {
                return 0;
            }
            break;
        case EFFECT_OP_DESTROY_SPELLS:
            if (count_field(board, side, op->who, ZONE_SPELL_TRAP) +
                    count_field(board, side, op->who, ZONE_FIELD) <=
                (op->who != EFFECT_OPPONENT &&
                         board_is_at(board, card, board_side_zone(side, ZONE_SPELL_TRAP))
                     ? 1u
                     : 0u)) {
                return 0;
            }
            break;
        default:
            break;
        }
    }
    return 1;
}

/* ---- operations on one card ------------------------------------------------------------------ */

static int change_stat(DuelBoard *board, CardRef card, StatusKind kind, int32_t amount,
                       uint32_t link, uint8_t position) {
    StatusSpec spec;
    StatusId id;
    memset(&spec, 0, sizeof spec);
    spec.source_effect = link;
    spec.beneficiary = card;
    spec.kind = kind;
    spec.value = amount;
    spec.reset = STATUS_RESET_ON_LEAVE;
    spec.position = position;
    if ((board->statuses.count >= STATUS_MAX || board->schedule.count >= SCHED_MAX) &&
        time_compact(&board->schedule, &board->statuses) != TIME_OK) {
        return 0;
    }
    if (board->statuses.count >= STATUS_MAX || board->schedule.count >= SCHED_MAX) {
        return 1; /* engine limit: STATUS_MAX changes hold at the same time, this one is lost */
    }
    return status_apply(&board->statuses, &spec, &id) == STATUS_OK &&
           sched_add(&board->schedule, id, SCHED_TURN_CLOSE, 0u, 0u, 1u, board->turn.turn, 1) ==
               TIME_OK;
}

static int destroy_card(DuelSessionState *s, StepContext *ctx, InstanceId card) {
    if ((board_passives(s, card) & EFFECT_PASSIVE_NO_EFFECT_DESTRUCTION) != 0u) {
        return 1;
    }
    return board_move_card(s, ctx, card, ZONE_GRAVEYARD, CAUSE_EFFECT, 1);
}

static int flip_position(DuelSessionState *s, StepContext *ctx, InstanceId card) {
    DuelBoard *board = &s->board;
    uint32_t i = card.value - 1u;
    ZoneId at = {0u, 0u};
    if (!board_on_field(board, card, &at) || at.kind != (uint8_t)ZONE_MONSTER) {
        return 1;
    }
    int down = board->face_down[i] != 0u;
    if (!down && (board_passives(s, card) & EFFECT_PASSIVE_CANNOT_CHANGE_POSITION) != 0u) {
        return 1;
    }
    if (down) {
        return board_turn_up(s, ctx, card, CAUSE_EFFECT); /* stays in defense position */
    }
    board->in_defense[i] = board->in_defense[i] == 0u;
    return board_emit(ctx, JOURNAL_KIND_POSITION, at.player, card.value,
                      board->in_defense[i] ? 2u : 1u);
}

/* A card that comes from the deck, or goes there, leaves it shuffled. */
static int move_with_deck(DuelSessionState *s, StepContext *ctx, InstanceId card, ZoneKind dest,
                          uint32_t causes) {
    DuelBoard *board = &s->board;
    ZoneId from = {0u, 0u};
    ZoneId to = {0u, 0u};
    if (zones_locate(&board->zones, card, &from) != ZONES_OK ||
        !board_move_card(s, ctx, card, dest, causes, 0) ||
        zones_locate(&board->zones, card, &to) != ZONES_OK) {
        return 0;
    }
    int from_deck = from.kind == (uint8_t)ZONE_DECK;
    if (from_deck || to.kind == (uint8_t)ZONE_DECK) {
        return board_shuffle(board, ctx, from_deck ? from.player : to.player);
    }
    return 1;
}

static int summon_card(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card,
                       uint32_t link) {
    ZoneId from = {0u, 0u};
    if (zones_locate(&s->board.zones, card, &from) != ZONES_OK ||
        zones_is_slot_zone((ZoneKind)from.kind)) {
        return 1; /* already on the field */
    }
    return board_special_summon(s, ctx, side, card, link) &&
           (from.kind != (uint8_t)ZONE_DECK || board_shuffle(&s->board, ctx, from.player));
}

/* One operation on one card. A card that an earlier operation of the link moved is skipped, and so
 * is a monster that this kind of card does not affect. */
static int run_on_card(DuelSessionState *s, StepContext *ctx, const Resolving *r,
                       const EffectOp *op, uint8_t position, CardRef card) {
    if (ids_ref_check(&s->board.ids, card) != IDS_OK ||
        board_is_immune(s, card.instance, &r->facts)) {
        return 1;
    }
    uint32_t link = r->link.id.value;
    switch (op->kind) {
    case EFFECT_OP_DESTROY:
        return destroy_card(s, ctx, card.instance);
    case EFFECT_OP_BANISH:
        if ((board_passives(s, card.instance) & EFFECT_PASSIVE_NOT_BANISHED) != 0u) {
            return 1;
        }
        return move_with_deck(s, ctx, card.instance, ZONE_BANISHED, CAUSE_EFFECT);
    case EFFECT_OP_SEND:
        return move_with_deck(s, ctx, card.instance, ZONE_GRAVEYARD, CAUSE_EFFECT);
    case EFFECT_OP_DISCARD:
        return board_move_card(s, ctx, card.instance, ZONE_GRAVEYARD, CAUSE_EFFECT | CAUSE_DISCARD,
                               0);
    case EFFECT_OP_RETURN_TO_HAND:
        return move_with_deck(s, ctx, card.instance, ZONE_HAND, CAUSE_EFFECT);
    case EFFECT_OP_RETURN_TO_DECK:
        return move_with_deck(s, ctx, card.instance, ZONE_DECK, CAUSE_EFFECT);
    case EFFECT_OP_SPECIAL_SUMMON:
        return summon_card(s, ctx, r->link.controller.value, card.instance, link);
    case EFFECT_OP_CHANGE_ATK:
        return change_stat(&s->board, card, STATUS_ATK, op->amount, link, position);
    case EFFECT_OP_CHANGE_DEF:
        return change_stat(&s->board, card, STATUS_DEF, op->amount, link, position);
    case EFFECT_OP_CHANGE_POSITION:
        return flip_position(s, ctx, card.instance);
    default:
        return 0;
    }
}

/* ---- operations on a side ----------------------------------------------------------------------
 */

static int side_matches(uint8_t who, int own) {
    return who == EFFECT_BOTH || (who == EFFECT_SELF) == own;
}

/* Destroys what lies in a kind of zone, except the card whose effect this is. */
static int destroy_zone(DuelSessionState *s, StepContext *ctx, const Resolving *r, uint8_t who,
                        ZoneKind kind) {
    CardRef doomed[BOARD_SIDES * ORD_SLOTS];
    uint32_t n = 0u;
    for (uint8_t side = 0u; side < BOARD_SIDES; side++) {
        for (uint32_t slot = 0u; slot < zones_capacity(kind); slot++) {
            InstanceId card = {0u};
            if (side_matches(who, side == r->link.controller.value) &&
                zones_at(&s->board.zones, board_side_zone(side, kind), slot, &card) == ZONES_OK &&
                card.value != r->entry.card.instance.value && n < BOARD_SIDES * ORD_SLOTS &&
                board_current_ref(&s->board, card, &doomed[n])) {
                n++;
            }
        }
    }
    for (uint32_t i = 0u; i < n; i++) {
        /* an equip card may already have left with its monster */
        if (ids_ref_check(&s->board.ids, doomed[i]) == IDS_OK &&
            !board_is_immune(s, doomed[i].instance, &r->facts) &&
            !destroy_card(s, ctx, doomed[i].instance)) {
            return 0;
        }
    }
    return 1;
}

static int draw_cards(DuelBoard *board, StepContext *ctx, uint8_t side, uint32_t count) {
    for (uint32_t i = 0u; i < count && board->finish == BOARD_RUNNING; i++) {
        if (!board_draw(board, ctx, side)) {
            return 0;
        }
    }
    return 1;
}

static int run_on_side(DuelSessionState *s, StepContext *ctx, const Resolving *r,
                       const EffectOp *op) {
    DuelBoard *board = &s->board;
    uint8_t side = r->link.controller.value;
    uint8_t who = (uint8_t)(op->who == EFFECT_OPPONENT ? 1u - side : side);
    switch (op->kind) {
    case EFFECT_OP_DESTROY_MONSTERS:
        return destroy_zone(s, ctx, r, op->who, ZONE_MONSTER);
    case EFFECT_OP_DESTROY_SPELLS:
        return destroy_zone(s, ctx, r, op->who, ZONE_SPELL_TRAP) &&
               destroy_zone(s, ctx, r, op->who, ZONE_FIELD);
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
        return 0;
    }
}

/* ---- the operations of a link ------------------------------------------------------------------
 */

static void add_subject(Subjects *list, CardRef card) {
    if (list->count < sizeof list->card / sizeof list->card[0]) {
        list->card[list->count++] = card;
    }
}

static int run_op(DuelSessionState *s, StepContext *ctx, const Resolving *r, const EffectOp *op,
                  uint8_t position, const Subjects *subjects) {
    if (!effect_op_needs_cards(op->kind)) {
        return run_on_side(s, ctx, r, op);
    }
    for (uint32_t i = 0u; i < subjects->count; i++) {
        if (!run_on_card(s, ctx, r, op, position, subjects->card[i])) {
            return 0;
        }
    }
    return 1;
}

static void subjects_of(const DuelBoard *board, const Resolving *r, uint8_t on, Subjects *out) {
    memset(out, 0, sizeof *out);
    if (on == EFFECT_ON_TARGETS) {
        *out = r->targets;
    } else if (on == EFFECT_ON_SOURCE) {
        /* the card may have paid itself as a cost: then it is meant where it lies now */
        CardRef now = r->entry.card;
        if (r->plan->self_cost) {
            (void)board_current_ref(board, now.instance, &now);
        }
        add_subject(out, now);
    } else {
        for (uint32_t i = 0u; i < board->fx.pick.count; i++) {
            add_subject(out, board->fx.pick.card[i].held);
        }
    }
}

static int run_plan(DuelSessionState *s, StepContext *ctx, const Resolving *r) {
    for (uint32_t i = 0u; i < r->plan->op_count && s->board.finish == BOARD_RUNNING; i++) {
        Subjects subjects;
        subjects_of(&s->board, r, r->plan->op[i].on, &subjects);
        if (!run_op(s, ctx, r, &r->plan->op[i], (uint8_t)i, &subjects)) {
            return 0;
        }
    }
    return 1;
}

/* A proposed operation is allowed when a plan could contain it, and only on cards the effect was
 * given. */
static int proposal_allowed(const Resolving *r, const Subjects *known, const ProposedOp *p) {
    const EffectOp *op = &p->op;
    int amount = op->amount > 0 && op->amount <= EFFECT_MAX_AMOUNT;
    if (p->card_count > sizeof p->card / sizeof p->card[0]) {
        return 0;
    }
    for (uint32_t i = 0u; i < p->card_count; i++) {
        int found = 0;
        for (uint32_t k = 0u; k < known->count; k++) {
            found |= known->card[k].instance.value == p->card[i].value;
        }
        if (!found) {
            return 0;
        }
    }
    switch (op->kind) {
    case EFFECT_OP_FUSION_SUMMON:
    case EFFECT_OP_RITUAL_SUMMON:
        return 0; /* they need choices of their own: use a plan */
    case EFFECT_OP_CHANGE_ATK:
    case EFFECT_OP_CHANGE_DEF:
        return op->amount >= -EFFECT_MAX_AMOUNT && op->amount <= EFFECT_MAX_AMOUNT;
    case EFFECT_OP_DAMAGE:
    case EFFECT_OP_GAIN_LP:
        return amount && op->who <= EFFECT_OPPONENT;
    case EFFECT_OP_DRAW:
        return amount && op->amount <= 10 && op->who <= EFFECT_OPPONENT;
    case EFFECT_OP_NEGATE:
        return r->plan->when == EFFECT_WHEN_OPPONENT_ACTIVATES;
    case EFFECT_OP_DESTROY_MONSTERS:
    case EFFECT_OP_DESTROY_SPELLS:
        return op->who <= EFFECT_BOTH;
    default:
        return effect_op_needs_cards(op->kind);
    }
}

static void known_subjects(const DuelBoard *board, const Resolving *r, Subjects *out) {
    Subjects more;
    *out = r->targets;
    subjects_of(board, r, EFFECT_ON_PICKS, &more);
    for (uint32_t i = 0u; i < more.count; i++) {
        add_subject(out, more.card[i]);
    }
    subjects_of(board, r, EFFECT_ON_SOURCE, &more);
    add_subject(out, more.card[0]);
}

/* Asks the script for the operations. Returns 0 when it failed or proposed something that is not
 * allowed; then nothing at all happens. */
static int ask_script(const DuelSessionState *s, const Resolving *r, const Subjects *known,
                      EffectProposal *out) {
    EffectCall call;
    const BoardPicks *pick = &s->board.fx.pick;
    memset(&call, 0, sizeof call);
    memset(out, 0, sizeof *out);
    call.card = r->entry.card.instance;
    call.effect = r->entry.effect;
    call.side = r->link.controller.value;
    call.event_card = r->entry.event_card;
    call.event_side = r->entry.event_side;
    call.target_count = r->targets.count;
    for (uint32_t i = 0u; i < r->targets.count && i < EFFECT_MAX_TARGETS; i++) {
        call.target[i] = r->targets.card[i].instance;
    }
    call.pick_count = pick->count;
    for (uint32_t i = 0u; i < pick->count; i++) {
        call.pick[i] = pick->card[i].held.instance;
    }
    if (s->catalog.hooks.resolve == NULL ||
        ids_definition_of(&s->board.ids, call.card, &call.definition) != IDS_OK ||
        s->catalog.hooks.resolve(s->catalog.data, s, &call, out) != 0 ||
        out->count > EFFECT_MAX_PROPOSED) {
        return 0;
    }
    for (uint32_t i = 0u; i < out->count; i++) {
        if (!proposal_allowed(r, known, &out->op[i])) {
            return 0;
        }
    }
    return 1;
}

static int run_script(DuelSessionState *s, StepContext *ctx, const Resolving *r,
                      JournalLinkEnd *end) {
    EffectProposal proposal;
    Subjects known;
    known_subjects(&s->board, r, &known);
    if (!ask_script(s, r, &known, &proposal)) {
        *end = JOURNAL_LINK_SCRIPT_FAILED;
        return 1;
    }
    for (uint32_t i = 0u; i < proposal.count && s->board.finish == BOARD_RUNNING; i++) {
        const ProposedOp *p = &proposal.op[i];
        Subjects subjects;
        memset(&subjects, 0, sizeof subjects);
        for (uint32_t k = 0u; k < p->card_count; k++) {
            for (uint32_t m = 0u; m < known.count; m++) {
                if (known.card[m].instance.value == p->card[k].value) {
                    add_subject(&subjects, known.card[m]);
                    break;
                }
            }
        }
        if (!run_op(s, ctx, r, &p->op, (uint8_t)i, &subjects)) {
            return 0;
        }
    }
    return 1;
}

/* ---- the chain ----------------------------------------------------------------------------------
 */

/* A Spell or Trap card that is spent goes to the graveyard, if it still lies there. */
static int discard_source(DuelSessionState *s, StepContext *ctx, const BoardLink *entry) {
    ZoneId at = {0u, 0u};
    if (entry->stays || ids_ref_check(&s->board.ids, entry->card) != IDS_OK ||
        zones_locate(&s->board.zones, entry->card.instance, &at) != ZONES_OK ||
        (at.kind != (uint8_t)ZONE_SPELL_TRAP && at.kind != (uint8_t)ZONE_FIELD)) {
        return 1;
    }
    return board_move_card(s, ctx, entry->card.instance, ZONE_GRAVEYARD, CAUSE_RULE, 0);
}

/* The effect of a card that already lay face up is used, but the card is not spent. */
static int is_activation_of_card(const Resolving *r) {
    return !r->facts.is_monster && r->entry.effect == 0u;
}

/* The card that stays takes its place: an equip card is attached to its target. */
static void settle_source(DuelSessionState *s, const Resolving *r) {
    BoardLink *entry = &s->board.fx.link[s->board.fx.chain.count - 1u];
    if (!is_activation_of_card(r)) {
        entry->stays = 1u;
        return;
    }
    if (r->plan->placement == EFFECT_IS_SPENT ||
        ids_ref_check(&s->board.ids, entry->card) != IDS_OK) {
        return;
    }
    if (r->plan->placement == EFFECT_IS_EQUIP) {
        CardRef host = r->targets.card[0];
        ZoneId at = {0u, 0u};
        if (r->targets.count != 1u || ids_ref_check(&s->board.ids, host) != IDS_OK ||
            !board_on_field(&s->board, host.instance, &at) ||
            s->board.face_down[host.instance.value - 1u]) {
            return;
        }
        s->board.equipped_to[entry->card.instance.value - 1u] = host.instance.value;
    }
    entry->stays = 1u;
}

/* Everything the operations need. `*valid` is 0 when the targets are gone. */
static int prepare(const DuelSessionState *s, Resolving *r, int *valid) {
    const BoardChain *fx = &s->board.fx;
    TargetSet set;
    TargetCheck check;
    memset(r, 0, sizeof *r);
    *valid = 1;
    if (chain_top(&fx->chain, &r->link) != CHAIN_OK) {
        return 0;
    }
    r->entry = fx->link[fx->chain.count - 1u];
    if (!board_facts(s, r->entry.card.instance, &r->facts) ||
        r->entry.effect >= r->facts.effect_count) {
        return 0;
    }
    r->plan = &r->facts.effect[r->entry.effect];
    if (r->entry.target_count == 0u) {
        return 1;
    }
    targets_init(&set, (TargetPolicy)r->plan->target_policy);
    for (uint32_t i = 0u; i < r->entry.target_count; i++) {
        const DeclaredTarget *t = &r->entry.target[i];
        if (targets_declare(&set, t->held, t->zone, t->position) != TARGETS_OK) {
            return 0;
        }
    }
    if (targets_recheck(&set, &s->board.ids, &s->board.zones, &check) != TARGETS_OK) {
        return 0;
    }
    *valid = check.resolves;
    for (uint32_t i = 0u; i < r->entry.target_count; i++) {
        if (check.valid[i]) {
            add_subject(&r->targets, r->entry.target[i].held);
        }
    }
    return 1;
}

/* The link is over. After the last one the spent cards leave and both sides may respond again. */
static int end_link(DuelSessionState *s, StepContext *ctx, const Resolving *r, JournalLinkEnd end) {
    BoardChain *fx = &s->board.fx;
    ChainLink taken;
    uint8_t seat = board_active_seat(&s->board, r->link.controller.value);
    if (s->board.finish != BOARD_RUNNING) {
        return 1;
    }
    if (!board_emit(ctx, JOURNAL_KIND_RESOLVED, seat, r->link.id.value, (uint32_t)end) ||
        chain_resolve_next(&fx->chain, &taken) != CHAIN_OK) {
        return 0;
    }
    memset(&fx->pick, 0, sizeof fx->pick);
    if (fx->chain.state != CHAIN_IDLE) {
        return 1;
    }
    for (uint32_t i = fx->link_count; i > 0u; i--) {
        if (!discard_source(s, ctx, &fx->link[i - 1u])) {
            return 0;
        }
    }
    memset(fx->link, 0, sizeof fx->link);
    memset(fx->chain.link, 0, sizeof fx->chain.link);
    fx->link_count = 0u;
    fx->passes = 0u;
    fx->priority = s->board.turn.player;
    return 1;
}

static BoardSummonKind summon_of(const EffectPlan *plan) {
    if (plan->op_count == 0u) {
        return BOARD_SUMMON_NONE;
    }
    return plan->op[0].kind == EFFECT_OP_FUSION_SUMMON   ? BOARD_SUMMON_FUSION
           : plan->op[0].kind == EFFECT_OP_RITUAL_SUMMON ? BOARD_SUMMON_RITUAL
                                                         : BOARD_SUMMON_NONE;
}

/* The materials of a fusion or ritual summon, then the summon. It ends the link. */
static int summon_link(DuelSessionState *s, StepContext *ctx, RuleOutput *out, const Resolving *r,
                       BoardSummonKind kind) {
    BoardChain *fx = &s->board.fx;
    uint8_t side = r->link.controller.value;
    if (fx->summon.kind == BOARD_SUMMON_NONE &&
        !board_begin_summon(&s->board, kind, side, fx->pick.card[0].held.instance)) {
        return 0;
    }
    if (!board_summon_step(s, ctx, out, r->link.id.value)) {
        return 0;
    }
    if (fx->summon.kind != BOARD_SUMMON_NONE) {
        return 1; /* more materials to choose */
    }
    settle_source(s, r);
    return end_link(s, ctx, r, JOURNAL_LINK_DONE);
}

int board_resolve_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out) {
    BoardChain *fx = &s->board.fx;
    Resolving r;
    int valid = 0;
    int none = 0;
    if (!prepare(s, &r, &valid)) {
        return 0;
    }
    if (r.entry.negated) {
        if (!is_activation_of_card(&r)) {
            fx->link[fx->chain.count - 1u].stays = 1u;
        }
        return discard_source(s, ctx, &fx->link[fx->chain.count - 1u]) &&
               end_link(s, ctx, &r, JOURNAL_LINK_NEGATED);
    }
    if (valid && fx->pick.count < r.plan->pick.count) {
        if (!board_select(s, out, BOARD_ASK_PICK, r.link.controller.value,
                          r.plan->pick.count - fx->pick.count, &none)) {
            return 0;
        }
        if (!none) {
            return 1;
        }
        valid = 0; /* nothing is left to work on */
    }
    if (!valid) {
        if (!is_activation_of_card(&r)) {
            fx->link[fx->chain.count - 1u].stays = 1u;
        }
        return end_link(s, ctx, &r, JOURNAL_LINK_NO_TARGET);
    }
    BoardSummonKind kind = summon_of(r.plan);
    if (kind != BOARD_SUMMON_NONE) {
        return summon_link(s, ctx, out, &r, kind);
    }
    JournalLinkEnd end = JOURNAL_LINK_DONE;
    int scripted = (r.plan->scripted & EFFECT_SCRIPTED_RESOLVE) != 0u;
    if (!(scripted ? run_script(s, ctx, &r, &end) : run_plan(s, ctx, &r))) {
        return 0;
    }
    settle_source(s, &r);
    return end_link(s, ctx, &r, end);
}
