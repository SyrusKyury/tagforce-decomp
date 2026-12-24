/* usage: tests FILE.tfcards, compiled from fixtures/cards by run_tests.py */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../core/board/duel_board_cp.h"
#include "../core/execution/serialize/duel_serialize.h"
#include "duel_catalog.h"

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                                  \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define DECK 40u

static uint8_t file[65536], bad[65536];
static size_t length;
static Catalog *catalog;
static DuelSessionState duel, other, scratch;
static uint8_t saved[BOARD_CP_MAX];

static uint32_t id_of(const char *id) {
    uint32_t n = catalog_find(catalog, id);
    CHECK(n != 0u);
    return n;
}

static void test_every_card_can_be_played(void) {
    CHECK(catalog_open(file, length, &catalog) == CATALOG_OK && catalog_count(catalog) >= 20u);
    for (uint32_t i = 1u; i <= catalog_count(catalog); i++) {
        CatalogCard card;
        CardFacts facts;
        CHECK(catalog_card(catalog, i, &card) && catalog_find(catalog, card.id) == i);
        if (card.problem != NULL) {
            printf("%s: %s\n", card.id, card.problem);
        }
        CHECK(card.problem == NULL && card.name[0] != '\0');
        const CardCatalog *board = catalog_for_board(catalog);
        CHECK(board->facts(board->data, (DefinitionId){i}, &facts) == 0 && board_card_valid(&facts));
    }
    CatalogCard king;
    CHECK(catalog_card(catalog, id_of("lab.hollow-king"), &king) && king.atk == CATALOG_UNKNOWN_STAT && king.def == 0);
    CHECK(catalog_find(catalog, "lab.nobody") == 0u && catalog_find(catalog, "") == 0u && catalog_identity(catalog) != 0u);
    PASS("every_example_card_loads_and_is_found_by_its_id");
}

static void start(DuelSessionState *s, uint8_t seats, uint64_t seed, const uint32_t (*deck)[DECK]) {
    static uint32_t extra[1];
    BoardSetup setup;
    memset(&setup, 0, sizeof setup);
    extra[0] = id_of("lab.twin-dragon");
    setup.seat_count = seats;
    setup.life_points = 8000;
    setup.opening_hand = 5u;
    setup.max_turns = 80u;
    setup.seed = seed;
    for (uint32_t seat = 0u; seat < seats; seat++) {
        setup.deck[seat] = (BoardDeck){deck[seat], DECK};
        setup.extra[seat] = (BoardDeck){extra, 1u};
    }
    CHECK(board_start(s, &setup, catalog_for_board(catalog)) == BOARD_OK && board_advance(s) == BOARD_WAITING);
}

static uint32_t second_parameters(const DuelSessionState *s, uint16_t kind) {
    return kind == BOARD_ACTION_ATTACK                                             ? s->board.ids.count + 1u
           : kind == BOARD_ACTION_SUMMON || kind == BOARD_ACTION_SET_MONSTER ? 32u
           : kind == BOARD_ACTION_ACTIVATE                                         ? CARD_EFFECTS_MAX
                                                                                   : 1u;
}

/* One legal action, chosen by `*seed`: a number of the list, never the end of a phase when there is something else twice. */
static Action choose(const DuelSessionState *s, uint32_t *seed) {
    static Action legal[1024];
    uint32_t n = 0u;
    for (uint16_t kind = BOARD_ACTION_SUMMON; kind <= BOARD_ACTION_SPECIAL; kind++) {
        for (uint32_t card = 0u; card <= s->board.ids.count; card++) {
            for (uint32_t p = 0u; p < second_parameters(s, kind); p++) {
                Action a = {kind, {card, p}};
                if (n < 1024u && board_action_legal(s, &a)) {
                    legal[n++] = a;
                }
            }
        }
    }
    CHECK(n > 0u);
    Action a = legal[0];
    for (uint32_t tries = 0u; tries < 3u; tries++) {
        *seed = *seed * 1103515245u + 12345u;
        a = legal[(*seed >> 16) % n];
        if (a.kind != BOARD_ACTION_END_TURN && a.kind != BOARD_ACTION_NEXT_PHASE) {
            break;
        }
    }
    return a;
}

