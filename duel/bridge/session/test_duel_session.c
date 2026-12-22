/* usage: tests FILE.tfcards, compiled from duel/catalog/fixtures/cards by run_tests.py. Uses the public interface only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../catalog/duel_catalog.h"
#include "../header/duel_api.h"

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                                  \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define ASK_ORDER 3u /* BOARD_ASK_ORDER and BOARD_ACTION_ORDER, as a client of the interface knows them */
#define DO_ORDER 10u

static uint8_t file[65536];
static Catalog *catalog;

static const char *const NAMES[] = {"lab.sky-dragon", "lab.sky-whelp",   "lab.greeter",     "lab.greeter",  "lab.lancer",
                                    "lab.hill-guard", "lab.ember-heir",  "lab.spore",       "lab.fuse",     "lab.return-light",
                                    "lab.sky-call",   "lab.trade",       "lab.surge",       "lab.war-banner", "lab.storm-blade",
                                    "lab.sky-field",  "lab.ambush",      "lab.veto",        "lab.ash-colossus", "lab.hollow-king"};
#define NAME_COUNT ((uint32_t)(sizeof NAMES / sizeof NAMES[0]))
static const char *deck[40];
static const char *const EXTRA[] = {"lab.twin-dragon"};

typedef struct View {
    DuelViewHeader header;
    DuelViewCard card[400];
    DuelViewChoice choice[1100];
} View;

static View view;

static void see(const DuelSession *session, uint32_t viewer) {
    static uint8_t buffer[sizeof(View)];
    size_t need = 0u;
    CHECK(duel_session_view(session, viewer, buffer, sizeof buffer, &need) == DUEL_OK);
    memcpy(&view.header, buffer, sizeof view.header);
    CHECK(view.header.card_count <= 400u && view.header.choice_count <= 1100u);
    memcpy(view.card, buffer + sizeof view.header, view.header.card_count * sizeof view.card[0]);
    memcpy(view.choice, buffer + sizeof view.header + view.header.card_count * sizeof view.card[0],
           view.header.choice_count * sizeof view.choice[0]);
    CHECK(need == sizeof view.header + view.header.card_count * sizeof view.card[0] +
                      view.header.choice_count * sizeof view.choice[0]);
}

static DuelCreateParams params_for(uint32_t seats, uint64_t seed, const DuelDeckList *lists) {
    DuelCreateParams p;
    memset(&p, 0, sizeof p);
    p.struct_size = (uint32_t)sizeof p;
    p.api_major = DUEL_API_VERSION_MAJOR;
    p.api_minor = DUEL_API_VERSION_MINOR;
    p.player_count = seats;
    p.seed = seed;
    p.catalog = catalog;
    p.decks = lists;
    return p;
}

static DuelSession *open_duel(uint32_t seats, uint64_t seed) {
    static DuelDeckList lists[4];
    DuelSession *session = NULL;
    for (uint32_t i = 0u; i < 40u; i++) {
        deck[i] = NAMES[i % NAME_COUNT];
    }
    for (uint32_t seat = 0u; seat < 4u; seat++) {
        lists[seat] = (DuelDeckList){deck, EXTRA, 40u, 1u};
    }
    DuelCreateParams p = params_for(seats, seed, lists);
    CHECK(duel_session_create(&p, &session) == DUEL_OK && session != NULL);
    return session;
}

static DuelStepResult step(DuelSession *session, uint64_t revision) {
    DuelStepResult r;
    memset(&r, 0, sizeof r);
    r.struct_size = (uint32_t)sizeof r;
    CHECK(duel_session_step(session, revision, &r) == DUEL_OK);
    return r;
}

static DuelStatus answer(DuelSession *session, const DuelStepResult *open, const uint32_t *tokens, uint32_t count, DuelReceipt *receipt) {
    DuelAnswer a;
    memset(&a, 0, sizeof a);
    memset(receipt, 0, sizeof *receipt);
    a.struct_size = (uint32_t)sizeof a;
    receipt->struct_size = (uint32_t)sizeof *receipt;
    a.chooser = open->chooser;
    a.revision = open->revision;
    a.request_id = open->request_id;
    a.choices = tokens;
    a.choice_count = count;
    return duel_session_answer(session, &a, receipt);
}

typedef struct Memory {
    uint8_t data[600000];
    size_t length;
    DuelSession *reenter;
    DuelStatus inner;
    int refuse;
} Memory;

