#include "duel_board_cp.h"

#include <string.h>

#include "../execution/checkpoint-restore/duel_restore.h"
#include "../execution/serialize/duel_serialize.h"
#include "../status/checkpoint/duel_status_cp.h"
#include "duel_board_internal.h"

#define HEADER_SIZE 20u

static const uint8_t MAGIC[4] = {'T', 'F', 'B', 'D'};

/* A position in the buffer, for writing (`out`) or reading (`in`). `bad` is sticky. */
typedef struct Stream {
    uint8_t *out;
    const uint8_t *in;
    size_t at;
    size_t end;
    int bad;
} Stream;

/* Passes one value through the stream; when reading, a value above `max` is refused. */
static void pass_u32(Stream *io, uint32_t *value, uint32_t max) {
    if (io->bad || io->end - io->at < 4u) {
        io->bad = 1;
        return;
    }
    if (io->out != NULL) {
        for (uint32_t i = 0u; i < 4u; i++) {
            io->out[io->at + i] = (uint8_t)(*value >> (8u * i));
        }
    } else {
        uint32_t v = 0u;
        for (uint32_t i = 0u; i < 4u; i++) {
            v |= (uint32_t)io->in[io->at + i] << (8u * i);
        }
        if (v > max) {
            io->bad = 1;
            return;
        }
        *value = v;
    }
    io->at += 4u;
}

static void pass_u8(Stream *io, uint8_t *value, uint32_t max) {
    uint32_t v = *value;
    pass_u32(io, &v, max);
    if (!io->bad) {
        *value = (uint8_t)v;
    }
}

static void pass_u64(Stream *io, uint64_t *value) {
    uint32_t low = (uint32_t)*value;
    uint32_t high = (uint32_t)(*value >> 32);
    pass_u32(io, &low, UINT32_MAX);
    pass_u32(io, &high, UINT32_MAX);
    if (!io->bad) {
        *value = (uint64_t)high << 32 | low;
    }
}

static void pass_turn(Stream *io, DuelBoard *board) {
    for (uint32_t side = 0u; side < BOARD_SIDES; side++) {
        uint32_t lp = (uint32_t)board->lp[side];
        pass_u32(io, &lp, (uint32_t)BOARD_LP_MAX);
        board->lp[side] = (int32_t)lp;
    }
    pass_u8(io, &board->first_side, BOARD_SIDES - 1u);
    pass_u32(io, &board->turn.turn, UINT32_MAX);
    pass_u8(io, &board->turn.player, BOARD_SIDES - 1u);
    pass_u8(io, &board->turn.phase, PHASE_COUNT - 1u);
    pass_u32(io, &board->turn.max_turns, UINT32_MAX);
    pass_u8(io, &board->phase_entered, 1u);
    uint32_t phase = (uint32_t)board->ordinary.phase;
    pass_u8(io, &board->ordinary.turn_player, BOARD_SIDES - 1u);
    pass_u32(io, &phase, ORD_PHASE_END);
    board->ordinary.phase = (OrdPhase)phase;
    io->bad |= phase < (uint32_t)ORD_PHASE_DRAW;
    pass_u8(io, &board->ordinary.used[0], 1u);
    pass_u8(io, &board->ordinary.used[1], 1u);
    pass_u32(io, &board->decisions.last, UINT32_MAX);
    pass_u8(io, &board->finish, BOARD_TURN_LIMIT);
    pass_u8(io, &board->winner, BOARD_NOBODY);
}

