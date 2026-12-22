/* The boundary of bridge/header, carried out by the board (core/board) with the cards of a catalog (duel/catalog).
 *
 * `catalog` and `manifest` of the parameters are a `const Catalog *`; `bindings` is not used yet and may be NULL. The session borrows
 * the catalog, which must outlive it. Two sessions that run at the same time need two catalogs, because the scripts share its state.
 *
 * A checkpoint is "TFSS", version, the receipt of the last answer, then the bytes of board_cp_write. So a client that lost the
 * acknowledgement can send its answer again after a restore and gets the same receipt instead of a second action.
 */
#include <stdlib.h>
#include <string.h>

#include "../../catalog/duel_catalog.h"
#include "../../core/board/duel_board_cp.h"
#include "../header/duel_api.h"
#include "../negotiation/duel_negotiate.h"

#define DEFAULT_LIFE_POINTS 8000
#define DEFAULT_MAX_TURNS 200u
#define OPENING_HAND 5u
#define ACTIONS_MAX 1024u
#define SAVE_VERSION 1u
#define SAVE_HEADER 64u
#define TOKEN_CARD 0x80000000u
#define DECK_CARDS_MAX ZONES_PILE_CAPACITY

_Static_assert(DUEL_VIEW_SPECTATOR == TEAMS_NONE && DUEL_NO_SIDE == BOARD_NOBODY, "the interface repeats two numbers of the engine");

/* The last accepted answer, kept to recognise a repetition. */
typedef struct LastAnswer {
    uint64_t revision;
    uint64_t request;
    uint32_t chooser;
    uint32_t count;
    uint32_t token[ORDER_SEG_MAX];
    uint64_t receipt; /* 0 = no answer yet */
} LastAnswer;

struct DuelSession {
    DuelSessionState state;
    DuelSessionState scratch;
    LastAnswer last;
    uint32_t reported; /* journal events told by step so far */
    int busy;
    Action action[ACTIONS_MAX];
    uint8_t save[SAVE_HEADER + BOARD_CP_MAX];
};

static int size_ok(uint32_t declared, size_t known) {
    return declared >= known;
}

static DuelStatus check_version(uint32_t major, uint32_t minor) {
    EngineOffer engine = {{(uint16_t)DUEL_API_VERSION_MAJOR, (uint16_t)DUEL_API_VERSION_MINOR},
                          DUEL_CAP_CHECKPOINT | DUEL_CAP_LUA_EXTENSIONS};
    if (major > 0xFFFFu || minor > 0xFFFFu) {
        return DUEL_UNSUPPORTED_VERSION;
    }
    ClientNeed client = {{(uint16_t)major, (uint16_t)minor}, {(uint16_t)major, 0u}, 0u, 0u};
    Agreement agreed;
    return negotiate(&engine, &client, &agreed) == NEGOTIATE_OK ? DUEL_OK : DUEL_UNSUPPORTED_VERSION;
}

/* ---- create ---------------------------------------------------------------------------------------------- */

typedef struct DeckNumbers {
    uint32_t main[DECK_CARDS_MAX];
    uint32_t extra[DECK_CARDS_MAX];
} DeckNumbers;

static int find_all(const Catalog *catalog, const char *const *ids, uint32_t count, uint32_t *out) {
    if (count > DECK_CARDS_MAX || (ids == NULL && count > 0u)) {
        return 0;
    }
    for (uint32_t i = 0u; i < count; i++) {
        out[i] = catalog_find(catalog, ids[i]);
        if (out[i] == 0u) {
            return 0;
        }
    }
    return 1;
}

static DuelStatus status_of(BoardStatus status) {
    switch (status) {
    case BOARD_OK:
    case BOARD_WAITING:
    case BOARD_FINISHED:
        return DUEL_OK;
    case BOARD_INVALID_ARGUMENT:
    case BOARD_UNKNOWN_CARD:
        return DUEL_INVALID_ARGUMENT;
    case BOARD_STALE:
    case BOARD_ILLEGAL:
        return DUEL_STALE;
    case BOARD_LIMIT:
    case BOARD_FAULT:
    default:
        return DUEL_FAULT;
    }
}

