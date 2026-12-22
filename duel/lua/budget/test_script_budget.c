#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "script_budget.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static BudgetOutcome run(const BudgetLimits *l, const char *text, int64_t *r, char *err, size_t size)
{
    return budget_run(l, text, strlen(text), "t", r, err, size);
}

static void test_defaults_are_valid_and_ranges_are_enforced(void)
{
    BudgetLimits d = budget_defaults(), l;
    CHECK(budget_limits_valid(&d) && !budget_limits_valid(NULL));
    l = d; l.instructions = 999u; CHECK(!budget_limits_valid(&l));
    l = d; l.instructions = 100000001u; CHECK(!budget_limits_valid(&l));
    l = d; l.memory_bytes = 1024u; CHECK(!budget_limits_valid(&l));
    l = d; l.memory_bytes = 257u * 1024u * 1024u; CHECK(!budget_limits_valid(&l));
    l = d; l.output_bytes = 8u; CHECK(!budget_limits_valid(&l));
    l = d; l.output_bytes = 5000u; CHECK(!budget_limits_valid(&l));
    l = d; l.instructions = 1000u; l.memory_bytes = 64u * 1024u; l.output_bytes = 16u; CHECK(budget_limits_valid(&l));
    PASS("limits_have_ranges_and_sensible_defaults");
}

static void test_a_script_within_budget(void)
{
    BudgetLimits d = budget_defaults();
    int64_t r = 0;
    char err[4096];
    CHECK(run(&d, "local n = 0 for i = 1, 1000 do n = n + i end return n", &r, err, sizeof err) == BUDGET_WITHIN && r == 500500);
    PASS("a_script_inside_its_limits_returns_its_value");
}

static void test_instruction_limit(void)
{
    BudgetLimits d = budget_defaults();
    int64_t r = 0;
    char err[4096];
    d.instructions = 20000u;
    CHECK(run(&d, "while true do end", &r, err, sizeof err) == BUDGET_INSTRUCTIONS);
    CHECK(run(&d, "for i = 1, 100000000 do end return 0", &r, err, sizeof err) == BUDGET_INSTRUCTIONS);
    PASS("an_endless_loop_is_an_instruction_budget_failure");
}

static void test_memory_limit(void)
{
    BudgetLimits d = budget_defaults();
    int64_t r = 0;
    char err[4096];
    d.memory_bytes = 256u * 1024u;
    CHECK(run(&d, "local t = {} for i = 1, 10000000 do t[i] = {i} end return #t", &r, err, sizeof err) == BUDGET_MEMORY);
    CHECK(run(&d, "return #string.rep('x', 100000000)", &r, err, sizeof err) == BUDGET_MEMORY);
    CHECK(run(&d, "local s = 'x' for i = 1, 40 do s = s .. s end return #s", &r, err, sizeof err) == BUDGET_MEMORY);
    PASS("a_script_that_eats_memory_stops_at_the_ceiling");
}

static void test_recursion_limit(void)
{
    BudgetLimits d = budget_defaults();
    int64_t r = 0;
    char err[4096];
    BudgetOutcome o = run(&d, "local function f(n) return 1 + f(n + 1) end return f(0)", &r, err, sizeof err);
    CHECK(o == BUDGET_RECURSION || o == BUDGET_MEMORY || o == BUDGET_INSTRUCTIONS);
    CHECK(o != BUDGET_SCRIPT_FAULT);
    o = run(&d, "local function f() return pcall(f) end return f()", &r, err, sizeof err);
    CHECK(o != BUDGET_WITHIN);
    PASS("runaway_recursion_is_a_budget_failure_not_a_crash");
}

static void test_output_is_cut_to_the_limit(void)
{
    BudgetLimits d = budget_defaults();
    int64_t r = 0;
    char err[4096];
    d.output_bytes = 32u;
    BudgetOutcome o = run(&d, "error(string.rep('E', 1000))", &r, err, sizeof err);
    CHECK(o == BUDGET_SCRIPT_FAULT && strlen(err) == 31u);
    d.output_bytes = 4096u;
    CHECK(run(&d, "error(string.rep('E', 10000))", &r, err, sizeof err) == BUDGET_SCRIPT_FAULT && strlen(err) == 4095u);
    PASS("error_text_never_exceeds_the_output_limit");
}

static void test_ordinary_faults_are_not_budget_failures(void)
{
    BudgetLimits d = budget_defaults();
    int64_t r = 0;
    char err[4096];
    CHECK(run(&d, "error('x')", &r, err, sizeof err) == BUDGET_SCRIPT_FAULT);
    CHECK(run(&d, "return 1.5", &r, err, sizeof err) == BUDGET_SCRIPT_FAULT);
    CHECK(run(&d, "return +", &r, err, sizeof err) == BUDGET_SCRIPT_FAULT);
    PASS("script_errors_and_bad_results_are_faults_not_budget_failures");
}