static void pass_cards(Stream *io, DuelBoard *board) {
    pass_u32(io, &board->ids.count, IDS_MAX_INSTANCES);
    for (uint32_t i = 0u; !io->bad && i < board->ids.count; i++) {
        pass_u32(io, &board->ids.definition[i].value, UINT32_MAX);
        pass_u32(io, &board->ids.incarnation[i].value, UINT32_MAX);
        pass_u8(io, &board->owner_seat[i], TEAMS_MAX_PLAYERS - 1u);
        pass_u32(io, &board->attacked_turn[i], UINT32_MAX);
        pass_u8(io, &board->attacks[i], UINT8_MAX);
        pass_u8(io, &board->in_defense[i], 1u);
        pass_u8(io, &board->face_down[i], 1u);
        pass_u32(io, &board->set_turn[i], UINT32_MAX);
        pass_u32(io, &board->position_turn[i], UINT32_MAX);
        pass_u32(io, &board->used_turn[i], UINT32_MAX);
        pass_u8(io, &board->used_effects[i], UINT8_MAX);
        pass_u32(io, &board->equipped_to[i], IDS_MAX_INSTANCES);
        io->bad |= board->ids.definition[i].value == 0u || board->ids.incarnation[i].value == 0u;
    }
}

/* One zone: how many positions follow, then the instance at each (0 = empty slot). Reading goes
 * through zones_place, which refuses a card that is already somewhere. */
static void pass_zone(Stream *io, DuelBoard *board, ZoneId zone) {
    ZoneKind kind = (ZoneKind)zone.kind;
    uint32_t positions =
        zones_is_slot_zone(kind) ? zones_capacity(kind) : zones_count(&board->zones, zone);
    uint32_t expected = positions;
    pass_u32(io, &positions, zones_capacity(kind));
    io->bad |= zones_is_slot_zone(kind) && positions != expected;
    for (uint32_t i = 0u; !io->bad && i < positions; i++) {
        InstanceId card = {0u};
        if (io->out != NULL) {
            (void)zones_at(&board->zones, zone, i, &card);
        }
        pass_u32(io, &card.value, board->ids.count);
        if (io->bad || io->out != NULL) {
            continue;
        }
        if (card.value != 0u) {
            io->bad |= zones_place(&board->zones, card, zone, i) != ZONES_OK;
        } else {
            io->bad |= !zones_is_slot_zone(kind);
        }
    }
}

static void pass_zones(Stream *io, DuelBoard *board) {
    uint8_t seats = board->layout.player_count;
    pass_u8(io, &seats, TEAMS_MAX_PLAYERS);
    if (io->out == NULL && !io->bad) {
        io->bad |= teams_layout_init(&board->layout, seats) != TEAMS_OK ||
                   zones_init(&board->zones, seats) != ZONES_OK;
    }
    for (uint8_t player = 0u; !io->bad && player < seats; player++) {
        for (uint8_t kind = 0u; kind < (uint8_t)ZONE_KIND_COUNT; kind++) {
            pass_zone(io, board, (ZoneId){player, kind});
        }
    }
}

static void pass_summons(Stream *io, DuelBoard *board) {
    SummonHistory *history = &board->summons;
    pass_u32(io, &history->count, HISTORY_MAX);
    for (uint32_t i = 0u; !io->bad && i < history->count; i++) {
        SummonRecord *r = &history->rec[i];
        pass_u32(io, &r->instance, board->ids.count);
        pass_u32(io, &r->incarnation, UINT32_MAX);
        pass_u32(io, &r->route_window, WINDOW_FUSION);
        pass_u8(io, &r->origin, ORIGIN_BY_EFFECT);
        pass_u32(io, &r->responsible_effect, UINT32_MAX);
        pass_u8(io, &r->completed, 1u);
        pass_u8(io, &r->proper, 1u);
        pass_u8(io, &r->player, BOARD_SIDES - 1u);
        io->bad |= r->instance == 0u || r->incarnation == 0u || r->route_window < WINDOW_ORDINARY ||
                   r->origin < (uint8_t)ORIGIN_DIRECT;
    }
}

/* A block written by another module's codec: its length, then its bytes. */
static void pass_core(Stream *io, DuelCore *core) {
    uint32_t length = 0u;
    size_t start = io->at;
    if (io->out != NULL) {
        size_t written = 0u;
        if (io->bad || io->end - io->at < 4u ||
            checkpoint_encode(core, (char *)io->out + start + 4u, io->end - start - 4u, &written,
                              NULL) != CKPT_OK) {
            io->bad = 1;
            return;
        }
        length = (uint32_t)written;
    }
    pass_u32(io, &length, BOARD_CP_MAX);
    if (io->bad || io->end - io->at < length) {
        io->bad = 1;
        return;
    }
    if (io->out == NULL) {
        io->bad |=
            checkpoint_restore((const char *)io->in + io->at, length, core) != CKPT_RESTORE_OK;
    }
    io->at += length;
}

