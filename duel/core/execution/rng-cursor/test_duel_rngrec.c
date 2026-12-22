#include <stdio.h>
#include <stdlib.h>

#include "duel_rngrec.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static Journal j;

static void play(uint64_t seed, const uint32_t *bounds, size_t n, uint32_t *values)
{
    DuelRng rng;
    rng_init(&rng, seed);
    journal_init(&j);
    journal_begin(&j);
    for (size_t i = 0; i < n; i++) {
        CHECK(rngrec_draw_below(&rng, &j, bounds[i], &values[i]) == RNGREC_OK);
    }
    journal_commit(&j);
}

static void test_draw_is_recorded(void)
{
    uint32_t b[3] = {6u, 40u, 2u}, v[3];
    play(2024u, b, 3u, v);
    CHECK(rngrec_count(&j) == 3u && journal_count(&j) == 3u);
    JournalEvent e;
    CHECK(journal_get(&j, 0u, &e) == JOURNAL_OK && e.kind == RNGREC_KIND && e.value[1] == v[0] && e.value[0] >= 1u);
    JournalEvent e2;
    CHECK(journal_get(&j, 2u, &e2) == JOURNAL_OK && e2.value[0] > e.value[0] && e2.value[1] == v[2]);
    for (int i = 0; i < 3; i++) {
        CHECK(v[i] < b[i]);
    }
    PASS("each_draw_stages_one_event_with_cursor_after_and_value");
}

static void test_replay_matches(void)
{
    uint32_t b[5] = {6u, 40u, 2u, 0x80000001u, 1u}, v[5], bad = 99u;
    play(7u, b, 5u, v);
    CHECK(rngrec_replay(7u, &j, b, 5u, &bad) == RNGREC_OK);
    PASS("replay_of_the_same_seed_and_bounds_is_exact");
}

static void test_replay_detects_differences(void)
{
    uint32_t b[4] = {6u, 40u, 2u, 9u}, v[4], bad = 99u;
    play(7u, b, 4u, v);
    CHECK(rngrec_replay(8u, &j, b, 4u, &bad) != RNGREC_OK);
    uint32_t b2[4] = {6u, 40u, 3u, 9u};
    CHECK(rngrec_replay(7u, &j, b2, 4u, &bad) == RNGREC_VALUE_MISMATCH || rngrec_replay(7u, &j, b2, 4u, &bad) == RNGREC_CURSOR_MISMATCH);
    CHECK(bad >= 2u);
    j.events[1].value[1] ^= 1u;
    CHECK(rngrec_replay(7u, &j, b, 4u, &bad) == RNGREC_VALUE_MISMATCH && bad == 1u);
    j.events[1].value[1] ^= 1u;
    j.events[3].value[0] += 1u;
    CHECK(rngrec_replay(7u, &j, b, 4u, &bad) == RNGREC_CURSOR_MISMATCH && bad == 3u);
    PASS("replay_names_the_first_differing_draw");
}

static void test_bound_count_must_match(void)
{
    uint32_t b[3] = {6u, 40u, 2u}, v[3], bad = 99u;
    play(5u, b, 3u, v);
    CHECK(rngrec_replay(5u, &j, b, 2u, &bad) == RNGREC_BOUND_COUNT && bad == 2u);
    uint32_t more[4] = {6u, 40u, 2u, 7u};
    CHECK(rngrec_replay(5u, &j, more, 4u, &bad) == RNGREC_BOUND_COUNT && bad == 3u);
    uint32_t zero[3] = {6u, 0u, 2u};
    CHECK(rngrec_replay(5u, &j, zero, 3u, &bad) == RNGREC_RNG_ERROR && bad == 1u);
    CHECK(rngrec_replay(5u, &j, NULL, 3u, &bad) == RNGREC_INVALID_ARGUMENT);
    PASS("a_different_number_of_bounds_is_reported");
}