static DuelStatus start(DuelSession *session, const DuelCreateParams *params, DeckNumbers *decks) {
    const Catalog *catalog = (const Catalog *)params->catalog;
    BoardSetup setup;
    memset(&setup, 0, sizeof setup);
    setup.seat_count = (uint8_t)params->player_count;
    setup.first_side = (uint8_t)params->first_side;
    setup.life_points = params->life_points == 0 ? DEFAULT_LIFE_POINTS : params->life_points;
    setup.opening_hand = OPENING_HAND;
    setup.max_turns = params->max_turns == 0u ? DEFAULT_MAX_TURNS : params->max_turns;
    setup.seed = params->seed;
    for (uint32_t seat = 0u; seat < params->player_count; seat++) {
        const DuelDeckList *deck = &params->decks[seat];
        if (!find_all(catalog, deck->main, deck->main_count, decks[seat].main) ||
            !find_all(catalog, deck->extra, deck->extra_count, decks[seat].extra)) {
            return DUEL_INVALID_ARGUMENT;
        }
        setup.deck[seat] = (BoardDeck){decks[seat].main, deck->main_count};
        setup.extra[seat] = (BoardDeck){decks[seat].extra, deck->extra_count};
    }
    return status_of(board_start(&session->state, &setup, catalog_for_board(catalog)));
}

DuelStatus duel_session_create(const DuelCreateParams *params, DuelSession **out_session) {
    if (params == NULL || out_session == NULL) {
        return DUEL_INVALID_ARGUMENT;
    }
    *out_session = NULL;
    if (!size_ok(params->struct_size, sizeof *params) || params->reserved != 0u ||
        (params->player_count != 2u && params->player_count != 4u) || params->catalog == NULL || params->decks == NULL ||
        params->life_points < 0 || params->first_side > 1u || params->reserved3 != 0u) {
        return DUEL_INVALID_ARGUMENT;
    }
    DuelStatus status = check_version(params->api_major, params->api_minor);
    if (status != DUEL_OK) {
        return status;
    }
    DuelSession *session = (DuelSession *)calloc(1u, sizeof *session);
    DeckNumbers *decks = (DeckNumbers *)calloc(params->player_count, sizeof *decks);
    status = session == NULL || decks == NULL ? DUEL_FAULT : start(session, params, decks);
    free(decks);
    if (status != DUEL_OK) {
        free(session);
        return status;
    }
    *out_session = session;
    return DUEL_OK;
}

DuelStatus duel_session_destroy(DuelSession **session) {
    if (session == NULL) {
        return DUEL_INVALID_ARGUMENT;
    }
    if (*session != NULL && (*session)->busy) {
        return DUEL_BUSY;
    }
    free(*session);
    *session = NULL;
    return DUEL_OK;
}

/* ---- step --------------------------------------------------------------------------------------------------- */

DuelStatus duel_session_step(DuelSession *session, uint64_t expected_revision, DuelStepResult *out) {
    if (session == NULL || out == NULL || !size_ok(out->struct_size, sizeof *out)) {
        return DUEL_INVALID_ARGUMENT;
    }
    if (session->busy) {
        return DUEL_BUSY;
    }
    DuelSessionState *s = &session->state;
    if (expected_revision != s->core.revision) {
        return DUEL_STALE;
    }
    BoardStatus status = board_advance(s);
    uint32_t events = s->core.journal.committed;
    uint32_t size = out->struct_size;
    memset(out, 0, sizeof *out);
    out->struct_size = size;
    out->kind = (uint32_t)(status == BOARD_WAITING    ? DUEL_STEP_DECISION
                           : status == BOARD_FINISHED ? DUEL_STEP_FINISHED
                                                      : DUEL_STEP_FAULT);
    out->revision = s->core.revision;
    out->request_id = s->core.pending.active ? s->core.pending.id.value : 0u;
    out->chooser = s->core.pending.active ? s->core.pending.actor.value : DUEL_VIEW_SPECTATOR;
    out->event_count = events - session->reported;
    session->reported = events;
    return DUEL_OK;
}