static void test_duels_with_scripted_cards(void) {
    uint32_t ended[JOURNAL_LINK_SCRIPT_FAILED + 1u] = {0u};
    uint32_t used[128] = {0u};
    size_t n = 0u;
    for (uint32_t round = 0u; round < 16u; round++) {
        uint32_t deck[4][DECK];
        uint32_t seed = round * 31337u + 11u;
        uint32_t fusion = id_of("lab.twin-dragon");
        for (uint32_t i = 0u; i < 4u * DECK; i++) {
            uint32_t d = (i * 5u + round) % catalog_count(catalog) + 1u;
            deck[i / DECK][i % DECK] = d == fusion ? id_of("lab.sky-dragon") : d;
        }
        uint8_t seats = round % 4u == 3u ? 4u : 2u;
        start(&duel, seats, round + 1u, (const uint32_t (*)[DECK])deck);
        start(&other, seats, round + 1u, (const uint32_t (*)[DECK])deck);
        for (uint32_t step = 0u; step < 800u && duel.board.finish == BOARD_RUNNING; step++) {
            Action a = choose(&duel, &seed);
            SubmittedDecision who = {duel.core.pending.id, duel.core.pending.revision, duel.core.pending.actor};
            if (step % 7u == 0u) { /* the copy goes on from its own file */
                CHECK(board_cp_write(&other, saved, sizeof saved, &n) == BOARD_CP_OK);
                other.catalog = *catalog_for_board(catalog);
                CHECK(board_cp_restore(&other, &scratch, saved, n) == BOARD_CP_OK);
            }
            CHECK(board_submit(&duel, &who, &a) == BOARD_OK && board_submit(&other, &who, &a) == BOARD_OK);
            BoardStatus st = board_advance(&duel);
            CHECK(board_advance(&other) == st && (st == BOARD_WAITING || st == BOARD_FINISHED) && board_invariant_holds(&duel));
        }
        CHECK(duel.board.finish != BOARD_RUNNING && duel.core.journal.committed == other.core.journal.committed);
        CHECK(memcmp(duel.core.journal.events, other.core.journal.events,
                     duel.core.journal.committed * sizeof duel.core.journal.events[0]) == 0);
        for (uint32_t i = 0u; i < duel.core.journal.committed; i++) {
            const JournalEvent *e = &duel.core.journal.events[i];
            if (e->kind == JOURNAL_KIND_RESOLVED) {
                ended[e->value[1]]++;
            } else if (e->kind == JOURNAL_KIND_ACTIVATED) {
                used[duel.board.ids.definition[e->value[0] - 1u].value]++;
            }
        }
    }
    if (ended[JOURNAL_LINK_SCRIPT_FAILED] != 0u) {
        printf("%s\n", catalog_last_script_error(catalog));
    }
    CHECK(ended[JOURNAL_LINK_DONE] > 50u && ended[JOURNAL_LINK_NEGATED] > 0u && ended[JOURNAL_LINK_SCRIPT_FAILED] == 0u);
    static const char *const MUST[] = {"lab.lancer",   "lab.greeter",   "lab.ember-heir", "lab.spore",      "lab.fuse",
                                       "lab.tide-rite", "lab.return-light", "lab.sky-call",   "lab.trade",      "lab.surge",
                                       "lab.war-banner", "lab.storm-blade", "lab.sky-field",  "lab.ambush",     "lab.veto",
                                       "lab.grave-mist"};
    for (size_t i = 0u; i < sizeof MUST / sizeof MUST[0]; i++) {
        if (used[id_of(MUST[i])] == 0u) {
            printf("never used: %s\n", MUST[i]);
        }
        CHECK(used[id_of(MUST[i])] > 0u);
    }
    PASS("duels_with_every_example_card_finish_and_continue_identically_from_a_file");
}