static Memory memory;

static DuelStatus keep(void *user, const void *data, size_t length) {
    Memory *m = (Memory *)user;
    if (m->reenter != NULL) {
        DuelStepResult r;
        r.struct_size = (uint32_t)sizeof r;
        m->inner = duel_session_step(m->reenter, 0u, &r);
        CHECK(duel_session_destroy(&m->reenter) == DUEL_BUSY);
    }
    if (m->refuse || length > sizeof m->data) {
        return DUEL_IO_ERROR;
    }
    memcpy(m->data, data, length);
    m->length = length;
    return DUEL_OK;
}

static DuelSession *save_and_restore(DuelSession *session) {
    DuelWriter writer = {(uint32_t)sizeof writer, 0u, &memory, keep};
    DuelRestoreParams p;
    DuelSession *copy = NULL;
    memory.reenter = NULL;
    memory.refuse = 0;
    CHECK(duel_session_checkpoint(session, &writer) == DUEL_OK);
    memset(&p, 0, sizeof p);
    p.struct_size = (uint32_t)sizeof p;
    p.api_major = DUEL_API_VERSION_MAJOR;
    p.api_minor = DUEL_API_VERSION_MINOR;
    p.manifest = catalog;
    p.input = memory.data;
    p.input_length = memory.length;
    CHECK(duel_session_restore(&p, &copy) == DUEL_OK && copy != NULL);
    return copy;
}

/* Tokens of an answer to the open decision, chosen by `*seed`. */
static uint32_t pick(uint32_t *seed, uint32_t tokens[8]) {
    *seed = *seed * 1103515245u + 12345u;
    if (view.header.question == ASK_ORDER) {
        for (uint32_t i = 0u; i < view.header.choice_count; i++) { /* the last one first */
            CHECK(view.choice[i].kind == DO_ORDER && view.choice[i].card != 0u);
            tokens[i] = view.header.choice_count - i;
        }
        return view.header.choice_count;
    }
    tokens[0] = (*seed >> 16) % view.header.choice_count + 1u;
    return 1u;
}

static void test_whole_duels(void) {
    uint32_t orders = 0u;
    for (uint32_t round = 0u; round < 14u; round++) {
        uint32_t seats = round % 3u == 2u ? 4u : 2u;
        DuelSession *session = open_duel(seats, round + 5u);
        uint32_t seed = round * 77u + 1u;
        DuelStepResult r = step(session, 0u);
        CHECK(r.event_count > 0u);
        for (uint32_t n = 0u; r.kind == DUEL_STEP_DECISION && n < 3000u; n++) {
            uint32_t tokens[8];
            DuelReceipt receipt, again;
            see(session, r.chooser);
            CHECK(view.header.request_id == r.request_id && view.header.revision == r.revision && view.header.choice_count > 0u &&
                  view.header.card_count == seats * 41u);
            orders += view.header.question == ASK_ORDER ? 1u : 0u;
            uint32_t count = pick(&seed, tokens);
            CHECK(answer(session, &r, tokens, count, &receipt) == DUEL_OK && receipt.receipt_id == n + 1u);
            if (n % 25u == 0u) {
                DuelSession *copy = save_and_restore(session);
                /* the acknowledgement was lost: the same answer gives the same receipt, also after a restore */
                CHECK(answer(copy, &r, tokens, count, &again) == DUEL_OK && again.receipt_id == receipt.receipt_id &&
                      again.revision == receipt.revision);
                CHECK(duel_session_destroy(&session) == DUEL_OK && session == NULL);
                session = copy;
            }
            r = step(session, receipt.revision);
        }
        CHECK(r.kind == DUEL_STEP_FINISHED);
        see(session, DUEL_VIEW_SPECTATOR);
        CHECK(view.header.finish != 0u && view.header.choice_count == 0u && view.header.chooser == DUEL_VIEW_SPECTATOR);
        CHECK(duel_session_destroy(&session) == DUEL_OK);
    }
    CHECK(orders > 0u);
    PASS("whole_duels_run_through_the_interface_alone_across_saved_files");
}

