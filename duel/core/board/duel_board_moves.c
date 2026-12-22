#include <stddef.h>
#include <string.h>

#include "../rules/replacements/duel_replace.h"
#include "../state/stale/duel_stale.h"
#include "../status/reset/duel_reset.h"
#include "duel_board_internal.h"

_Static_assert(DEST_DECK == (unsigned)ZONE_DECK && DEST_HAND == (unsigned)ZONE_HAND &&
                   DEST_GRAVEYARD == (unsigned)ZONE_GRAVEYARD &&
                   DEST_BANISHED == (unsigned)ZONE_BANISHED && DEST_EXTRA == (unsigned)ZONE_EXTRA,
               "replacement destinations are zone kinds");

int board_emit(StepContext *ctx, JournalKind kind, uint8_t actor, uint32_t v0, uint32_t v1) {
    return journal_append(ctx->journal, (uint16_t)kind, actor, v0, v1, NULL) == JOURNAL_OK;
}

int board_finish(DuelBoard *board, StepContext *ctx, uint8_t winner, BoardFinish reason) {
    board->finish = (uint8_t)reason;
    board->winner = winner;
    return board_emit(ctx, JOURNAL_KIND_FINISHED, board->turn.player, winner, (uint32_t)reason);
}

int board_finish_by_life_points(DuelBoard *board, StepContext *ctx) {
    uint8_t winner = (uint8_t)(board->lp[0] > board->lp[1] ? 0u : 1u);
    return board_finish(board, ctx, winner, BOARD_TURN_LIMIT);
}

/* Past the turn limit the first difference in life points decides. */
static int check_turn_limit(DuelBoard *board, StepContext *ctx) {
    return board->turn.turn <= board->turn.max_turns || board->lp[0] == board->lp[1] ||
           board_finish_by_life_points(board, ctx);
}

int board_lose_life_points(DuelBoard *board, StepContext *ctx, uint8_t side, uint32_t amount) {
    if (amount == 0u) {
        return 1;
    }
    int32_t lost = amount > (uint32_t)board->lp[side] ? board->lp[side] : (int32_t)amount;
    board->lp[side] -= lost;
    if (!board_emit(ctx, JOURNAL_KIND_LIFE_POINTS, side, JOURNAL_LP_LOSS, amount)) {
        return 0;
    }
    if (board->lp[side] == 0) {
        return board_finish(board, ctx, (uint8_t)(1u - side), BOARD_WON_BY_LIFE_POINTS);
    }
    return check_turn_limit(board, ctx);
}

int board_gain_life_points(DuelBoard *board, StepContext *ctx, uint8_t side, uint32_t amount) {
    uint32_t room = (uint32_t)(BOARD_LP_MAX - board->lp[side]);
    uint32_t gained = amount > room ? room : amount;
    if (gained == 0u) {
        return 1;
    }
    board->lp[side] += (int32_t)gained;
    return board_emit(ctx, JOURNAL_KIND_LIFE_POINTS, side, JOURNAL_LP_GAIN, gained) &&
           check_turn_limit(board, ctx);
}

int board_draw(DuelBoard *board, StepContext *ctx, uint8_t side) {
    uint8_t seat = board_active_seat(board, side);
    ZoneId deck = board_zone(board, seat, ZONE_DECK);
    ZoneId hand = board_zone(board, seat, ZONE_HAND);
    uint32_t left = zones_count(&board->zones, deck);
    InstanceId card = {0u};
    if (left == 0u) {
        return board_finish(board, ctx, (uint8_t)(1u - side), BOARD_WON_BY_DECK_OUT);
    }
    return zones_at(&board->zones, deck, left - 1u, &card) == ZONES_OK &&
           zones_move(&board->zones, card, hand, zones_count(&board->zones, hand)) == ZONES_OK &&
           board_emit(ctx, JOURNAL_KIND_DRAW, seat, card.value, left - 1u);
}