static void reseal(uint8_t *data, size_t n) {
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, data, n - SHA256_DIGEST_SIZE);
    sha256_final(&sha, data + n - SHA256_DIGEST_SIZE);
}

static void test_damaged_files(void) {
    Catalog *c = NULL;
    memcpy(bad, file, length);
    bad[length / 2u] ^= 1u;
    CHECK(catalog_open(bad, length, &c) == CATALOG_BAD_HASH && c == NULL);
    memcpy(bad, file, length);
    bad[4] = 9u;
    CHECK(catalog_open(bad, length, &c) == CATALOG_BAD_VERSION);
    bad[0] = 'X';
    CHECK(catalog_open(bad, length, &c) == CATALOG_BAD_FORMAT);
    for (size_t n = 1u; n < length; n += 97u) {
        CHECK(catalog_open(file, n, &c) != CATALOG_OK && c == NULL);
    }
    uint32_t refused = 0u, problems = 0u;
    for (size_t i = 8u; i < length - SHA256_DIGEST_SIZE; i += 23u) { /* a valid hash over changed bytes: no crash */
        memcpy(bad, file, length);
        bad[i] ^= (uint8_t)(1u << (i % 8u));
        reseal(bad, length);
        CatalogStatus st = catalog_open(bad, length, &c);
        CHECK(st == CATALOG_OK || st == CATALOG_BAD_FORMAT);
        refused += st != CATALOG_OK ? 1u : 0u;
        for (uint32_t d = 1u; st == CATALOG_OK && d <= catalog_count(c); d++) {
            CatalogCard card;
            CardFacts facts;
            CHECK(catalog_card(c, d, &card));
            const CardCatalog *board = catalog_for_board(c);
            CHECK((board->facts(board->data, (DefinitionId){d}, &facts) == 0) == (card.problem == NULL));
            CHECK(card.problem != NULL || board_card_valid(&facts));
            problems += card.problem != NULL ? 1u : 0u;
        }
        CHECK(st != CATALOG_OK || catalog_identity(c) != catalog_identity(catalog));
        catalog_close(c);
        c = NULL;
    }
    CHECK(refused > 0u && problems > 0u);
    PASS("a_damaged_file_is_refused_and_a_broken_card_does_not_take_the_others_with_it");
}

/* Replaces one text of the file by another of the same length. */
static Catalog *with_text(const char *from, const char *to) {
    Catalog *c = NULL;
    size_t n = strlen(from);
    CHECK(strlen(to) == n);
    memcpy(bad, file, length);
    size_t i = 0u;
    while (i + n < length && memcmp(bad + i, from, n) != 0) {
        i++;
    }
    CHECK(i + n < length);
    memcpy(bad + i, to, n);
    reseal(bad, length);
    CHECK(catalog_open(bad, length, &c) == CATALOG_OK);
    return c;
}

static void test_a_problem_names_its_reason(void) {
    CatalogCard card;
    Catalog *c = with_text("ctx:destroy(targets)", "ctx:destroy(targets(");
    uint32_t broken = 0u;
    for (uint32_t d = 1u; d <= catalog_count(c); d++) {
        CHECK(catalog_card(c, d, &card));
        broken += card.problem != NULL ? 1u : 0u;
        CHECK(card.problem == NULL || strstr(card.problem, ".lua:") != NULL);
    }
    CHECK(broken == 1u);
    catalog_close(c);
    /* ATK "?" and nothing that computes it for this very card */
    static const char FROM[] = "return Effect.continuous {\n    apply = Status.atk(function(ctx)\n        return 200 *";
    char to[sizeof FROM];
    memset(to, ' ', sizeof to);
    static const char TO[] = "return Effect.continuous{target=Target.all{},apply=Status.atk(function()return 9*";
    CHECK(sizeof TO <= sizeof to);
    memcpy(to, TO, sizeof TO - 1u);
    to[sizeof to - 1u] = '\0';
    c = with_text(FROM, to);
    CHECK(catalog_card(c, catalog_find(c, "lab.hollow-king"), &card) && card.problem != NULL && strstr(card.problem, "\"?\"") != NULL);
    catalog_close(c);
    PASS("a_problem_names_the_file_and_the_line");
}