static void test_views_hide_what_is_hidden(void) {
    DuelSession *session = open_duel(4u, 9u);
    DuelStepResult r = step(session, 0u);
    uint32_t seed = 3u;
    uint32_t set_cards = 0u;
    for (uint32_t n = 0u; n < 200u && r.kind == DUEL_STEP_DECISION; n++) {
        for (uint32_t viewer = 0u; viewer <= 4u; viewer++) {
            see(session, viewer == 4u ? DUEL_VIEW_SPECTATOR : viewer);
            CHECK((view.header.choice_count > 0u) == (viewer == r.chooser));
            for (uint32_t i = 0u; i < view.header.card_count; i++) {
                const DuelViewCard *c = &view.card[i];
                int own = viewer < 4u && (c->zone == 1u || c->zone == 7u ? c->seat == viewer : c->seat == viewer % 2u);
                int hidden = c->zone == 0u || ((c->zone == 1u || c->zone == 7u) && !own) ||
                             ((c->flags & DUEL_CARD_FACE_DOWN) != 0u && !own);
                CHECK((c->definition == 0u) == hidden && (!hidden || (c->atk == 0 && c->def == 0 && c->equipped_to == 0u)));
                set_cards += (c->flags & DUEL_CARD_FACE_DOWN) != 0u && hidden ? 1u : 0u;
            }
        }
        uint32_t tokens[8];
        DuelReceipt receipt;
        see(session, r.chooser);
        CHECK(answer(session, &r, tokens, pick(&seed, tokens), &receipt) == DUEL_OK);
        r = step(session, receipt.revision);
    }
    CHECK(set_cards > 0u && duel_session_destroy(&session) == DUEL_OK);
    PASS("a_view_shows_a_seat_its_own_cards_and_the_choices_only_to_the_chooser");
}

static void test_answers_that_do_not_fit(void) {
    DuelSession *session = open_duel(2u, 1u);
    DuelStepResult r = step(session, 0u);
    DuelReceipt receipt;
    DuelStepResult other = r;
    see(session, r.chooser);
    uint32_t first[2] = {1u, 1u};
    uint32_t beyond = view.header.choice_count + 1u;
    uint32_t zero = 0u;
    CHECK(answer(session, &r, &beyond, 1u, &receipt) == DUEL_STALE && answer(session, &r, &zero, 1u, &receipt) == DUEL_STALE &&
          answer(session, &r, first, 2u, &receipt) == DUEL_STALE && answer(session, &r, NULL, 0u, &receipt) == DUEL_STALE);
    other.chooser = 1u - r.chooser;
    CHECK(answer(session, &other, first, 1u, &receipt) == DUEL_STALE);
    other = r;
    other.revision++;
    CHECK(answer(session, &other, first, 1u, &receipt) == DUEL_STALE);
    other = r;
    other.request_id++;
    CHECK(answer(session, &other, first, 1u, &receipt) == DUEL_STALE);
    CHECK(answer(session, &r, first, 1u, &receipt) == DUEL_OK);
    uint32_t second = 2u;
    CHECK(answer(session, &r, &second, 1u, &receipt) == DUEL_STALE); /* the decision was used for something else */
    DuelStepResult out;
    out.struct_size = (uint32_t)sizeof out;
    CHECK(duel_session_step(session, r.revision, &out) == DUEL_STALE);
    CHECK(duel_session_destroy(&session) == DUEL_OK && duel_session_destroy(&session) == DUEL_OK);
    PASS("a_foreign_stale_or_conflicting_answer_changes_nothing");
}

static void test_saving(void) {
    DuelSession *session = open_duel(2u, 2u);
    DuelWriter writer = {(uint32_t)sizeof writer, 0u, &memory, keep};
    DuelStepResult r = step(session, 0u);
    DuelReceipt receipt;
    uint32_t one = 1u;
    CHECK(answer(session, &r, &one, 1u, &receipt) == DUEL_OK);
    (void)step(session, receipt.revision);
    memory.reenter = session;
    memory.inner = DUEL_OK;
    memory.refuse = 0;
    CHECK(duel_session_checkpoint(session, &writer) == DUEL_OK && memory.inner == DUEL_BUSY);
    memory.reenter = NULL;
    size_t length = memory.length;
    memory.refuse = 1;
    CHECK(duel_session_checkpoint(session, &writer) == DUEL_IO_ERROR);
    memory.refuse = 0;
    DuelRestoreParams p;
    DuelSession *copy = NULL;
    memset(&p, 0, sizeof p);
    p.struct_size = (uint32_t)sizeof p;
    p.api_major = DUEL_API_VERSION_MAJOR;
    p.manifest = catalog;
    p.input = memory.data;
    p.input_length = length;
    CHECK(duel_session_restore(&p, &copy) == DUEL_OK && duel_session_destroy(&copy) == DUEL_OK);
    for (size_t i = 0u; i < length; i += i < 80u ? 1u : 101u) {
        memory.data[i] ^= 4u;
        DuelStatus st = duel_session_restore(&p, &copy);
        CHECK((st == DUEL_INVALID_ARGUMENT || st == DUEL_UNSUPPORTED_VERSION) && copy == NULL);
        memory.data[i] ^= 4u;
    }
    p.input_length = length - 1u;
    CHECK(duel_session_restore(&p, &copy) == DUEL_INVALID_ARGUMENT);
    p.input_length = 10u;
    CHECK(duel_session_restore(&p, &copy) == DUEL_INVALID_ARGUMENT);
    p.input_length = length;
    p.api_major = 2u;
    CHECK(duel_session_restore(&p, &copy) == DUEL_UNSUPPORTED_VERSION);
    p.manifest = NULL;
    CHECK(duel_session_restore(&p, &copy) == DUEL_INVALID_ARGUMENT && duel_session_restore(NULL, &copy) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_destroy(&session) == DUEL_OK);
    PASS("every_changed_byte_of_a_saved_session_is_noticed_and_the_writer_cannot_reenter");
}