static void test_classify_and_code(void)
{
    CHECK(budget_classify(LUASB_OK, NULL) == BUDGET_WITHIN);
    CHECK(budget_classify(LUASB_BUDGET_EXCEEDED, NULL) == BUDGET_INSTRUCTIONS);
    CHECK(budget_classify(LUASB_OUT_OF_MEMORY, NULL) == BUDGET_MEMORY);
    CHECK(budget_classify(LUASB_INVALID_ARGUMENT, NULL) == BUDGET_INVALID);
    CHECK(budget_classify(LUASB_SCRIPT_ERROR, "x: stack overflow (message)") == BUDGET_RECURSION);
    CHECK(budget_classify(LUASB_SCRIPT_ERROR, "not enough memory") == BUDGET_MEMORY);
    CHECK(budget_classify(LUASB_SCRIPT_ERROR, "other") == BUDGET_SCRIPT_FAULT);
    CHECK(budget_classify(LUASB_SCRIPT_ERROR, NULL) == BUDGET_SCRIPT_FAULT);
    CHECK(budget_classify(LUASB_BAD_RESULT, NULL) == BUDGET_SCRIPT_FAULT);
    CHECK(budget_classify(LUASB_BINARY_CHUNK, NULL) == BUDGET_SCRIPT_FAULT);
    CHECK(strcmp(budget_code(BUDGET_INSTRUCTIONS), "SCRIPT_BUDGET") == 0 && strcmp(budget_code(BUDGET_MEMORY), "SCRIPT_BUDGET") == 0 &&
          strcmp(budget_code(BUDGET_RECURSION), "SCRIPT_BUDGET") == 0);
    CHECK(budget_code(BUDGET_WITHIN) == NULL && budget_code(BUDGET_SCRIPT_FAULT) == NULL && budget_code(BUDGET_INVALID) == NULL);
    PASS("classification_and_the_diagnostic_code_follow_the_table");
}

static void test_invalid_arguments(void)
{
    BudgetLimits d = budget_defaults(), bad = d;
    int64_t r = 0;
    char err[4096], small[8];
    CHECK(budget_run(NULL, "return 1", 8u, "t", &r, err, sizeof err) == BUDGET_INVALID);
    bad.instructions = 1u;
    CHECK(budget_run(&bad, "return 1", 8u, "t", &r, err, sizeof err) == BUDGET_INVALID);
    CHECK(budget_run(&d, NULL, 8u, "t", &r, err, sizeof err) == BUDGET_INVALID);
    CHECK(budget_run(&d, "return 1", 8u, NULL, &r, err, sizeof err) == BUDGET_INVALID);
    CHECK(budget_run(&d, "return 1", 8u, "t", NULL, err, sizeof err) == BUDGET_INVALID);
    CHECK(budget_run(&d, "return 1", 8u, "t", &r, NULL, 0u) == BUDGET_INVALID);
    CHECK(budget_run(&d, "return 1", 8u, "t", &r, small, sizeof small) == BUDGET_INVALID);
    PASS("bad_limits_and_arguments_are_invalid");
}

static void test_each_run_starts_fresh(void)
{
    BudgetLimits d = budget_defaults();
    int64_t r = 0;
    char err[4096];
    CHECK(run(&d, "leftover = 1 return 0", &r, err, sizeof err) == BUDGET_WITHIN);
    CHECK(run(&d, "return leftover == nil and 1 or 0", &r, err, sizeof err) == BUDGET_WITHIN && r == 1);
    d.memory_bytes = 64u * 1024u;
    CHECK(run(&d, "return 5", &r, err, sizeof err) == BUDGET_WITHIN && r == 5);
    PASS("every_run_gets_a_fresh_state_and_a_full_budget");
}

static void test_output_limit_preserves_recursion_status(void)
{
    const char *script = "local function f() return string.gsub('a', 'a', f) end return f()";
    BudgetLimits limits = budget_defaults();
    char error[256];
    int64_t result = 42;
    CHECK(run(&limits, script, &result, error, sizeof error) == BUDGET_RECURSION);
    limits.output_bytes = 16u;
    CHECK(run(&limits, script, &result, error, sizeof error) == BUDGET_RECURSION);
    CHECK(strlen(error) < limits.output_bytes && result == 42);
    PASS("recursion_status_is_independent_of_output_limit");
}

int main(void)
{
    test_defaults_are_valid_and_ranges_are_enforced();
    test_a_script_within_budget();
    test_instruction_limit();
    test_memory_limit();
    test_recursion_limit();
    test_output_limit_preserves_recursion_status();
    test_output_is_cut_to_the_limit();
    test_ordinary_faults_are_not_budget_failures();
    test_classify_and_code();
    test_invalid_arguments();
    test_each_run_starts_fresh();
    return 0;
}
