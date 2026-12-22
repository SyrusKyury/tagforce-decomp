#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_advance.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

/* A scripted rule: step n appends event (kind 1, value n) and draws one die; some steps ask for a decision, finish or fail. */
typedef struct Script {
    uint32_t next;          /* index of the step to run */
    uint32_t decision_at;   /* ask for a decision after this step (0 = never) */
    uint32_t fail_at;       /* fail this step after its draw and append (0 = never) */
    uint32_t finish_at;     /* finish at this step */
    uint32_t bad_id_at;     /* ask for decision id 0 at this step (0 = never) */
    uint32_t executions;    /* how many times the rule ran, rolled back or not */
} Script;

static StepResult rule(StepContext *ctx, RuleOutput *out)
{
    Script *sc = (Script *)ctx->user;
    uint32_t n = sc->next;
    uint32_t die = 0u;
    sc->executions += 1u;
    StepResult r = step_draw(ctx, 6u, &die);
    if (r != STEP_DONE) {
        return r;
    }
    if (journal_append(ctx->journal, 1u, 0u, n, die, NULL) != JOURNAL_OK) {
        return STEP_DRAW_REFUSED;
    }
    if (sc->fail_at == n) {
        return STEP_FAULT;
    }
    sc->next = n + 1u;
    out->next = RULE_CONTINUE;
    if (sc->finish_at == n) {
        out->next = RULE_FINISHED;
    } else if (sc->decision_at == n) {
        out->next = RULE_NEED_DECISION;
        out->decision.value = 7u;
        out->actor.value = 1u;
    } else if (sc->bad_id_at == n) {
        out->next = RULE_NEED_DECISION;
        out->decision.value = 0u;
    }
    return STEP_DONE;
}

static int same_events(const DuelCore *a, const DuelCore *b)
{
    if (journal_count(&a->journal) != journal_count(&b->journal) || a->journal.ids.last != b->journal.ids.last) {
        return 0;
    }
    for (uint32_t i = 0u; i < journal_count(&a->journal); i++) {
        JournalEvent x, y;
        CHECK(journal_get(&a->journal, i, &x) == JOURNAL_OK && journal_get(&b->journal, i, &y) == JOURNAL_OK);
        if (x.id.value != y.id.value || x.kind != y.kind || x.value[0] != y.value[0] || x.value[1] != y.value[1]) {
            return 0;
        }
    }
    return 1;
}

static DuelCore ca, cb;
static DuelRng ra, rb;

static void fresh(DuelCore *c, DuelRng *r, uint64_t seed)
{
    core_init(c);
    rng_init(r, seed);
}

static void test_yield_after_the_allowance(void)
{
    Script sc = {1u, 0u, 0u, 100u, 0u, 0u};
    AdvanceReport rep;
    fresh(&ca, &ra, 5u);
    CHECK(duel_advance(&ca, &ra, rule, &sc, 3u, &rep) == ADVANCE_YIELDED);
    CHECK(rep.steps == 3u && rep.fault == STEP_DONE && journal_count(&ca.journal) == 6u && !ca.pending.active);
    CHECK(ca.journal.open == false && sc.executions == 3u);
    CHECK(duel_advance(&ca, &ra, rule, &sc, 2u, &rep) == ADVANCE_YIELDED && rep.steps == 2u && journal_count(&ca.journal) == 10u);
    PASS("a_call_runs_at_most_max_steps_then_yields_in_a_committed_state");
}

static void test_chunking_does_not_change_the_result(void)
{
    Script s1 = {1u, 0u, 0u, 9u, 0u, 0u};
    Script s2 = s1;
    fresh(&ca, &ra, 11u);
    fresh(&cb, &rb, 11u);
    CHECK(duel_advance(&ca, &ra, rule, &s1, 1000u, NULL) == ADVANCE_FINISHED);
    AdvanceStatus st;
    int calls = 0;
    do {
        st = duel_advance(&cb, &rb, rule, &s2, 1u, NULL);
        calls++;
        CHECK(calls < 100);
    } while (st == ADVANCE_YIELDED);
    CHECK(st == ADVANCE_FINISHED && calls == 9);
    CHECK(journal_count(&ca.journal) == 18u && same_events(&ca, &cb));
    CHECK(memcmp(&ra, &rb, sizeof ra) == 0);
    PASS("advancing_in_chunks_of_one_gives_the_same_journal_and_generator_as_advancing_at_once");
}

