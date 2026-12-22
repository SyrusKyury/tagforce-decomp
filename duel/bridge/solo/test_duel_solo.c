#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_solo.h"

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                                  \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static SoloDuel da;
static SoloDuel db;
static SoloResult ra;
static SoloResult rb;

static SoloConfig cfg(uint64_t seed) {
    SoloConfig c;
    memset(&c, 0, sizeof c);
    c.seed = seed;
    c.ai_seed[0] = seed * 3u + 1u;
    c.ai_seed[1] = seed * 5u + 7u;
    c.max_turns = 60u;
    return c;
}

static int same_journal(const SoloDuel *a, const SoloDuel *b) {
    uint32_t i;
    if (a->session.core.journal.committed != b->session.core.journal.committed) {
        return 0;
    }
    for (i = 0u; i < a->session.core.journal.committed; i++) {
        const JournalEvent *x = &a->session.core.journal.events[i];
        const JournalEvent *y = &b->session.core.journal.events[i];
        if (x->id.value != y->id.value || x->kind != y->kind || x->actor != y->actor ||
            x->value[0] != y->value[0] || x->value[1] != y->value[1]) {
            return 0;
        }
    }
    return 1;
}

static uint32_t count_kind(const SoloDuel *d, uint16_t kind) {
    uint32_t i;
    uint32_t n = 0u;
    for (i = 0u; i < d->session.core.journal.committed; i++) {
        n += (d->session.core.journal.events[i].kind == kind) ? 1u : 0u;
    }
    return n;
}

static void test_the_same_seed_replays_to_the_same_events_legal_actions_cursor_and_result(void) {
    uint64_t seed;
    for (seed = 1u; seed <= 8u; seed++) {
        SoloConfig c = cfg(seed);
        CHECK(solo_play(&da, &c, &ra) == LOCAL_OK);
        CHECK(solo_play(&db, &c, &rb) == LOCAL_OK);
        CHECK(ra.digest == rb.digest && ra.legal_digest == rb.legal_digest &&
              ra.rng_cursor == rb.rng_cursor);
        CHECK(ra.winner == rb.winner && ra.reason == rb.reason && ra.turns == rb.turns &&
              ra.decisions == rb.decisions);
        CHECK(ra.lp[0] == rb.lp[0] && ra.lp[1] == rb.lp[1] && same_journal(&da, &db));
    }
    PASS("the_same_seed_replays_to_the_same_events_legal_actions_cursor_and_result");
}

static void test_a_duel_runs_to_a_result_with_draws_summons_battles_and_damage(void) {
    SoloConfig c = cfg(3u);
    CHECK(solo_play(&da, &c, &ra) == LOCAL_OK);
    CHECK(ra.winner <= 2u && ra.reason >= BOARD_WON_BY_LIFE_POINTS &&
          ra.reason <= BOARD_TURN_LIMIT);
    CHECK(ra.turns >= 2u && ra.decisions >= 4u && ra.events == da.session.core.journal.committed);
    CHECK(count_kind(&da, JOURNAL_KIND_DRAW) >= 2u * LOCAL_HAND_SIZE);
    CHECK(count_kind(&da, JOURNAL_KIND_SUMMON) >= 2u);
    CHECK(count_kind(&da, JOURNAL_KIND_ATTACK) >= 1u);
    CHECK(count_kind(&da, JOURNAL_KIND_FINISHED) == 1u &&
          da.session.core.journal.events[da.session.core.journal.committed - 1u].kind ==
              JOURNAL_KIND_FINISHED);
    CHECK(board_invariant_holds(&da.session));
    PASS("a_duel_runs_to_a_result_with_draws_summons_battles_and_damage");
}

static void test_different_seeds_give_different_duels_and_some_end_on_life_points(void) {
    uint64_t seed;
    uint32_t lp_wins = 0u;
    uint32_t distinct = 0u;
    uint32_t last = 0u;
    for (seed = 1u; seed <= 30u; seed++) {
        SoloConfig c = cfg(seed);
        CHECK(solo_play(&da, &c, &ra) == LOCAL_OK);
        lp_wins += (ra.reason == BOARD_WON_BY_LIFE_POINTS) ? 1u : 0u;
        distinct += (ra.digest != last) ? 1u : 0u;
        last = ra.digest;
        if (ra.reason == BOARD_WON_BY_LIFE_POINTS) {
            CHECK((ra.winner == 0u && ra.lp[1] == 0) || (ra.winner == 1u && ra.lp[0] == 0));
        }
        CHECK(ra.lp[0] >= 0 && ra.lp[1] >= 0 && ra.lp[0] <= LOCAL_START_LP &&
              ra.lp[1] <= LOCAL_START_LP);
    }
    CHECK(distinct >= 25u);
    CHECK(lp_wins >= 1u);
    PASS("different_seeds_give_different_duels_and_some_end_on_life_points");
}