int board_shuffle(DuelBoard *board, StepContext *ctx, uint8_t seat) {
    ZoneId deck = board_zone(board, seat, ZONE_DECK);
    for (uint32_t last = zones_count(&board->zones, deck); last > 1u; last--) {
        uint32_t pick = 0u;
        InstanceId card = {0u};
        if (step_draw(ctx, last, &pick) != STEP_DONE ||
            zones_at(&board->zones, deck, pick, &card) != ZONES_OK ||
            zones_move(&board->zones, card, deck, zones_count(&board->zones, deck) - 1u) !=
                ZONES_OK) {
            return 0;
        }
    }
    return 1;
}

/* The replacements that hold now: read from the cards on the field, never stored. Their order is
 * the one of the field cursor. The card that moves does not count. */
static int collect_replacements(const DuelSessionState *s, InstanceId moving, ReplTable *table) {
    BoardFieldCursor cursor = {0u, 0u, {0u}};
    CardFacts facts;
    repl_init(table);
    while (board_next_active(s, &cursor, &facts)) {
        if (!facts.redirect.active || cursor.card.value == moving.value) {
            continue;
        }
        for (uint8_t owner = 0u; owner < BOARD_SIDES; owner++) {
            uint8_t relation = owner == cursor.side ? EFFECT_SELF : EFFECT_OPPONENT;
            Replacement rule = {cursor.card.value * 2u + owner, owner, facts.redirect.from,
                                facts.redirect.to, 0u};
            if (facts.redirect.who != EFFECT_BOTH && facts.redirect.who != relation) {
                continue;
            }
            ReplStatus defined = repl_define(table, &rule);
            if (defined == REPL_FULL) {
                return 1; /* REPL_MAX replacements apply; the rest have no room */
            }
            if (defined != REPL_OK) {
                return 0;
            }
        }
    }
    return 1;
}

static int destination(const DuelSessionState *s, InstanceId card, uint8_t side, ZoneKind dest,
                       uint32_t causes, ZoneKind *out) {
    static const uint8_t FIRST[REPL_MAX_STEPS] = {0u}; /* U-BOARD-10 */
    CardFacts facts;
    ReplTable table;
    ReplResult result;
    MoveRequest move = {card.value, side, (uint8_t)dest, causes & 31u};
    if (!collect_replacements(s, card, &table) ||
        repl_resolve(&table, &move, FIRST, REPL_MAX_STEPS, &result) != REPL_OK) {
        return 0;
    }
    *out = (ZoneKind)result.dest;
    if (!board_facts(s, card, &facts)) {
        return 0;
    }
    if (facts.recipe.kind == CARD_RECIPE_FUSION && (*out == ZONE_HAND || *out == ZONE_DECK)) {
        *out = ZONE_EXTRA; /* a fusion monster has no place in the hand or the deck */
    }
    return 1;
}

typedef struct RaisedEvent {
    EventKind kind;
    uint32_t causes;
    InstanceId card; /* 0 for a phase */
    uint8_t side;
} RaisedEvent;

static int scope_matches(uint8_t scope, int same) {
    return scope == EFFECT_SCOPE_ANY || (scope == EFFECT_SCOPE_SELF) == same;
}

/* A trigger about the card itself works wherever the event left it; any other one works from its
 * place, and on the field only face up. */
static int place_matches(const DuelBoard *board, const EffectPlan *plan, InstanceId holder,
                         ZoneId at, int about_itself) {
    if (about_itself) {
        return 1;
    }
    if (zones_is_slot_zone((ZoneKind)at.kind)) {
        return plan->place == EFFECT_FROM_FIELD && !board->face_down[holder.value - 1u];
    }
    return (plan->place == EFFECT_FROM_HAND && at.kind == (uint8_t)ZONE_HAND) ||
           (plan->place == EFFECT_FROM_GRAVEYARD && at.kind == (uint8_t)ZONE_GRAVEYARD);
}