/* Opens the file with another byte of flags for one card. */
static CatalogStatus with_flags(const char *id, uint8_t flags, Catalog **c) {
    size_t n = strlen(id), i = 0u;
    memcpy(bad, file, length);
    while (i + n < length && (memcmp(bad + i, id, n) != 0 || bad[i - 1u] != 0u || bad[i - 4u] != n)) {
        i++;
    }
    CHECK(i + n < length);
    for (unsigned text = 0u; text < 2u; text++) { /* the name and the description */
        i += n;
        n = (size_t)bad[i] | (size_t)bad[i + 1u] << 8u;
        i += 4u;
    }
    bad[i + n + 6u] = flags;
    reseal(bad, length);
    return catalog_open(bad, length, c);
}

static void test_exclusive(void) {
    static const uint8_t FLAGS[] = {0u, 4u, 5u};
    Catalog *c = NULL;
    for (size_t i = 0u; i < sizeof FLAGS; i++) {
        CardFacts facts;
        CHECK(with_flags("lab.twin-dragon", FLAGS[i], &c) == CATALOG_OK);
        const CardCatalog *board = catalog_for_board(c);
        CHECK(board->facts(board->data, (DefinitionId){catalog_find(c, "lab.twin-dragon")}, &facts) == 0);
        CHECK(facts.exclusive == (FLAGS[i] >> 2u) && facts.special_only && facts.no_ordinary == (FLAGS[i] & 1u));
        CHECK(board->facts(board->data, (DefinitionId){catalog_find(c, "lab.sky-dragon")}, &facts) == 0 && !facts.exclusive);
        catalog_close(c);
        c = NULL;
    }
    CHECK(with_flags("lab.twin-dragon", 8u, &c) == CATALOG_BAD_FORMAT); /* an unknown flag */
    CHECK(with_flags("lab.sky-dragon", 1u, &c) == CATALOG_OK);
    catalog_close(c);
    CHECK(with_flags("lab.sky-dragon", 4u, &c) == CATALOG_BAD_FORMAT); /* not a Fusion Monster */
    PASS("only_a_fusion_monster_can_be_exclusive");
}

static void test_arguments(void) {
    Catalog *c = NULL;
    CatalogCard card;
    CHECK(catalog_open(NULL, 5u, &c) == CATALOG_INVALID_ARGUMENT && catalog_open(file, 0u, &c) == CATALOG_INVALID_ARGUMENT &&
          catalog_open(file, length, NULL) == CATALOG_INVALID_ARGUMENT);
    CHECK(!catalog_card(catalog, 0u, &card) && !catalog_card(catalog, catalog_count(catalog) + 1u, &card) &&
          !catalog_card(NULL, 1u, &card));
    CHECK(catalog_count(NULL) == 0u && catalog_find(NULL, "x") == 0u && catalog_identity(NULL) == 0u &&
          catalog_for_board(NULL) == NULL && strcmp(catalog_last_script_error(NULL), "") == 0);
    catalog_close(NULL);
    PASS("arguments_are_checked");
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    FILE *in = fopen(argv[1], "rb");
    CHECK(in != NULL);
    length = fread(file, 1u, sizeof file, in);
    CHECK(length > 0u && length < sizeof file && fclose(in) == 0);
    test_every_card_can_be_played();
    test_duels_with_scripted_cards();
    test_damaged_files();
    test_a_problem_names_its_reason();
    test_exclusive();
    test_arguments();
    catalog_close(catalog);
    return 0;
}