static void pass_status(Stream *io, DuelBoard *board) {
    uint32_t length = 0u;
    size_t start = io->at;
    if (io->out != NULL) {
        size_t written = 0u;
        if (io->bad || io->end - io->at < 4u ||
            stcp_write(&board->statuses, &board->schedule, &board->effects, io->out + start + 4u,
                       io->end - start - 4u, &written) != STCP_OK) {
            io->bad = 1;
            return;
        }
        length = (uint32_t)written;
    }
    pass_u32(io, &length, STCP_MAX_BYTES);
    if (io->bad || io->end - io->at < length) {
        io->bad = 1;
        return;
    }
    if (io->out == NULL) {
        io->bad |= stcp_restore(&board->statuses, &board->schedule, &board->effects,
                                io->in + io->at, length) != STCP_OK;
    }
    io->at += length;
}

static void pass_ref(Stream *io, CardRef *card) {
    pass_u32(io, &card->instance.value, IDS_MAX_INSTANCES);
    pass_u32(io, &card->incarnation.value, UINT32_MAX);
}

static void pass_targets(Stream *io, uint32_t *count, DeclaredTarget *target) {
    pass_u32(io, count, EFFECT_MAX_TARGETS);
    for (uint32_t i = 0u; !io->bad && i < *count; i++) {
        pass_ref(io, &target[i].held);
        pass_u8(io, &target[i].zone.player, TEAMS_MAX_PLAYERS - 1u);
        pass_u8(io, &target[i].zone.kind, ZONE_KIND_COUNT - 1u);
        pass_u32(io, &target[i].position, ZONES_MAX_CAPACITY);
    }
}

static void pass_cards_of(Stream *io, uint32_t *count, InstanceId *card, uint32_t max) {
    pass_u32(io, count, max);
    for (uint32_t i = 0u; !io->bad && i < *count; i++) {
        pass_u32(io, &card[i].value, IDS_MAX_INSTANCES);
    }
}

static void pass_subject(Stream *io, InstanceId *card, uint8_t *side) {
    pass_u32(io, &card->value, IDS_MAX_INSTANCES);
    pass_u8(io, side, BOARD_SIDES - 1u);
}

static void pass_triggers(Stream *io, uint32_t *count, BoardTrigger *list, uint32_t max) {
    pass_u32(io, count, max);
    for (uint32_t i = 0u; !io->bad && i < *count; i++) {
        PendingTrigger *p = &list[i].pending;
        pass_u32(io, &p->seq, UINT32_MAX);
        pass_u32(io, &p->key, UINT32_MAX);
        pass_u8(io, &p->controller, BOARD_SIDES - 1u);
        pass_u8(io, &p->mandatory, 1u);
        pass_u32(io, &p->event_id, UINT32_MAX);
        pass_u32(io, &p->group, UINT32_MAX);
        pass_ref(io, &list[i].card);
        pass_subject(io, &list[i].event_card, &list[i].event_side);
    }
}

static void pass_link(Stream *io, BoardLink *link) {
    pass_ref(io, &link->card);
    pass_u8(io, &link->effect, CARD_EFFECTS_MAX - 1u);
    pass_u8(io, &link->negated, 1u);
    pass_u8(io, &link->stays, 1u);
    pass_subject(io, &link->event_card, &link->event_side);
    pass_targets(io, &link->target_count, link->target);
}

