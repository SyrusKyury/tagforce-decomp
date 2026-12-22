#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_fault.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static Journal j;
static DuelRng rng;

/* A step that draws three times, adds an ordinary event, and returns what `user` says. */
static StepResult three_draws(StepContext *ctx)
{
    uint32_t v = 0;
    for (int i = 0; i < 3; i++) {
        StepResult r = step_draw(ctx, 6u, &v);
        if (r != STEP_DONE) {
            return r;
        }
    }
    if (journal_append(ctx->journal, 1u, 0u, 42u, 0u, NULL) != JOURNAL_OK) {
        return STEP_DRAW_REFUSED;
    }
    return ctx->user != NULL ? *(StepResult *)ctx->user : STEP_DONE;
}

/* The observable state of a journal: counts, flags, the id sequence and every committed event. Bytes of unused slots are not
 * state: a discarded append leaves its old bytes there, and nothing can read them. */
static int same_journal(const Journal *a, const Journal *b)
{
    if (a->committed != b->committed || a->staged != b->staged || a->open != b->open || a->ids.last != b->ids.last) {
        return 0;
    }
    return memcmp(a->events, b->events, sizeof a->events[0] * a->committed) == 0;
}

static void fresh(void)
{
    journal_init(&j);
    rng_init(&rng, 2026u);
}

static void test_a_good_step_commits_everything(void)
{
    fresh();
    CHECK(duel_step_run(&rng, &j, three_draws, NULL, 0u) == STEP_DONE);
    CHECK(journal_count(&j) == 4u && rng.cursor >= 3u && rngrec_count(&j) == 3u);
    PASS("a_step_that_finishes_commits_its_draws_and_events");
}

static void test_failure_after_the_first_draw_leaves_no_trace(void)
{
    fresh();
    uint32_t cursor0 = rng.cursor, last0 = j.ids.last;
    CHECK(duel_step_run(&rng, &j, three_draws, NULL, 1u) == STEP_FAULT_INJECTED);
    CHECK(journal_count(&j) == 0u && j.staged == 0u && !j.open && rng.cursor == cursor0 && j.ids.last == last0);
    PASS("a_fault_injected_after_the_first_draw_is_rolled_back_completely");
}

static void test_failure_at_every_point(void)
{
    for (uint32_t k = 1; k <= 3; k++) {
        fresh();
        journal_begin(&j);
        journal_append(&j, 7u, 0u, 1u, 1u, NULL);
        journal_commit(&j);
        Journal before = j;
        DuelRng rng_before = rng;
        CHECK(duel_step_run(&rng, &j, three_draws, NULL, k) == STEP_FAULT_INJECTED);
        CHECK(same_journal(&before, &j) && memcmp(&rng_before, &rng, sizeof rng) == 0);
    }
    PASS("a_fault_after_any_draw_restores_the_observable_journal_and_the_generator");
}

static void test_the_step_can_fail_by_itself(void)
{
    StepResult want = STEP_FAULT;
    fresh();
    CHECK(duel_step_run(&rng, &j, three_draws, &want, 0u) == STEP_FAULT);
    CHECK(journal_count(&j) == 0u && rng.cursor == 0u);
    PASS("a_rule_fault_after_the_draws_rolls_back_too");
}

static void test_retry_after_a_fault_gets_the_same_draws(void)
{
    DuelRng a;
    Journal ja;
    fresh();
    rng_init(&a, 2026u);
    journal_init(&ja);
    CHECK(duel_step_run(&rng, &j, three_draws, NULL, 2u) == STEP_FAULT_INJECTED);
    CHECK(duel_step_run(&rng, &j, three_draws, NULL, 0u) == STEP_DONE);
    CHECK(duel_step_run(&a, &ja, three_draws, NULL, 0u) == STEP_DONE);
    CHECK(journal_count(&j) == journal_count(&ja) && rng.cursor == a.cursor);
    for (uint32_t i = 0; i < journal_count(&j); i++) {
        JournalEvent x, y;
        journal_get(&j, i, &x);
        journal_get(&ja, i, &y);
        CHECK(x.id.value == y.id.value && x.value[0] == y.value[0] && x.value[1] == y.value[1]);
    }
    PASS("after_a_rolled_back_fault_the_retry_equals_a_run_that_never_failed");
}

static void test_refused_draws_roll_back(void)
{
    fresh();
    rng.cursor = UINT32_MAX - 1u;
    uint32_t c0 = rng.cursor;
    CHECK(duel_step_run(&rng, &j, three_draws, NULL, 0u) == STEP_DRAW_REFUSED);
    CHECK(rng.cursor == c0 && journal_count(&j) == 0u && !j.open);
    fresh();
    CHECK(step_draw(NULL, 6u, &(uint32_t){0}) == STEP_DRAW_REFUSED);
    PASS("a_draw_the_generator_refuses_aborts_the_step_cleanly");
}

static void test_arguments_and_open_transaction(void)
{
    fresh();
    CHECK(duel_step_run(NULL, &j, three_draws, NULL, 0u) == STEP_BAD_ARGUMENT);
    CHECK(duel_step_run(&rng, NULL, three_draws, NULL, 0u) == STEP_BAD_ARGUMENT);
    CHECK(duel_step_run(&rng, &j, NULL, NULL, 0u) == STEP_BAD_ARGUMENT);
    journal_begin(&j);
    CHECK(duel_step_run(&rng, &j, three_draws, NULL, 0u) == STEP_DRAW_REFUSED && j.open);
    PASS("bad_arguments_and_an_already_open_transaction_are_refused");
}

/* A faulty callback must not turn a failed draw into a successful commit. */
static StepResult ignore_draw_error(StepContext *ctx)
{
    uint32_t value = 0u;
    step_draw(ctx, 6u, &value);
    step_draw(ctx, 0u, &value);
    return STEP_DONE;
}

static void test_draw_errors_block_commit(void)
{
    fresh();
    CHECK(duel_step_run(&rng, &j, ignore_draw_error, NULL, 1u) == STEP_FAULT_INJECTED);
    CHECK(rng.cursor == 0u && journal_count(&j) == 0u && j.ids.last == 0u && !j.open);
    CHECK(duel_step_run(&rng, &j, ignore_draw_error, NULL, 0u) == STEP_DRAW_REFUSED);
    CHECK(rng.cursor == 0u && journal_count(&j) == 0u && j.ids.last == 0u && !j.open);
    CHECK(duel_step_run(&rng, &j, three_draws, NULL, 0u) == STEP_DONE);
    PASS("ignored_draw_errors_cannot_commit_partial_steps");
}

int main(void)
{
    test_draw_errors_block_commit();
    test_a_good_step_commits_everything();
    test_failure_after_the_first_draw_leaves_no_trace();
    test_failure_at_every_point();
    test_the_step_can_fail_by_itself();
    test_retry_after_a_fault_gets_the_same_draws();
    test_refused_draws_roll_back();
    test_arguments_and_open_transaction();
    return 0;
}