static void test_the_ai_never_touches_the_duel_generator(void) {
    SoloConfig c = cfg(11u);
    SoloConfig d = cfg(11u);
    d.ai_seed[0] = 999u;
    d.ai_seed[1] = 12345u;
    CHECK(solo_play(&da, &c, &ra) == LOCAL_OK);
    CHECK(solo_play(&db, &d, &rb) == LOCAL_OK);
    /* the shuffle is the only duel draw: 19 swaps per deck, whatever the AIs chose */
    CHECK(ra.rng_cursor == 2u * (LOCAL_DECK_SIZE - 1u) && rb.rng_cursor == ra.rng_cursor);
    CHECK(rngrec_count(&da.session.core.journal) == ra.rng_cursor);
    PASS("the_ai_never_touches_the_duel_generator");
}

static void test_the_first_action_ai_is_fully_deterministic_without_any_ai_seed(void) {
    SoloConfig c = cfg(5u);
    SoloConfig d = cfg(5u);
    c.first_ai_only = 1u;
    d.first_ai_only = 1u;
    d.ai_seed[0] = 77u;
    CHECK(solo_play(&da, &c, &ra) == LOCAL_OK && solo_play(&db, &d, &rb) == LOCAL_OK);
    CHECK(ra.digest == rb.digest && ra.legal_digest == rb.legal_digest);
    PASS("the_first_action_ai_is_fully_deterministic_without_any_ai_seed");
}

static void test_the_turn_limit_ends_a_slow_duel_by_life_points(void) {
    SoloConfig c = cfg(2u);
    c.max_turns = 3u;
    CHECK(solo_play(&da, &c, &ra) == LOCAL_OK);
    CHECK(ra.reason == BOARD_TURN_LIMIT && ra.turns >= 3u);
    CHECK((ra.winner == 0u && ra.lp[0] > ra.lp[1]) || (ra.winner == 1u && ra.lp[1] > ra.lp[0]) ||
          (ra.winner == 2u && ra.lp[0] == ra.lp[1]));
    PASS("the_turn_limit_ends_a_slow_duel_by_life_points");
}

static void test_a_card_never_stands_in_two_places_and_the_journal_ids_run_in_order(void) {
    SoloConfig c = cfg(9u);
    uint32_t i;
    uint32_t total = 0u;
    uint32_t p;
    uint32_t k;
    CHECK(solo_play(&da, &c, &ra) == LOCAL_OK);
    for (i = 0u; i < da.session.core.journal.committed; i++) {
        CHECK(da.session.core.journal.events[i].id.value == i + 1u);
    }
    for (p = 0u; p < 2u; p++) {
        for (k = 0u; k < ZONE_KIND_COUNT; k++) {
            ZoneId z;
            z.player = (uint8_t)p;
            z.kind = (uint8_t)k;
            total += zones_count(&da.session.board.zones, z);
        }
    }
    CHECK(total == 2u * LOCAL_DECK_SIZE);
    PASS("a_card_never_stands_in_two_places_and_the_journal_ids_run_in_order");
}

static void test_bad_arguments_are_refused(void) {
    SoloConfig c = cfg(1u);
    CHECK(solo_play(NULL, &c, &ra) == LOCAL_INVALID_ARGUMENT);
    CHECK(solo_play(&da, NULL, &ra) == LOCAL_INVALID_ARGUMENT);
    CHECK(solo_play(&da, &c, NULL) == LOCAL_INVALID_ARGUMENT);
    c.max_turns = 0u;
    CHECK(solo_play(&da, &c, &ra) == LOCAL_INVALID_ARGUMENT);
    c.max_turns = LOCAL_MAX_TURNS_LIMIT + 1u;
    CHECK(solo_play(&da, &c, &ra) == LOCAL_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused");
}

int main(void) {
    test_the_same_seed_replays_to_the_same_events_legal_actions_cursor_and_result();
    test_a_duel_runs_to_a_result_with_draws_summons_battles_and_damage();
    test_different_seeds_give_different_duels_and_some_end_on_life_points();
    test_the_ai_never_touches_the_duel_generator();
    test_the_first_action_ai_is_fully_deterministic_without_any_ai_seed();
    test_the_turn_limit_ends_a_slow_duel_by_life_points();
    test_a_card_never_stands_in_two_places_and_the_journal_ids_run_in_order();
    test_bad_arguments_are_refused();
    return 0;
}