static void test_other_events_are_ignored_by_replay(void)
{
    DuelRng rng;
    uint32_t v = 0, bound = 6u, bad = 0;
    rng_init(&rng, 11u);
    journal_init(&j);
    journal_begin(&j);
    journal_append(&j, 1u, 0u, 5u, 5u, NULL);
    CHECK(rngrec_draw_below(&rng, &j, bound, &v) == RNGREC_OK);
    journal_append(&j, 0u, 1u, 9u, 9u, NULL);
    journal_commit(&j);
    CHECK(rngrec_count(&j) == 1u && journal_count(&j) == 3u);
    CHECK(rngrec_replay(11u, &j, &bound, 1u, &bad) == RNGREC_OK);
    PASS("only_rng_events_take_part_in_replay");
}

static void test_failed_draw_leaves_generator_unchanged(void)
{
    DuelRng rng;
    uint32_t v = 55u;
    rng_init(&rng, 3u);
    journal_init(&j);
    CHECK(rngrec_draw_below(&rng, &j, 6u, &v) == RNGREC_JOURNAL_ERROR && rng.cursor == 0u && v == 55u);
    journal_begin(&j);
    for (uint32_t i = 0; i < JOURNAL_CAPACITY; i++) {
        journal_append(&j, 9u, 0u, 0u, 0u, NULL);
    }
    CHECK(rngrec_draw_below(&rng, &j, 6u, &v) == RNGREC_JOURNAL_ERROR && rng.cursor == 0u);
    journal_discard(&j);
    journal_begin(&j);
    rng.cursor = UINT32_MAX;
    CHECK(rngrec_draw_below(&rng, &j, 6u, &v) == RNGREC_RNG_ERROR && rng.cursor == UINT32_MAX && j.staged == 0u);
    PASS("a_draw_that_cannot_be_recorded_does_not_move_the_cursor");
}

static void test_arguments(void)
{
    DuelRng rng;
    uint32_t v = 0;
    rng_init(&rng, 1u);
    journal_init(&j);
    journal_begin(&j);
    CHECK(rngrec_draw_below(NULL, &j, 6u, &v) == RNGREC_INVALID_ARGUMENT);
    CHECK(rngrec_draw_below(&rng, NULL, 6u, &v) == RNGREC_INVALID_ARGUMENT);
    CHECK(rngrec_draw_below(&rng, &j, 6u, NULL) == RNGREC_INVALID_ARGUMENT);
    CHECK(rngrec_draw_below(&rng, &j, 0u, &v) == RNGREC_INVALID_ARGUMENT);
    CHECK(rngrec_count(NULL) == 0u);
    CHECK(rngrec_replay(1u, NULL, NULL, 0u, NULL) == RNGREC_INVALID_ARGUMENT);
    PASS("null_and_zero_bound_are_invalid");
}

static void test_discard_rolls_back_numbers_not_the_generator(void)
{
    /* The journal discards its staged draws; the caller seeks the generator back to the cursor it saved at begin. */
    DuelRng rng;
    uint32_t v1 = 0, v2 = 0;
    rng_init(&rng, 77u);
    journal_init(&j);
    journal_begin(&j);
    uint32_t saved = rng.cursor;
    CHECK(rngrec_draw_below(&rng, &j, 100u, &v1) == RNGREC_OK);
    journal_discard(&j);
    CHECK(rng_seek(&rng, saved) == RNG_OK);
    journal_begin(&j);
    CHECK(rngrec_draw_below(&rng, &j, 100u, &v2) == RNGREC_OK && v1 == v2);
    journal_commit(&j);
    CHECK(rngrec_count(&j) == 1u);
    PASS("a_discarded_draw_is_redrawn_identically_after_seeking_back");
}

int main(void)
{
    test_draw_is_recorded();
    test_replay_matches();
    test_replay_detects_differences();
    test_bound_count_must_match();
    test_other_events_are_ignored_by_replay();
    test_failed_draw_leaves_generator_unchanged();
    test_arguments();
    test_discard_rolls_back_numbers_not_the_generator();
    return 0;
}