/* ---- view ----------------------------------------------------------------------------------------------------- */

static uint32_t token_of(const DuelBoard *board, InstanceId card) {
    ZoneId at = {0u, 0u};
    if (card.value == 0u || zones_locate(&board->zones, card, &at) != ZONES_OK) {
        return 0u;
    }
    for (uint32_t position = 0u; position < zones_capacity((ZoneKind)at.kind); position++) {
        InstanceId there = {0u};
        if (zones_at(&board->zones, at, position, &there) == ZONES_OK && there.value == card.value) {
            return TOKEN_CARD | (uint32_t)at.player << 16 | (uint32_t)at.kind << 8 | position;
        }
    }
    return 0u;
}

static void fill_header(const DuelSessionState *s, uint32_t viewer, DuelViewHeader *h) {
    const DuelBoard *board = &s->board;
    memset(h, 0, sizeof *h);
    h->format = DUEL_VIEW_FORMAT;
    h->viewer = viewer;
    h->revision = s->core.revision;
    h->request_id = s->core.pending.active ? s->core.pending.id.value : 0u;
    h->turn = board->turn.turn;
    h->turn_side = board->turn.player;
    h->phase = board->turn.phase;
    h->question = board->fx.question;
    h->chooser = s->core.pending.active ? s->core.pending.actor.value : DUEL_VIEW_SPECTATOR;
    h->winner = board->winner;
    h->finish = board->finish;
    h->life_points[0] = board->lp[0];
    h->life_points[1] = board->lp[1];
}

static void fill_card(const DuelSessionState *s, uint32_t viewer, ZoneId zone, uint32_t position, InstanceId card, DuelViewCard *out) {
    const DuelBoard *board = &s->board;
    DefinitionId definition = {0u};
    memset(out, 0, sizeof *out);
    out->token = TOKEN_CARD | (uint32_t)zone.player << 16 | (uint32_t)zone.kind << 8 | position;
    out->seat = zone.player;
    out->zone = zone.kind;
    out->position = position;
    out->flags = (board->face_down[card.value - 1u] ? DUEL_CARD_FACE_DOWN : 0u) |
                 (board->in_defense[card.value - 1u] ? DUEL_CARD_DEFENSE : 0u);
    if (!board_can_see(board, (uint8_t)viewer, card) || ids_definition_of(&board->ids, card, &definition) != IDS_OK) {
        return;
    }
    out->definition = definition.value;
    out->equipped_to = token_of(board, (InstanceId){board->equipped_to[card.value - 1u]});
    if (board_stats(s, card, &out->atk, &out->def)) {
        out->flags |= DUEL_CARD_IS_MONSTER;
    }
}

static uint32_t count_cards(const DuelBoard *board) {
    uint32_t n = 0u;
    for (uint32_t id = 1u; id <= board->ids.count; id++) {
        n += board->zones.placed[id] ? 1u : 0u;
    }
    return n;
}

static uint8_t *write_cards(const DuelSessionState *s, uint32_t viewer, uint8_t *at) {
    for (uint8_t seat = 0u; seat < s->board.layout.player_count; seat++) {
        for (uint8_t kind = 0u; kind < (uint8_t)ZONE_KIND_COUNT; kind++) {
            for (uint32_t position = 0u; position < zones_capacity((ZoneKind)kind); position++) {
                InstanceId card = {0u};
                ZoneId zone = {seat, kind};
                DuelViewCard out;
                if (zones_at(&s->board.zones, zone, position, &card) != ZONES_OK) {
                    continue;
                }
                fill_card(s, viewer, zone, position, card, &out);
                memcpy(at, &out, sizeof out);
                at += sizeof out;
            }
        }
    }
    return at;
}

