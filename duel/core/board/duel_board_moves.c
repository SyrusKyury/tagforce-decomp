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

ZoneId board_side_zone(uint8_t side, ZoneKind kind) {
    return (ZoneId){side, (uint8_t)kind};
}

int board_current_ref(const DuelBoard *board, InstanceId card, CardRef *out) {
    if (card.value == 0u || card.value > board->ids.count) {
        return 0;
    }
    out->instance = card;
    out->incarnation = board->ids.incarnation[card.value - 1u];
    return 1;
}

int board_facts(const DuelSessionState *s, InstanceId card, CardFacts *out) {
    DefinitionId definition = {0u};
    memset(out, 0, sizeof *out);
    return ids_definition_of(&s->board.ids, card, &definition) == IDS_OK &&
           s->catalog.facts(s->catalog.data, definition, out) == 0;
}

uint32_t board_free_slot(const DuelBoard *board, ZoneId zone) {
    uint32_t slots = zones_capacity((ZoneKind)zone.kind);
    uint32_t slot = 0u;
    InstanceId occupant = {0u};
    while (slot < slots && zones_at(&board->zones, zone, slot, &occupant) == ZONES_OK) {
        slot++;
    }
    return slot;
}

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

/* The replacements that hold now: read from the monsters on the field, never stored. Their order is
 * side 0 slot 0..4, then side 1. The card that moves does not count. */
static int collect_replacements(const DuelSessionState *s, InstanceId moving, ReplTable *table) {
    repl_init(table);
    for (uint8_t side = 0u; side < BOARD_SIDES; side++) {
        for (uint32_t slot = 0u; slot < ORD_SLOTS; slot++) {
            InstanceId card = {0u};
            CardFacts facts;
            if (zones_at(&s->board.zones, board_side_zone(side, ZONE_MONSTER), slot, &card) !=
                    ZONES_OK ||
                card.value == moving.value || !board_facts(s, card, &facts) || !facts.redirects) {
                continue;
            }
            for (uint8_t owner = 0u; owner < BOARD_SIDES; owner++) {
                uint8_t relation = owner == side ? EFFECT_SELF : EFFECT_OPPONENT;
                Replacement r = {card.value * 2u + owner, owner, facts.redirect_from,
                                 facts.redirect_to, 0u};
                if (facts.redirect_who != EFFECT_BOTH && facts.redirect_who != relation) {
                    continue;
                }
                ReplStatus defined = repl_define(table, &r);
                if (defined == REPL_FULL) {
                    return 1; /* REPL_MAX replacements apply; the rest have no room */
                }
                if (defined != REPL_OK) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int destination(const DuelSessionState *s, InstanceId card, uint8_t side, ZoneKind dest,
                       uint32_t causes, ZoneKind *out) {
    static const uint8_t FIRST[REPL_MAX_STEPS] = {0u}; /* U-BOARD-10 */
    ReplTable table;
    ReplResult result;
    MoveRequest move = {card.value, side, (uint8_t)dest, causes};
    if (!collect_replacements(s, card, &table) ||
        repl_resolve(&table, &move, FIRST, REPL_MAX_STEPS, &result) != REPL_OK) {
        return 0;
    }
    *out = (ZoneKind)result.dest;
    return 1;
}

/* Whether the trigger effect of `holder` waits for this event about `card`. */
static int define_trigger(const DuelSessionState *s, TriggerTable *table, InstanceId holder,
                          uint8_t side, InstanceId card) {
    CardFacts facts;
    if (!board_facts(s, holder, &facts)) {
        return 0;
    }
    const EffectTrigger *on = &facts.effect.on;
    if (facts.effect.timing != EFFECT_TRIGGER || (on->self != 0u) != (holder.value == card.value)) {
        return 1;
    }
    TriggerDef def = {holder.value,  side,           (EventKind)on->event,
                      on->cause_all, on->cause_none, on->mandatory};
    return trig_define(table, &def) == TRIG_OK;
}

static int already_waits(const BoardChain *fx, uint32_t key) {
    for (uint32_t i = 0u; i < fx->waiting_count; i++) {
        if (fx->waiting[i].pending.key == key) {
            return 1;
        }
    }
    return 0;
}

int board_raise(DuelSessionState *s, EventKind kind, uint32_t causes, InstanceId card,
                uint8_t player) {
    BoardChain *fx = &s->board.fx;
    TriggerTable table;
    trig_init(&table);
    ZoneId at = {0u, 0u};
    if (zones_locate(&s->board.zones, card, &at) != ZONES_OK) {
        return 0;
    }
    for (uint8_t side = 0u; side < BOARD_SIDES; side++) {
        for (uint32_t slot = 0u; slot < ORD_SLOTS; slot++) {
            InstanceId holder = {0u};
            if (zones_at(&s->board.zones, board_side_zone(side, ZONE_MONSTER), slot, &holder) ==
                    ZONES_OK &&
                !define_trigger(s, &table, holder, side, card)) {
                return 0;
            }
        }
    }
    /* a card that left the field still answers its own destruction; its owner's side controls it */
    if (at.kind != (uint8_t)ZONE_MONSTER &&
        !define_trigger(s, &table, card, (uint8_t)(at.player % BOARD_SIDES), card)) {
        return 0;
    }
    GameEvent event = {1u, kind, causes, card.value, player, 1u};
    PendingTrigger queued[TRIG_MAX_DEFS];
    uint32_t n = 0u;
    if (trig_event(&table, &event, NULL) != TRIG_OK ||
        trig_open_window(&table, queued, TRIG_MAX_DEFS, &n) != TRIG_OK) {
        return 0;
    }
    for (uint32_t i = 0u; i < n; i++) {
        if (already_waits(fx, queued[i].key)) {
            continue; /* one activation per window */
        }
        if (fx->waiting_count >= BOARD_TRIGGERS_MAX || fx->next_arrival == UINT32_MAX) {
            return 0;
        }
        BoardTrigger *t = &fx->waiting[fx->waiting_count];
        t->pending = queued[i];
        t->pending.seq = ++fx->next_arrival;
        if (!board_current_ref(&s->board, (InstanceId){queued[i].key}, &t->card)) {
            return 0;
        }
        fx->waiting_count++;
    }
    return 1;
}

static int is_field_zone(uint8_t kind) {
    return kind == (uint8_t)ZONE_MONSTER || kind == (uint8_t)ZONE_SPELL_TRAP;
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
    uint32_t index = card.value - 1u;
    uint8_t seat = board->owner_seat[index];
    uint8_t side = board_zone(board, seat, ZONE_GRAVEYARD).player;
    ResetReport report;
    if (!destination(s, card, side, dest, causes, &final) ||
        (is_field_zone(from.kind) && status_card_event(&board->statuses, &board->schedule, held,
                                                       CARD_LEFT_PLAY, &report) != RESET_OK)) {
        return 0;
    }
    board->in_defense[index] = 0u;
    board->face_down[index] = 0u;
    board->set_turn[index] = 0u;
    board->used_turn[index] = 0u;
    ZoneId to = board_zone(board, seat, final);
    /* inside one pile the count drops by one when the card leaves it */
    uint32_t top = zones_count(&board->zones, to) -
                   (from.player == to.player && from.kind == to.kind ? 1u : 0u);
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
           (final != ZONE_GRAVEYARD || board_raise(s, EV_SENT_TO_GRAVEYARD, causes, card, side));
}
