#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lua_failure.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static const OpContext ctx = {0u, 2u, OPCAP_LIFE_POINTS};
static Journal journal;

static EffectScripts scripts(const char *cost, const char *resolve)
{
    EffectScripts s = {cost, cost == NULL ? 0u : strlen(cost), resolve, strlen(resolve)};
    return s;
}

static LuaSandbox *fresh(void)
{
    journal_init(&journal);
    LuaSandbox *sb = luasb_open(2u * 1024u * 1024u);
    CHECK(sb != NULL && ops_install(sb) == OPS_OK);
    return sb;
}

static int64_t counter(LuaSandbox *sb)
{
    int64_t r = -1;
    char err[80];
    CHECK(luasb_run(sb, "return runs or 0", 16u, "c", 10000u, &r, err, sizeof err) == LUASB_OK);
    return r;
}

static void test_cost_then_resolve_both_commit(void)
{
    LuaSandbox *sb = fresh();
    int32_t lp[2] = {8000, 8000};
    EffectReport rep;
    EffectScripts s = scripts("ctx:lose_lp(ctx.controller, 500)", "ctx:gain_lp(1, 300) ctx:lose_lp(1, 100)");
    CHECK(effect_run(sb, &ctx, &s, &journal, lp, 100000u, &rep) == EFFECT_RESOLVED);
    CHECK(lp[0] == 7500 && lp[1] == 8200 && rep.cost_events == 1u && rep.resolve_events == 2u && journal_count(&journal) == 3u);
    CHECK(rep.phase_status == OPS_OK && !journal.open);
    luasb_close(sb);
    PASS("a_paid_cost_and_a_valid_resolution_both_commit");
}

static void test_resolve_script_error_keeps_the_paid_cost(void)
{
    LuaSandbox *sb = fresh();
    int32_t lp[2] = {8000, 8000};
    EffectReport rep;
    EffectScripts s = scripts("ctx:lose_lp(0, 500)", "runs = (runs or 0) + 1 ctx:gain_lp(1, 300) error('resolve failed')");
    CHECK(effect_run(sb, &ctx, &s, &journal, lp, 100000u, &rep) == EFFECT_RESOLVE_FAILED);
    CHECK(rep.phase_status == OPS_SCRIPT_FAILED && rep.script_status == LUASB_SCRIPT_ERROR && strstr(rep.error, "resolve failed") != NULL);
    CHECK(lp[0] == 7500 && lp[1] == 8000);           /* cost paid, the proposed gain discarded */
    CHECK(rep.cost_events == 1u && rep.resolve_events == 0u && journal_count(&journal) == 1u && !journal.open);
    CHECK(counter(sb) == 1);                          /* the resolve ran once, never retried */
    luasb_close(sb);
    PASS("a_resolve_script_error_discards_its_operations_and_the_cost_stays_paid");
}

static void test_resolve_that_cannot_be_applied_keeps_the_paid_cost(void)
{
    LuaSandbox *sb = fresh();
    int32_t lp[2] = {OPS_LP_MAX - 10, 8000};
    EffectReport rep;
    EffectScripts s = scripts("ctx:lose_lp(1, 100)", "ctx:gain_lp(1, 5) ctx:gain_lp(0, 50)");   /* the second gain overflows */
    CHECK(effect_run(sb, &ctx, &s, &journal, lp, 100000u, &rep) == EFFECT_RESOLVE_FAILED);
    CHECK(rep.phase_status == OPS_INVALID_ARGUMENT && rep.script_status == LUASB_OK);
    CHECK(lp[0] == OPS_LP_MAX - 10 && lp[1] == 7900 && journal_count(&journal) == 1u);
    luasb_close(sb);
    PASS("a_resolution_the_life_points_cannot_take_applies_nothing_and_keeps_the_cost");
}

static void test_budget_exhaustion_in_resolve(void)
{
    LuaSandbox *sb = fresh();
    int32_t lp[2] = {8000, 8000};
    EffectReport rep;
    EffectScripts s = scripts("ctx:lose_lp(0, 1)", "ctx:gain_lp(0, 1) while true do end");
    CHECK(effect_run(sb, &ctx, &s, &journal, lp, 50000u, &rep) == EFFECT_RESOLVE_FAILED && rep.script_status == LUASB_BUDGET_EXCEEDED);
    CHECK(lp[0] == 7999 && journal_count(&journal) == 1u);
    luasb_close(sb);
    PASS("a_resolve_that_runs_out_of_budget_leaves_only_the_cost");
}