/* The choices of the open decision. Their tokens are 1, 2, ... in the fixed order of the board. */
static uint32_t count_choices(const DuelSession *session, Action *action) {
    InstanceId trigger[ORDER_SEG_MAX];
    uint32_t n = board_order_triggers(&session->state, trigger);
    if (n == 0u) {
        board_list_actions(&session->state, action, ACTIONS_MAX, &n);
    }
    return n > ACTIONS_MAX ? ACTIONS_MAX : n;
}

static void fill_choice(const DuelSessionState *s, const Action *action, uint32_t index, DuelViewChoice *out) {
    const DuelBoard *board = &s->board;
    InstanceId trigger[ORDER_SEG_MAX];
    memset(out, 0, sizeof *out);
    out->token = index + 1u;
    if (index < board_order_triggers(s, trigger)) {
        out->kind = BOARD_ACTION_ORDER;
        out->card = token_of(board, trigger[index]);
        return;
    }
    out->kind = action->kind;
    out->card = token_of(board, (InstanceId){action->param[0]});
    if (action->kind == BOARD_ACTION_ATTACK) {
        out->target = token_of(board, (InstanceId){action->param[1]});
    } else {
        out->amount = action->param[1];
    }
}

DuelStatus duel_session_view(const DuelSession *session, uint32_t viewer, void *destination, size_t capacity, size_t *required) {
    if (session == NULL || required == NULL || (destination == NULL && capacity != 0u)) {
        return DUEL_INVALID_ARGUMENT;
    }
    *required = 0u;
    const DuelSessionState *s = &session->state;
    if (viewer != DUEL_VIEW_SPECTATOR && viewer >= s->board.layout.player_count) {
        return DUEL_INVALID_ARGUMENT;
    }
    if (session->busy) {
        return DUEL_BUSY;
    }
    DuelViewHeader header;
    Action *action = (Action *)calloc(ACTIONS_MAX, sizeof *action);
    if (action == NULL) {
        return DUEL_FAULT;
    }
    fill_header(s, viewer, &header);
    header.card_count = count_cards(&s->board);
    header.choice_count = header.chooser == viewer && viewer != DUEL_VIEW_SPECTATOR ? count_choices(session, action) : 0u;
    *required = sizeof header + header.card_count * sizeof(DuelViewCard) + header.choice_count * sizeof(DuelViewChoice);
    if (capacity >= *required) {
        uint8_t *at = (uint8_t *)destination;
        memcpy(at, &header, sizeof header);
        at = write_cards(s, viewer, at + sizeof header);
        for (uint32_t i = 0u; i < header.choice_count; i++) {
            DuelViewChoice choice;
            fill_choice(s, &action[i], i, &choice);
            memcpy(at, &choice, sizeof choice);
            at += sizeof choice;
        }
    }
    free(action);
    return capacity >= *required ? DUEL_OK : DUEL_BUFFER_TOO_SMALL;
}

/* ---- answer ----------------------------------------------------------------------------------------------------- */

static int is_repetition(const LastAnswer *last, const DuelAnswer *answer) {
    return last->receipt != 0u && last->revision == answer->revision && last->request == answer->request_id &&
           last->chooser == answer->chooser && last->count == answer->choice_count && answer->choice_count <= ORDER_SEG_MAX &&
           memcmp(last->token, answer->choices, answer->choice_count * sizeof answer->choices[0]) == 0;
}