static void pass_chain(Stream *io, BoardChain *fx) {
    Chain *chain = &fx->chain;
    uint32_t state = (uint32_t)chain->state;
    pass_u32(io, &state, CHAIN_RESOLVING);
    chain->state = (ChainState)state;
    pass_u32(io, &chain->ids.last, UINT32_MAX);
    pass_u32(io, &chain->count, CHAIN_MAX_LINKS);
    for (uint32_t i = 0u; !io->bad && i < chain->count; i++) {
        ChainLink *link = &chain->link[i];
        pass_u32(io, &link->id.value, UINT32_MAX);
        pass_u32(io, &link->source, IDS_MAX_INSTANCES);
        pass_u8(io, &link->controller.value, BOARD_SIDES - 1u);
        pass_u8(io, &link->spell_speed, CHAIN_SPEED_MAX);
        pass_u32(io, &link->effect_key, UINT32_MAX);
    }
    pass_u32(io, &fx->link_count, CHAIN_MAX_LINKS);
    for (uint32_t i = 0u; !io->bad && i < fx->link_count; i++) {
        pass_link(io, &fx->link[i]);
    }
    pass_targets(io, &fx->pick.count, fx->pick.card);
}

static void pass_activation(Stream *io, BoardActivation *act) {
    pass_u8(io, &act->active, 1u);
    pass_u8(io, &act->side, BOARD_SIDES - 1u);
    pass_u8(io, &act->trigger, 1u);
    pass_u8(io, &act->effect, CARD_EFFECTS_MAX - 1u);
    pass_ref(io, &act->card);
    pass_subject(io, &act->event_card, &act->event_side);
    pass_targets(io, &act->target_count, act->target);
    pass_cards_of(io, &act->tribute_count, act->tribute, EFFECT_MAX_COST_CARDS);
    pass_cards_of(io, &act->discard_count, act->discard, EFFECT_MAX_COST_CARDS);
}

static void pass_effects(Stream *io, BoardChain *fx) {
    pass_u8(io, &fx->question, BOARD_ASK_MATERIAL);
    pass_u8(io, &fx->asked_side, BOARD_SIDES - 1u);
    pass_u8(io, &fx->window, BOARD_WINDOW_ATTACK);
    pass_u8(io, &fx->window_side, BOARD_SIDES - 1u);
    pass_ref(io, &fx->window_card);
    pass_ref(io, &fx->attack_target);
    pass_u32(io, &fx->attack_slot, ORD_SLOTS - 1u);
    pass_u8(io, &fx->priority, BOARD_SIDES - 1u);
    pass_u8(io, &fx->passes, BOARD_SIDES);
    pass_activation(io, &fx->act);
    pass_u8(io, &fx->summon.kind, BOARD_SUMMON_CONTACT);
    pass_u8(io, &fx->summon.side, BOARD_SIDES - 1u);
    pass_ref(io, &fx->summon.monster);
    pass_cards_of(io, &fx->summon.count, fx->summon.material, SOLVER_MAX_POSITIONS);
    pass_chain(io, fx);
    pass_u32(io, &fx->next_arrival, UINT32_MAX);
    pass_triggers(io, &fx->waiting_count, fx->waiting, BOARD_TRIGGERS_MAX);
    pass_triggers(io, &fx->queue_count, fx->queue, ORDER_SEGMENTS * ORDER_SEG_MAX);
    for (uint32_t i = 0u; i < ORDER_SEGMENTS; i++) {
        pass_u8(io, &fx->ordered[i], 1u);
        pass_u32(io, &fx->order_of[i], UINT32_MAX);
    }
}

static void pass_body(Stream *io, DuelSessionState *s) {
    pass_core(io, &s->core);
    pass_u64(io, &s->rng.seed);
    pass_u32(io, &s->rng.cursor, UINT32_MAX);
    pass_turn(io, &s->board);
    pass_cards(io, &s->board);
    pass_zones(io, &s->board);
    pass_summons(io, &s->board);
    pass_effects(io, &s->board.fx);
    pass_status(io, &s->board);
}

static void digest_of(const uint8_t *data, size_t length, uint8_t out[SHA256_DIGEST_SIZE]) {
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, data, length);
    sha256_final(&sha, out);
}