static void test_stops_at_a_decision_and_resumes_after_submit(void)
{
    Script sc = {1u, 3u, 0u, 6u, 0u, 0u};
    AdvanceReport rep;
    fresh(&ca, &ra, 3u);
    CHECK(duel_advance(&ca, &ra, rule, &sc, 100u, &rep) == ADVANCE_DECISION_PENDING);
    CHECK(rep.steps == 3u && journal_count(&ca.journal) == 6u);
    CHECK(ca.pending.active && ca.pending.id.value == 7u && ca.pending.actor.value == 1u && ca.revision == 1u);
    CHECK(ca.pending.revision == 1u);
    uint32_t executions = sc.executions;
    CHECK(duel_advance(&ca, &ra, rule, &sc, 100u, &rep) == ADVANCE_DECISION_PENDING && rep.steps == 0u);
    CHECK(sc.executions == executions && journal_count(&ca.journal) == 6u);
    SubmittedDecision who = {{7u}, 1u, {1u}};
    Action act = {2u, {0u, 0u}};
    CHECK(duel_submit(&ca, &who, &act, NULL) == SUBMIT_OK && !ca.pending.active);
    CHECK(duel_advance(&ca, &ra, rule, &sc, 100u, &rep) == ADVANCE_FINISHED && rep.steps == 3u);
    CHECK(journal_count(&ca.journal) == 13u);
    PASS("an_open_decision_stops_the_advance_and_only_a_submit_resumes_it");
}

static void test_failed_step_leaves_no_trace(void)
{
    Script sc = {1u, 0u, 4u, 100u, 0u, 0u};
    AdvanceReport rep;
    fresh(&ca, &ra, 21u);
    CHECK(duel_advance(&ca, &ra, rule, &sc, 100u, &rep) == ADVANCE_FAULT);
    CHECK(rep.steps == 3u && rep.fault == STEP_FAULT && journal_count(&ca.journal) == 6u && !ca.journal.open && ca.journal.staged == 0u);
    DuelCore after_fault = ca;
    DuelRng rng_after = ra;
    Script clean = {4u, 0u, 0u, 100u, 0u, 0u};
    Script reference = {1u, 0u, 0u, 100u, 0u, 0u};
    fresh(&cb, &rb, 21u);
    CHECK(duel_advance(&cb, &rb, rule, &reference, 3u, NULL) == ADVANCE_YIELDED);
    CHECK(same_events(&ca, &cb) && memcmp(&ra, &rb, sizeof ra) == 0);       /* as if the failed step never ran */
    (void)after_fault;
    (void)rng_after;
    CHECK(duel_advance(&ca, &ra, rule, &clean, 1u, NULL) == ADVANCE_YIELDED);
    CHECK(duel_advance(&cb, &rb, rule, &reference, 1u, NULL) == ADVANCE_YIELDED && same_events(&ca, &cb));
    PASS("a_failed_step_is_rolled_back_with_its_draws_and_the_retry_matches_a_clean_run");
}

static void test_unusable_decision_request_rolls_the_step_back(void)
{
    Script sc = {1u, 0u, 0u, 100u, 2u, 0u};
    AdvanceReport rep;
    fresh(&ca, &ra, 8u);
    CHECK(duel_advance(&ca, &ra, rule, &sc, 100u, &rep) == ADVANCE_FAULT);
    CHECK(rep.fault == STEP_FAULT && rep.steps == 1u && journal_count(&ca.journal) == 2u && !ca.pending.active && ca.revision == 0u);
    fresh(&ca, &ra, 8u);
    ca.revision = UINT32_MAX;
    Script sc2 = {1u, 1u, 0u, 100u, 0u, 0u};
    CHECK(duel_advance(&ca, &ra, rule, &sc2, 100u, &rep) == ADVANCE_FAULT);
    CHECK(rep.steps == 0u && journal_count(&ca.journal) == 0u && !ca.pending.active && ca.revision == UINT32_MAX);
    PASS("a_decision_request_the_core_cannot_open_rolls_the_whole_step_back");
}