/* The action behind the tokens; 0 when they do not name one. */
static int action_of(DuelSession *session, const DuelAnswer *answer, Action *out) {
    InstanceId trigger[ORDER_SEG_MAX];
    uint32_t triggers = board_order_triggers(&session->state, trigger);
    if (triggers > 0u) {
        *out = (Action){BOARD_ACTION_ORDER, {0u, 0u}};
        if (answer->choice_count != triggers) {
            return 0;
        }
        for (uint32_t i = 0u; i < triggers; i++) {
            if (answer->choices[i] < 1u || answer->choices[i] > triggers) {
                return 0;
            }
            out->param[0] |= (answer->choices[i] - 1u) << (4u * i);
        }
        return 1;
    }
    uint32_t n = count_choices(session, session->action);
    if (answer->choice_count != 1u || answer->choices[0] < 1u || answer->choices[0] > n) {
        return 0;
    }
    *out = session->action[answer->choices[0] - 1u];
    return 1;
}

static void fill_receipt(const DuelSession *session, DuelReceipt *out) {
    out->reserved = 0u;
    out->receipt_id = session->last.receipt;
    out->revision = session->last.revision + 1u; /* an accepted answer moves the revision by one */
}

DuelStatus duel_session_answer(DuelSession *session, const DuelAnswer *answer, DuelReceipt *out) {
    if (session == NULL || answer == NULL || out == NULL || !size_ok(answer->struct_size, sizeof *answer) ||
        !size_ok(out->struct_size, sizeof *out) || (answer->choices == NULL && answer->choice_count != 0u)) {
        return DUEL_INVALID_ARGUMENT;
    }
    if (session->busy) {
        return DUEL_BUSY;
    }
    if (is_repetition(&session->last, answer)) {
        fill_receipt(session, out);
        return DUEL_OK;
    }
    const DuelCore *core = &session->state.core;
    Action action;
    if (!core->pending.active || answer->revision != core->revision || answer->request_id != core->pending.id.value ||
        answer->chooser != core->pending.actor.value || !action_of(session, answer, &action)) {
        return DUEL_STALE;
    }
    SubmittedDecision who = {core->pending.id, core->pending.revision, core->pending.actor};
    LastAnswer accepted;
    memset(&accepted, 0, sizeof accepted);
    accepted.revision = answer->revision;
    accepted.request = answer->request_id;
    accepted.chooser = answer->chooser;
    accepted.count = answer->choice_count;
    memcpy(accepted.token, answer->choices, answer->choice_count * sizeof answer->choices[0]);
    accepted.receipt = session->last.receipt + 1u;
    DuelStatus status = status_of(board_submit(&session->state, &who, &action));
    if (status == DUEL_OK) {
        session->last = accepted;
        fill_receipt(session, out);
    }
    return status;
}

/* ---- checkpoint -------------------------------------------------------------------------------------------------- */

static void put_u32(uint8_t *at, uint32_t v) {
    for (uint32_t i = 0u; i < 4u; i++) {
        at[i] = (uint8_t)(v >> (8u * i));
    }
}

static uint32_t get_u32(const uint8_t *at) {
    return (uint32_t)at[0] | (uint32_t)at[1] << 8 | (uint32_t)at[2] << 16 | (uint32_t)at[3] << 24;
}

/* "TFSS", version, revision, request, chooser, count, receipt, 8 tokens, 1 unused: 64 bytes. Revisions, requests and receipts of the
 * engine fit in 32 bits. The board has its own hash; this part repeats it as an unused word so that a changed receipt shows. */
static void put_last(const LastAnswer *last, uint32_t check, uint8_t out[SAVE_HEADER]) {
    memcpy(out, "TFSS", 4u);
    put_u32(out + 4, SAVE_VERSION);
    put_u32(out + 8, (uint32_t)last->revision);
    put_u32(out + 12, (uint32_t)last->request);
    put_u32(out + 16, last->chooser);
    put_u32(out + 20, last->count);
    put_u32(out + 24, (uint32_t)last->receipt);
    for (uint32_t i = 0u; i < ORDER_SEG_MAX; i++) {
        put_u32(out + 28 + 4u * i, last->token[i]);
    }
    uint32_t sum = check;
    for (uint32_t i = 0u; i < 60u; i++) {
        sum = (sum ^ out[i]) * 16777619u;
    }
    put_u32(out + 60, sum);
}

