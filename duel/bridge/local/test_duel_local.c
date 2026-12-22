#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../core/board/duel_board_cp.h"
#include "duel_local.h"

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                                  \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static LocalDuel duel;
static DuelSessionState restored, scratch;
static uint8_t saved[BOARD_CP_MAX], again[BOARD_CP_MAX];

static LocalConfig cfg(uint8_t seats, uint64_t seed) {
    LocalConfig c;
    memset(&c, 0, sizeof c);
    c.seat_count = seats;
    c.seed = seed;
    c.max_turns = 80u;
    for (uint32_t seat = 0u; seat < TEAMS_MAX_PLAYERS; seat++) {
        c.ai_seed[seat] = seed * 11u + seat;
    }
    return c;
}

static void test_card_values(void) {
    CardFacts facts;
    CHECK(local_card_atk(1u) == 600 && local_card_def(1u) == 2400 && local_card_atk(10u) == 2400 &&
          local_card_def(10u) == 600);
    CHECK(local_deck_card(0u) == 1u && local_deck_card(15u) == 16u && local_deck_card(16u) == 1u);
    CHECK(LOCAL_CATALOG.facts(NULL, (DefinitionId){10u}, &facts) == 0 && facts.level == 4u &&
          facts.atk == 2400 && facts.def == 600);
    CHECK(LOCAL_CATALOG.facts(NULL, (DefinitionId){0u}, &facts) != 0 &&
          LOCAL_CATALOG.facts(NULL, (DefinitionId){17u}, &facts) != 0);
    for (uint32_t d = 1u; d <= 16u; d++) {
        CHECK(LOCAL_CATALOG.facts(NULL, (DefinitionId){d}, &facts) == 0 &&
              facts.is_monster == (d <= 10u) && board_card_valid(&facts));
        CHECK((facts.effect_count != 0u) == (d <= 2u || d > 10u));
    }
    PASS("the_synthetic_catalog_follows_its_formula_and_refuses_other_cards");
}

static void test_many_duels(void) {
    uint32_t reasons[BOARD_TURN_LIMIT + 1u] = {0u};
    uint32_t defended = 0u;
    uint32_t ended[JOURNAL_LINK_NO_TARGET + 1u] = {0u};
    uint32_t sets = 0u;
    uint32_t hidden = 0u;
    for (uint8_t seats = 2u; seats <= 4u; seats = (uint8_t)(seats + 2u)) {
        for (uint64_t seed = 1u; seed <= 40u; seed++) {
            LocalConfig c = cfg(seats, seed);
            LocalResult r;
            size_t n = 0u, m = 0u;
            c.first_ai_only = seed > 38u ? 1u : 0u;
            CHECK(local_play(&duel, &c, &r) == LOCAL_OK && board_invariant_holds(&duel.session));
            CHECK(r.foreign_hand_choices == 0u && r.role_errors == 0u &&
                  (seats == 4u || r.partner_attacks == 0u));
            for (uint32_t i = 0u; i < duel.session.core.journal.committed; i++) {
                uint16_t kind = duel.session.core.journal.events[i].kind;
                CHECK(journal_trace_kind(kind) != NULL); /* only registered codes */
                defended += kind == JOURNAL_KIND_FLIPPED ? 1u : 0u;
                sets += kind == JOURNAL_KIND_SET ? 1u : 0u;
                if (kind == JOURNAL_KIND_RESOLVED) {
                    ended[duel.session.core.journal.events[i].value[1]]++;
                }
            }
            CHECK(r.reason != BOARD_RUNNING && r.reason <= BOARD_TURN_LIMIT);
            reasons[r.reason]++;
            hidden += r.hidden_set_cards;
            restored.catalog = LOCAL_CATALOG;
            CHECK(board_cp_write(&duel.session, saved, sizeof saved, &n) == BOARD_CP_OK);
            CHECK(board_cp_restore(&restored, &scratch, saved, n) == BOARD_CP_OK);
            CHECK(board_cp_write(&restored, again, sizeof again, &m) == BOARD_CP_OK && n == m &&
                  memcmp(saved, again, n) == 0);
        }
    }
    CHECK(reasons[BOARD_WON_BY_LIFE_POINTS] > 0u && defended > 0u && sets > 0u && hidden > 0u);
    CHECK(ended[JOURNAL_LINK_DONE] > 0u && ended[JOURNAL_LINK_NEGATED] > 0u);
    PASS("solo_and_tag_duels_finish_with_registered_events_and_can_be_saved");
}

static void test_arguments(void) {
    LocalConfig c = cfg(2u, 1u);
    LocalResult r;
    CHECK(local_play(NULL, &c, &r) == LOCAL_INVALID_ARGUMENT &&
          local_play(&duel, NULL, &r) == LOCAL_INVALID_ARGUMENT);
    c.seat_count = 3u;
    CHECK(local_play(&duel, &c, &r) == LOCAL_INVALID_ARGUMENT);
    c = cfg(2u, 1u);
    c.max_turns = LOCAL_MAX_TURNS_LIMIT + 1u;
    CHECK(local_play(&duel, &c, &r) == LOCAL_INVALID_ARGUMENT);
    PASS("bad_configurations_are_refused");
}

static void test_a_given_deck_is_played(void) {
    uint32_t deck[LOCAL_DECK_SIZE];
    for (uint32_t i = 0u; i < LOCAL_DECK_SIZE; i++) {
        deck[i] = 5u; /* ten copies of nothing else: every card is the monster of definition 5 */
    }
    LocalConfig c = cfg(2u, 3u);
    LocalResult plain;
    LocalResult mine;
    CHECK(local_play(&duel, &c, &plain) == LOCAL_OK);
    c.catalog = &LOCAL_CATALOG;
    c.deck = deck;
    CHECK(local_play(&duel, &c, &mine) == LOCAL_OK);
    CHECK(mine.digest != plain.digest && mine.legal_digest != plain.legal_digest);
    LocalResult repeat;
    CHECK(local_play(&duel, &c, &repeat) == LOCAL_OK && repeat.digest == mine.digest);
    c.catalog = NULL; /* a deck without a catalog is refused */
    CHECK(local_play(&duel, &c, &repeat) == LOCAL_INVALID_ARGUMENT);
    PASS("a_given_deck_and_catalog_are_played_and_a_deck_alone_is_refused");
}

int main(void) {
    test_card_values();
    test_many_duels();
    test_arguments();
    test_a_given_deck_is_played();
    return 0;
}