static void test_a_failed_cost_changes_nothing_and_resolve_never_runs(void)
{
    LuaSandbox *sb = fresh();
    int32_t lp[2] = {400, 8000};
    EffectReport rep;
    EffectScripts pay_too_much = scripts("ctx:lose_lp(0, 500)", "runs = 1");
    CHECK(effect_run(sb, &ctx, &pay_too_much, &journal, lp, 100000u, &rep) == EFFECT_COST_FAILED);
    CHECK(lp[0] == 400 && journal_count(&journal) == 0u && counter(sb) == 0);
    EffectScripts sum_too_much = scripts("ctx:lose_lp(0, 300) ctx:lose_lp(0, 300)", "runs = 1");
    CHECK(effect_run(sb, &ctx, &sum_too_much, &journal, lp, 100000u, &rep) == EFFECT_COST_FAILED && lp[0] == 400 && counter(sb) == 0);
    EffectScripts gain_as_cost = scripts("ctx:gain_lp(0, 100)", "runs = 1");
    CHECK(effect_run(sb, &ctx, &gain_as_cost, &journal, lp, 100000u, &rep) == EFFECT_COST_FAILED && lp[0] == 400 && counter(sb) == 0);
    EffectScripts erroring = scripts("ctx:lose_lp(0, 10) error('x')", "runs = 1");
    CHECK(effect_run(sb, &ctx, &erroring, &journal, lp, 100000u, &rep) == EFFECT_COST_FAILED && rep.script_status == LUASB_SCRIPT_ERROR);
    CHECK(lp[0] == 400 && journal_count(&journal) == 0u && counter(sb) == 0 && rep.cost_events == 0u);
    luasb_close(sb);
    PASS("an_unpayable_or_failed_cost_changes_nothing_and_the_resolution_never_runs");
}

static void test_a_cost_free_effect_and_a_journal_that_is_full(void)
{
    LuaSandbox *sb = fresh();
    int32_t lp[2] = {1000, 1000};
    EffectReport rep;
    EffectScripts s = scripts(NULL, "ctx:gain_lp(0, 10)");
    CHECK(effect_run(sb, &ctx, &s, &journal, lp, 100000u, &rep) == EFFECT_RESOLVED && lp[0] == 1010 && rep.cost_events == 0u);
    for (uint32_t i = journal_count(&journal); i < JOURNAL_CAPACITY; i++) {
        CHECK(journal_begin(&journal) == JOURNAL_OK && journal_append(&journal, 9u, 0u, 0u, 0u, NULL) == JOURNAL_OK && journal_commit(&journal) == JOURNAL_OK);
    }
    CHECK(effect_run(sb, &ctx, &s, &journal, lp, 100000u, &rep) == EFFECT_RESOLVE_FAILED && rep.phase_status == OPS_JOURNAL_ERROR && lp[0] == 1010);
    EffectScripts pay = scripts("ctx:lose_lp(0, 10)", "ctx:gain_lp(0, 10)");
    CHECK(effect_run(sb, &ctx, &pay, &journal, lp, 100000u, &rep) == EFFECT_COST_FAILED && rep.phase_status == OPS_JOURNAL_ERROR && lp[0] == 1010);
    luasb_close(sb);
    PASS("an_effect_without_cost_runs_and_a_full_journal_fails_the_phase_that_needs_it");
}

static void test_arguments(void)
{
    LuaSandbox *sb = fresh();
    int32_t lp[2] = {1, 1};
    EffectReport rep;
    EffectScripts ok = scripts(NULL, "x = 1");
    EffectScripts no_resolve = {NULL, 0u, NULL, 0u};
    EffectScripts bad_cost = {NULL, 5u, "x = 1", 5u};
    CHECK(effect_run(NULL, &ctx, &ok, &journal, lp, 1000u, &rep) == EFFECT_INVALID_ARGUMENT);
    CHECK(effect_run(sb, NULL, &ok, &journal, lp, 1000u, &rep) == EFFECT_INVALID_ARGUMENT);
    CHECK(effect_run(sb, &ctx, NULL, &journal, lp, 1000u, &rep) == EFFECT_INVALID_ARGUMENT);
    CHECK(effect_run(sb, &ctx, &no_resolve, &journal, lp, 1000u, &rep) == EFFECT_INVALID_ARGUMENT);
    CHECK(effect_run(sb, &ctx, &bad_cost, &journal, lp, 1000u, &rep) == EFFECT_INVALID_ARGUMENT);
    CHECK(effect_run(sb, &ctx, &ok, NULL, lp, 1000u, &rep) == EFFECT_INVALID_ARGUMENT);
    CHECK(effect_run(sb, &ctx, &ok, &journal, NULL, 1000u, &rep) == EFFECT_INVALID_ARGUMENT);
    CHECK(journal_begin(&journal) == JOURNAL_OK);
    CHECK(effect_run(sb, &ctx, &ok, &journal, lp, 1000u, &rep) == EFFECT_INVALID_ARGUMENT);      /* a transaction is already open */
    CHECK(journal_discard(&journal) == JOURNAL_OK);
    CHECK(effect_run(sb, &ctx, &ok, &journal, lp, 1000u, NULL) == EFFECT_RESOLVED);
    luasb_close(sb);
    PASS("arguments_are_checked_and_an_open_transaction_is_refused");
}

int main(void)
{
    test_cost_then_resolve_both_commit();
    test_resolve_script_error_keeps_the_paid_cost();
    test_resolve_that_cannot_be_applied_keeps_the_paid_cost();
    test_budget_exhaustion_in_resolve();
    test_a_failed_cost_changes_nothing_and_resolve_never_runs();
    test_a_cost_free_effect_and_a_journal_that_is_full();
    test_arguments();
    return 0;
}