static int get_last(const uint8_t *in, uint32_t check, LastAnswer *last) {
    uint8_t again[SAVE_HEADER];
    memset(last, 0, sizeof *last);
    last->revision = get_u32(in + 8);
    last->request = get_u32(in + 12);
    last->chooser = get_u32(in + 16);
    last->count = get_u32(in + 20);
    last->receipt = get_u32(in + 24);
    for (uint32_t i = 0u; i < ORDER_SEG_MAX; i++) {
        last->token[i] = get_u32(in + 28 + 4u * i);
    }
    put_last(last, check, again);
    return last->count <= ORDER_SEG_MAX && memcmp(in, again, sizeof again) == 0;
}

DuelStatus duel_session_checkpoint(DuelSession *session, const DuelWriter *writer) {
    if (session == NULL || writer == NULL || writer->write == NULL || !size_ok(writer->struct_size, sizeof *writer) ||
        writer->reserved != 0u) {
        return DUEL_INVALID_ARGUMENT;
    }
    if (session->busy) {
        return DUEL_BUSY;
    }
    size_t length = 0u;
    if (board_cp_write(&session->state, session->save + SAVE_HEADER, BOARD_CP_MAX, &length) != BOARD_CP_OK) {
        return DUEL_FAULT;
    }
    /* the last bytes of the board's part belong to its SHA-256 */
    put_last(&session->last, get_u32(session->save + SAVE_HEADER + length - 4u), session->save);
    session->busy = 1; /* the host must not come back into this session from its writer */
    DuelStatus written = writer->write(writer->user, session->save, SAVE_HEADER + length);
    session->busy = 0;
    return written == DUEL_OK ? DUEL_OK : DUEL_IO_ERROR;
}

static DuelStatus restore(DuelSession *session, const DuelRestoreParams *params) {
    const uint8_t *input = (const uint8_t *)params->input;
    size_t length = params->input_length;
    if (length <= SAVE_HEADER + 4u || length > SAVE_HEADER + BOARD_CP_MAX || memcmp(input, "TFSS", 4u) != 0) {
        return DUEL_INVALID_ARGUMENT;
    }
    if (get_u32(input + 4) != SAVE_VERSION) {
        return DUEL_UNSUPPORTED_VERSION;
    }
    session->state.catalog = *catalog_for_board((const Catalog *)params->manifest);
    if (!get_last(input, get_u32(input + length - 4u), &session->last) ||
        board_cp_restore(&session->state, &session->scratch, input + SAVE_HEADER, length - SAVE_HEADER) != BOARD_CP_OK) {
        return DUEL_INVALID_ARGUMENT;
    }
    session->reported = session->state.core.journal.committed;
    return DUEL_OK;
}

DuelStatus duel_session_restore(const DuelRestoreParams *params, DuelSession **out_session) {
    if (params == NULL || out_session == NULL) {
        return DUEL_INVALID_ARGUMENT;
    }
    *out_session = NULL;
    if (!size_ok(params->struct_size, sizeof *params) || params->manifest == NULL ||
        (params->input == NULL && params->input_length != 0u) || params->reserved != 0u || params->reserved2 != 0u) {
        return DUEL_INVALID_ARGUMENT;
    }
    DuelStatus status = check_version(params->api_major, params->api_minor);
    if (status != DUEL_OK) {
        return status;
    }
    DuelSession *session = (DuelSession *)calloc(1u, sizeof *session);
    if (session == NULL) {
        return DUEL_FAULT;
    }
    status = restore(session, params);
    if (status != DUEL_OK) {
        free(session);
        return status;
    }
    *out_session = session;
    return DUEL_OK;
}