static int phase_matches(const DuelBoard *board, const EffectTrigger *on, uint8_t side) {
    int own = board->turn.player == side;
    return (on->phase == 0u || on->phase == board->turn.phase + 1u) &&
           (on->turn == 0u || (on->turn == 1u) == own);
}

static int already_waits(const BoardChain *fx, uint32_t key) {
    for (uint32_t i = 0u; i < fx->waiting_count; i++) {
        if (fx->waiting[i].pending.key == key) {
            return 1;
        }
    }
    return 0;
}

static int queue_trigger(DuelBoard *board, const PendingTrigger *pending, InstanceId holder,
                         const RaisedEvent *event) {
    BoardChain *fx = &board->fx;
    if (already_waits(fx, pending->key)) {
        return 1; /* one activation per window */
    }
    if (fx->waiting_count >= BOARD_TRIGGERS_MAX || fx->next_arrival == UINT32_MAX) {
        return 0;
    }
    BoardTrigger *t = &fx->waiting[fx->waiting_count];
    t->pending = *pending;
    t->pending.seq = ++fx->next_arrival;
    t->event_card = event->card;
    t->event_side = event->side;
    fx->waiting_count++;
    return board_current_ref(board, holder, &t->card);
}

/* Queues the trigger effects of one card that this event satisfies. */
static int raise_for(DuelSessionState *s, InstanceId holder, ZoneId at, const RaisedEvent *event) {
    uint8_t side = (uint8_t)(at.player % BOARD_SIDES);
    TriggerTable table;
    CardFacts facts;
    if (!board_facts(s, holder, &facts)) {
        return 0;
    }
    trig_init(&table);
    int same = holder.value == event->card.value;
    for (uint8_t i = 0u; i < facts.effect_count; i++) {
        const EffectPlan *plan = &facts.effect[i];
        const EffectTrigger *on = &plan->on;
        TriggerDef def = {holder.value * CARD_EFFECTS_MAX + i,
                          side,
                          (EventKind)on->event,
                          on->cause_all,
                          on->cause_none,
                          on->mandatory};
        if (plan->timing != EFFECT_TRIGGER || on->event != (uint8_t)event->kind ||
            (event->card.value != 0u && !scope_matches(on->scope, same)) ||
            !place_matches(&s->board, plan, holder, at, same) ||
            (event->card.value == 0u && !phase_matches(&s->board, on, side)) ||
            !board_condition_holds(s, &facts, holder, i, side, event->card, event->side)) {
            continue;
        }
        if (trig_define(&table, &def) != TRIG_OK) {
            return 0;
        }
    }
    GameEvent happened = {1u, event->kind, event->causes, event->card.value, event->side, 1u};
    PendingTrigger pending[CARD_EFFECTS_MAX];
    uint32_t n = 0u;
    if (trig_event(&table, &happened, NULL) != TRIG_OK ||
        trig_open_window(&table, pending, CARD_EFFECTS_MAX, &n) != TRIG_OK) {
        return 0;
    }
    for (uint32_t i = 0u; i < n; i++) {
        if (!queue_trigger(&s->board, &pending[i], holder, event)) {
            return 0;
        }
    }
    return 1;
}

int board_raise(DuelSessionState *s, EventKind kind, uint32_t causes, InstanceId card,
                uint8_t side) {
    RaisedEvent event = {kind, causes, card, side};
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        ZoneId at = {0u, 0u};
        InstanceId holder = {id};
        if (zones_locate(&s->board.zones, holder, &at) != ZONES_OK ||
            (id != card.value && (at.kind == (uint8_t)ZONE_DECK || at.kind == (uint8_t)ZONE_EXTRA ||
                                  at.kind == (uint8_t)ZONE_BANISHED))) {
            continue;
        }
        if (!raise_for(s, holder, at, &event)) {
            return 0;
        }
    }
    return 1;
}

