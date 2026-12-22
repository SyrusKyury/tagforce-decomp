#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_lua.h"
#include "lua.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define MB (1024u * 1024u)
#define RUN(sb, text, budget, res, err) luasb_run((sb), (text), strlen(text), "test", (budget), (res), (err), sizeof(err))

static void test_trivial_script(void)
{
    LuaSandbox *sb = luasb_open(4u * MB);
    int64_t r = 0;
    char err[128];
    CHECK(sb != NULL);
    CHECK(RUN(sb, "return 6 * 7", 100000u, &r, err) == LUASB_OK && r == 42);
    CHECK(RUN(sb, "local t = {} for i = 1, 10 do t[#t+1] = i * i end return t[10]", 100000u, &r, err) == LUASB_OK && r == 100);
    luasb_close(sb);
    PASS("a_trivial_script_returns_its_integer");
}

static void test_state_persists_between_runs(void)
{
    LuaSandbox *sb = luasb_open(4u * MB);
    int64_t r = 0;
    char err[64];
    CHECK(RUN(sb, "counter = 5 return 0", 1000u, &r, err) == LUASB_OK);
    CHECK(RUN(sb, "counter = counter + 1 return counter", 1000u, &r, err) == LUASB_OK && r == 6);
    CHECK(luasb_has_global(sb, "counter") == 1 && luasb_has_global(sb, "nothing") == 0);
    luasb_close(sb);
    PASS("globals_persist_inside_one_sandbox_only");
}

static void test_errors_are_reported_not_fatal(void)
{
    LuaSandbox *sb = luasb_open(4u * MB);
    int64_t r = 0;
    char err[128];
    CHECK(RUN(sb, "return +", 1000u, &r, err) == LUASB_SCRIPT_ERROR && strstr(err, "test") != NULL);
    CHECK(RUN(sb, "error('boom')", 1000u, &r, err) == LUASB_SCRIPT_ERROR && strstr(err, "boom") != NULL);
    CHECK(RUN(sb, "error({})", 1000u, &r, err) == LUASB_SCRIPT_ERROR && strstr(err, "not a string") != NULL);
    CHECK(RUN(sb, "return 1", 1000u, &r, err) == LUASB_OK && r == 1);
    char tiny[6];
    CHECK(luasb_run(sb, "error('abcdefghij')", 18u, "t", 1000u, &r, tiny, sizeof tiny) == LUASB_SCRIPT_ERROR);
    CHECK(strlen(tiny) == 5u);
    CHECK(luasb_run(sb, "error('x')", 10u, "t", 1000u, &r, NULL, 0u) == LUASB_SCRIPT_ERROR);
    luasb_close(sb);
    PASS("errors_become_statuses_and_the_sandbox_stays_usable");
}

static void test_instruction_budget(void)
{
    LuaSandbox *sb = luasb_open(4u * MB);
    int64_t r = 0;
    char err[128];
    CHECK(RUN(sb, "while true do end", 50000u, &r, err) == LUASB_BUDGET_EXCEEDED && strstr(err, "budget") != NULL);
    CHECK(RUN(sb, "local n = 0 for i = 1, 1000000 do n = n + i end return n", 20000u, &r, err) == LUASB_BUDGET_EXCEEDED);
    CHECK(RUN(sb, "return 2", 5000u, &r, err) == LUASB_OK && r == 2);
    CHECK(RUN(sb, "local ok = pcall(function() while true do end end) return 1", 50000u, &r, err) != LUASB_OK || r == 1);
    luasb_close(sb);
    PASS("a_runaway_loop_stops_at_its_budget");
}

static void test_memory_ceiling(void)
{
    LuaSandbox *sb = luasb_open(1u * MB);
    int64_t r = 0;
    char err[128];
    CHECK(sb != NULL);
    CHECK(RUN(sb, "local s = string.rep('x', 100000000) return #s", 100000u, &r, err) != LUASB_OK);
    CHECK(luasb_memory_used(sb) <= 1u * MB);
    CHECK(RUN(sb, "local t = {} for i = 1, 1000000 do t[i] = {i} end return #t", 100000000u, &r, err) == LUASB_OUT_OF_MEMORY);
    CHECK(luasb_memory_used(sb) <= 1u * MB);
    CHECK(luasb_memory_used(NULL) == 0u);
    luasb_close(sb);
    PASS("allocation_never_passes_the_ceiling");
}

static void test_open_limits(void)
{
    CHECK(luasb_open(0u) == NULL);
    CHECK(luasb_open(512u) == NULL);
    LuaSandbox *sb = luasb_open(2u * MB);
    CHECK(sb != NULL && luasb_memory_used(sb) > 0u);
    luasb_close(sb);
    luasb_close(NULL);
    PASS("open_rejects_zero_and_too_small_limits");
}

static void test_host_surface_is_removed(void)
{
    static const char *const gone[] = {"os", "io", "debug", "package", "coroutine", "print", "load", "loadfile", "dofile", "require",
                                       "collectgarbage"};
    static const char *const here[] = {"string", "table", "math", "utf8", "pcall", "pairs", "ipairs", "tostring", "tonumber",
                                       "setmetatable", "select", "type"};
    LuaSandbox *sb = luasb_open(2u * MB);
    int64_t r = 0;
    char err[64];
    for (size_t i = 0; i < sizeof gone / sizeof gone[0]; i++) {
        CHECK(luasb_has_global(sb, gone[i]) == 0);
    }
    for (size_t i = 0; i < sizeof here / sizeof here[0]; i++) {
        CHECK(luasb_has_global(sb, here[i]) == 1);
    }
    CHECK(RUN(sb, "return string.dump == nil and 1 or 0", 1000u, &r, err) == LUASB_OK && r == 1);
    CHECK(RUN(sb, "return (math.random == nil and math.sin == nil and math.pi == nil) and 1 or 0", 1000u, &r, err) == LUASB_OK && r == 1);
    CHECK(RUN(sb, "return math.floor(7 // 2) + math.max(1, 9) + #string.rep('ab', 3) + utf8.len('abc')", 10000u, &r, err) == LUASB_OK && r == 3 + 9 + 6 + 3);
    CHECK(RUN(sb, "local t = {3,1,2} table.sort(t) return t[1] * 100 + t[2] * 10 + t[3]", 10000u, &r, err) == LUASB_OK && r == 123);
    luasb_close(sb);
    PASS("scripts_see_only_the_allowed_libraries");
}