BoardCpStatus board_cp_write(const DuelSessionState *s, uint8_t *out, size_t capacity,
                             size_t *length) {
    if (length != NULL) {
        *length = 0u;
    }
    if (s == NULL || out == NULL || length == NULL) {
        return BOARD_CP_INVALID_ARGUMENT;
    }
    if (s->faulted || s->core.journal.open) {
        return BOARD_CP_NOT_SAFE;
    }
    if (capacity < HEADER_SIZE + SHA256_DIGEST_SIZE) {
        return BOARD_CP_BUFFER_TOO_SMALL;
    }
    size_t limit = capacity > BOARD_CP_MAX ? BOARD_CP_MAX : capacity;
    Stream io = {out, NULL, HEADER_SIZE, limit - SHA256_DIGEST_SIZE, 0};
    pass_body(&io, (DuelSessionState *)(uintptr_t)s); /* writing only reads the session */
    if (io.bad) {
        return BOARD_CP_BUFFER_TOO_SMALL;
    }
    uint32_t version = BOARD_CP_VERSION;
    uint64_t identity = s->catalog.identity;
    uint32_t body = (uint32_t)(io.at - HEADER_SIZE);
    Stream header = {out, NULL, sizeof MAGIC, HEADER_SIZE, 0};
    memcpy(out, MAGIC, sizeof MAGIC);
    pass_u32(&header, &version, UINT32_MAX);
    pass_u64(&header, &identity);
    pass_u32(&header, &body, UINT32_MAX);
    digest_of(out, io.at, out + io.at);
    *length = io.at + SHA256_DIGEST_SIZE;
    return BOARD_CP_OK;
}

BoardCpStatus board_cp_restore(DuelSessionState *s, DuelSessionState *scratch, const uint8_t *data,
                               size_t length) {
    if (s == NULL || scratch == NULL || s == scratch || data == NULL || s->catalog.facts == NULL) {
        return BOARD_CP_INVALID_ARGUMENT;
    }
    if (length < HEADER_SIZE + SHA256_DIGEST_SIZE || length > BOARD_CP_MAX ||
        memcmp(data, MAGIC, sizeof MAGIC) != 0) {
        return BOARD_CP_BAD_FORMAT;
    }
    uint32_t version = 0u;
    uint64_t identity = 0u;
    uint32_t body = 0u;
    Stream header = {NULL, data, sizeof MAGIC, HEADER_SIZE, 0};
    pass_u32(&header, &version, UINT32_MAX);
    pass_u64(&header, &identity);
    pass_u32(&header, &body, UINT32_MAX);
    if (version != BOARD_CP_VERSION) {
        return BOARD_CP_BAD_VERSION;
    }
    if (body != length - HEADER_SIZE - SHA256_DIGEST_SIZE) {
        return BOARD_CP_BAD_FORMAT;
    }
    size_t end = HEADER_SIZE + body;
    uint8_t digest[SHA256_DIGEST_SIZE];
    digest_of(data, end, digest);
    if (memcmp(digest, data + end, sizeof digest) != 0) {
        return BOARD_CP_BAD_HASH;
    }
    if (identity != s->catalog.identity) {
        return BOARD_CP_OTHER_CATALOG;
    }
    memset(scratch, 0, sizeof *scratch);
    scratch->catalog = s->catalog;
    Stream io = {NULL, data, HEADER_SIZE, end, 0};
    pass_body(&io, scratch);
    if (io.bad || io.at != end || !board_invariant_holds(scratch)) {
        return BOARD_CP_BAD_CONTENT;
    }
    for (uint32_t i = 0u; i < scratch->board.ids.count; i++) {
        CardFacts facts;
        if (scratch->catalog.facts(scratch->catalog.data, scratch->board.ids.definition[i],
                                   &facts) != 0 ||
            !board_card_valid(&facts)) {
            return BOARD_CP_BAD_CONTENT;
        }
    }
    memcpy(s, scratch, sizeof *s);
    return BOARD_CP_OK;
}