static void test_arguments(void)
{
    Script sc = {1u, 0u, 0u, 1u, 0u, 0u};
    AdvanceReport rep = {99u, STEP_FAULT};
    fresh(&ca, &ra, 1u);
    CHECK(duel_advance(NULL, &ra, rule, &sc, 1u, &rep) == ADVANCE_INVALID_ARGUMENT && rep.steps == 0u && rep.fault == STEP_DONE);
    CHECK(duel_advance(&ca, NULL, rule, &sc, 1u, NULL) == ADVANCE_INVALID_ARGUMENT);
    CHECK(duel_advance(&ca, &ra, NULL, &sc, 1u, NULL) == ADVANCE_INVALID_ARGUMENT);
    CHECK(duel_advance(&ca, &ra, rule, &sc, 0u, NULL) == ADVANCE_INVALID_ARGUMENT);
    CHECK(journal_count(&ca.journal) == 0u && sc.executions == 0u);
    PASS("arguments_are_checked_and_nothing_runs_on_a_bad_call");
}

static StepResult bad_next(StepContext *ctx, RuleOutput *out)
{
    (void)ctx;
    out->next = (RuleNext)99;
    return STEP_DONE;
}

static void test_unknown_rule_output_is_a_fault(void)
{
    fresh(&ca, &ra, 1u);
    AdvanceReport rep;
    CHECK(duel_advance(&ca, &ra, bad_next, NULL, 1u, &rep) == ADVANCE_FAULT && rep.fault == STEP_FAULT);
    PASS("an_unknown_rule_output_is_refused_and_rolled_back");
}

static void test_decision_needs_space_for_the_answer(void)
{
    /* The rule writes two events. The answer needs one additional slot. */
    for (uint32_t free_slots = 2u; free_slots <= 3u; free_slots++) {
        fresh(&ca, &ra, 3u);
        CHECK(journal_begin(&ca.journal) == JOURNAL_OK);
        uint32_t initial = JOURNAL_CAPACITY - free_slots;
        for (uint32_t i = 0u; i < initial; i++) {
            CHECK(journal_append(&ca.journal, 1u, 0u, i, 0u, NULL) == JOURNAL_OK);
        }
        CHECK(journal_commit(&ca.journal) == JOURNAL_OK);
        Script sc = {1u, 1u, 0u, 0u, 0u, 0u};
        AdvanceReport report;
        AdvanceStatus status = duel_advance(&ca, &ra, rule, &sc, 1u, &report);
        if (free_slots == 2u) {
            CHECK(status == ADVANCE_FAULT && report.steps == 0u);
            CHECK(!ca.pending.active && ca.revision == 0u && ra.cursor == 0u);
            CHECK(journal_count(&ca.journal) == initial && ca.journal.ids.last == initial && !ca.journal.open);
        } else {
            CHECK(status == ADVANCE_DECISION_PENDING);
            SubmittedDecision who = {{7u}, 1u, {1u}};
            Action action = {2u, {0u, 0u}};
            CHECK(duel_submit(&ca, &who, &action, NULL) == SUBMIT_OK);
            CHECK(journal_count(&ca.journal) == JOURNAL_CAPACITY && !ca.pending.active);
        }
    }
    PASS("a_decision_must_leave_room_for_its_answer");
}

int main(void)
{
    test_yield_after_the_allowance();
    test_chunking_does_not_change_the_result();
    test_decision_needs_space_for_the_answer();
    test_stops_at_a_decision_and_resumes_after_submit();
    test_failed_step_leaves_no_trace();
    test_unusable_decision_request_rolls_the_step_back();
    test_arguments();
    test_unknown_rule_output_is_a_fault();
    return 0;
}