static void test_no_code_loading(void)
{
    LuaSandbox *sb = luasb_open(2u * MB);
    int64_t r = 0;
    char err[64];
    CHECK(luasb_run(sb, "\x1bLua", 4u, "bin", 1000u, &r, err, sizeof err) == LUASB_BINARY_CHUNK);
    CHECK(RUN(sb, "return load('return 1')()", 1000u, &r, err) == LUASB_SCRIPT_ERROR);
    luasb_close(sb);
    PASS("bytecode_and_code_loading_are_refused");
}

static void test_only_integers_come_back(void)
{
    LuaSandbox *sb = luasb_open(2u * MB);
    int64_t r = 7;
    char err[64];
    CHECK(RUN(sb, "return 1.5", 1000u, &r, err) == LUASB_BAD_RESULT && r == 7);
    CHECK(RUN(sb, "return 'x'", 1000u, &r, err) == LUASB_BAD_RESULT);
    CHECK(RUN(sb, "return", 1000u, &r, err) == LUASB_BAD_RESULT);
    CHECK(RUN(sb, "return 3.0", 1000u, &r, err) == LUASB_BAD_RESULT);
    CHECK(RUN(sb, "return math.maxinteger", 1000u, &r, err) == LUASB_OK && r == INT64_MAX);
    luasb_close(sb);
    PASS("only_integer_results_cross_the_boundary");
}

static void test_invalid_arguments(void)
{
    LuaSandbox *sb = luasb_open(2u * MB);
    int64_t r = 0;
    char err[16];
    CHECK(luasb_run(NULL, "return 1", 8u, "t", 100u, &r, err, sizeof err) == LUASB_INVALID_ARGUMENT);
    CHECK(luasb_run(sb, NULL, 8u, "t", 100u, &r, err, sizeof err) == LUASB_INVALID_ARGUMENT);
    CHECK(luasb_run(sb, "return 1", 8u, NULL, 100u, &r, err, sizeof err) == LUASB_INVALID_ARGUMENT);
    CHECK(luasb_run(sb, "return 1", 8u, "t", 0u, &r, err, sizeof err) == LUASB_INVALID_ARGUMENT);
    CHECK(luasb_run(sb, "return 1", 8u, "t", 100u, NULL, err, sizeof err) == LUASB_INVALID_ARGUMENT);
    CHECK(luasb_run(sb, "return 1", 8u, "t", 100u, &r, NULL, 4u) == LUASB_INVALID_ARGUMENT);
    CHECK(luasb_has_global(NULL, "x") == 0 && luasb_has_global(sb, NULL) == 0);
    luasb_close(sb);
    PASS("null_and_zero_arguments_are_rejected");
}

static void test_two_sandboxes_do_not_share(void)
{
    LuaSandbox *a = luasb_open(2u * MB), *b = luasb_open(2u * MB);
    int64_t r = 0;
    char err[64];
    CHECK(RUN(a, "shared = 1 return 0", 1000u, &r, err) == LUASB_OK);
    CHECK(luasb_has_global(a, "shared") == 1 && luasb_has_global(b, "shared") == 0);
    CHECK(luasb_host_state(a) != NULL && luasb_host_state(a) != luasb_host_state(b) && luasb_host_state(NULL) == NULL);
    luasb_close(a);
    CHECK(RUN(b, "return 9", 1000u, &r, err) == LUASB_OK && r == 9);
    luasb_close(b);
    PASS("sandboxes_share_nothing");
}

static int accept_table(struct lua_State *L, void *ctx)
{
    (void)ctx;
    return lua_istable(L, -1) ? 0 : 1;
}

static void test_a_non_integer_result_can_be_inspected(void)
{
    LuaSandbox *sb = luasb_open(2u * MB);
    char err[64];
    CHECK(luasb_run_with(sb, "return {a = 1}", 14u, "t", 1000u, accept_table, NULL, NULL, err, sizeof err) == LUASB_OK);
    CHECK(luasb_run_with(sb, "return 5", 8u, "t", 1000u, accept_table, NULL, NULL, err, sizeof err) == LUASB_BAD_RESULT);
    CHECK(luasb_run_with(sb, "while true do end", 17u, "t", 1000u, accept_table, NULL, NULL, err, sizeof err) == LUASB_BUDGET_EXCEEDED);
    CHECK(luasb_run_with(sb, "return 5", 8u, "t", 1000u, NULL, NULL, NULL, err, sizeof err) == LUASB_INVALID_ARGUMENT);
    luasb_close(sb);
    PASS("an_inspect_callback_can_accept_or_refuse_any_result");
}

int main(void)
{
    test_trivial_script();
    test_state_persists_between_runs();
    test_errors_are_reported_not_fatal();
    test_instruction_budget();
    test_memory_ceiling();
    test_open_limits();
    test_host_surface_is_removed();
    test_no_code_loading();
    test_only_integers_come_back();
    test_invalid_arguments();
    test_two_sandboxes_do_not_share();
    test_a_non_integer_result_can_be_inspected();
    return 0;
}