static void test_create_arguments(void) {
    static const char *const STRANGE[] = {"lab.nobody"};
    DuelSession *session = NULL;
    DuelDeckList lists[2] = {{deck, EXTRA, 40u, 1u}, {deck, NULL, 40u, 0u}};
    DuelCreateParams p = params_for(2u, 1u, lists);
    CHECK(duel_session_create(&p, &session) == DUEL_OK && duel_session_destroy(&session) == DUEL_OK);
    lists[1].main_count = 4u; /* less than an opening hand */
    CHECK(duel_session_create(&p, &session) == DUEL_INVALID_ARGUMENT && session == NULL);
    lists[1] = (DuelDeckList){STRANGE, NULL, 1u, 0u};
    CHECK(duel_session_create(&p, &session) == DUEL_INVALID_ARGUMENT);
    lists[1] = (DuelDeckList){deck, deck, 40u, 1u}; /* no fusion monster */
    CHECK(duel_session_create(&p, &session) == DUEL_INVALID_ARGUMENT);
    lists[1] = (DuelDeckList){NULL, NULL, 40u, 0u};
    CHECK(duel_session_create(&p, &session) == DUEL_INVALID_ARGUMENT);
    lists[1] = lists[0];
    p.struct_size = 16u;
    CHECK(duel_session_create(&p, &session) == DUEL_INVALID_ARGUMENT);
    p = params_for(3u, 1u, lists);
    CHECK(duel_session_create(&p, &session) == DUEL_INVALID_ARGUMENT);
    p = params_for(2u, 1u, lists);
    p.api_major = 2u;
    CHECK(duel_session_create(&p, &session) == DUEL_UNSUPPORTED_VERSION);
    p = params_for(2u, 1u, NULL);
    CHECK(duel_session_create(&p, &session) == DUEL_INVALID_ARGUMENT && duel_session_create(NULL, &session) == DUEL_INVALID_ARGUMENT &&
          duel_session_create(&p, NULL) == DUEL_INVALID_ARGUMENT);
    size_t need = 0u;
    p = params_for(2u, 1u, lists);
    CHECK(duel_session_create(&p, &session) == DUEL_OK);
    CHECK(duel_session_view(session, 0u, NULL, 0u, &need) == DUEL_BUFFER_TOO_SMALL && need > sizeof(DuelViewHeader));
    CHECK(duel_session_view(session, 2u, NULL, 0u, &need) == DUEL_INVALID_ARGUMENT &&
          duel_session_view(NULL, 0u, NULL, 0u, &need) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_destroy(&session) == DUEL_OK && duel_session_destroy(NULL) == DUEL_INVALID_ARGUMENT);
    PASS("decks_versions_and_arguments_are_checked_before_a_duel_exists");
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    FILE *in = fopen(argv[1], "rb");
    CHECK(in != NULL);
    size_t length = fread(file, 1u, sizeof file, in);
    CHECK(fclose(in) == 0 && catalog_open(file, length, &catalog) == CATALOG_OK);
    test_whole_duels();
    test_views_hide_what_is_hidden();
    test_answers_that_do_not_fit();
    test_saving();
    test_create_arguments();
    catalog_close(catalog);
    return 0;
}