/* Forgets everything that belonged to the stay on the field that ends or begins. */
static void clear_stay(DuelBoard *board, InstanceId card) {
    uint32_t i = card.value - 1u;
    board->attacks[i] = 0u;
    board->attacked_turn[i] = 0u;
    board->in_defense[i] = 0u;
    board->face_down[i] = 0u;
    board->set_turn[i] = 0u;
    board->position_turn[i] = 0u;
    board->used_turn[i] = 0u;
    board->used_effects[i] = 0u;
    board->equipped_to[i] = 0u;
}

int board_put_on_field(DuelBoard *board, InstanceId card, ZoneId zone, CardRef *out) {
    clear_stay(board, card);
    if (zone.kind == (uint8_t)ZONE_MONSTER) {
        board->position_turn[card.value - 1u] = board->turn.turn;
    }
    return stale_leave_and_return(&board->ids, &board->zones, card, zone,
                                  board_free_slot(board, zone), out) == STALE_OK;
}

int board_turn_up(DuelSessionState *s, StepContext *ctx, InstanceId card, uint32_t causes) {
    ZoneId at = {0u, 0u};
    if (!board_on_field(&s->board, card, &at)) {
        return 0;
    }
    s->board.face_down[card.value - 1u] = 0u;
    return board_emit(ctx, JOURNAL_KIND_FLIPPED, at.player, card.value, causes) &&
           board_raise(s, EV_FLIPPED, causes, card, at.player);
}

/* The equip cards of a monster that left have nothing to be attached to. */
static int drop_equips(DuelSessionState *s, StepContext *ctx, InstanceId monster) {
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        if (s->board.equipped_to[id - 1u] == monster.value &&
            !board_move_card(s, ctx, (InstanceId){id}, ZONE_GRAVEYARD, CAUSE_RULE, 1)) {
            return 0;
        }
    }
    return 1;
}

int board_move_card(DuelSessionState *s, StepContext *ctx, InstanceId card, ZoneKind dest,
                    uint32_t causes, int destroyed) {
    DuelBoard *board = &s->board;
    ZoneId from = {0u, 0u};
    CardRef held;
    CardRef fresh;
    ZoneKind final = dest;
    if (!board_current_ref(board, card, &held) ||
        zones_locate(&board->zones, card, &from) != ZONES_OK) {
        return 0;
    }
    uint8_t seat = board->owner_seat[card.value - 1u];
    uint8_t side = board_zone(board, seat, ZONE_GRAVEYARD).player;
    ResetReport report;
    if (!destination(s, card, side, dest, causes, &final) ||
        (zones_is_slot_zone((ZoneKind)from.kind) &&
         status_card_event(&board->statuses, &board->schedule, held, CARD_LEFT_PLAY, &report) !=
             RESET_OK)) {
        return 0;
    }
    clear_stay(board, card);
    ZoneId to = board_zone(board, seat, final);
    /* inside one pile the count drops by one when the card leaves it */
    int same_pile = from.player == to.player && from.kind == to.kind;
    uint32_t top = zones_count(&board->zones, to) - (same_pile ? 1u : 0u);
    if (stale_leave_and_return(&board->ids, &board->zones, card, to, top, &fresh) != STALE_OK) {
        return 0;
    }
    if (destroyed &&
        !board_emit(ctx, JOURNAL_KIND_DESTROYED, seat, card.value, fresh.incarnation.value)) {
        return 0;
    }
    if ((!destroyed || final != ZONE_GRAVEYARD) &&
        !board_emit(ctx, JOURNAL_KIND_MOVED, seat, card.value, (uint32_t) final | causes << 8)) {
        return 0;
    }
    return (!destroyed || board_raise(s, EV_DESTROYED, causes, card, side)) &&
           ((causes & CAUSE_DISCARD) == 0u || board_raise(s, EV_DISCARDED, causes, card, side)) &&
           (final != ZONE_GRAVEYARD || board_raise(s, EV_SENT_TO_GRAVEYARD, causes, card, side)) &&
           (from.kind != (uint8_t)ZONE_MONSTER || drop_equips(s, ctx, card));
}
