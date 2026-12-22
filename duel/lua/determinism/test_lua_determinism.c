#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lua_determinism.h"
#include "../../core/execution/rng-cursor/duel_rngrec.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)
#define RUN(sb, text, res, err) luasb_run((sb), (text), strlen(text), "t", 2000000u, (res), (err), sizeof(err))

static Journal j;
static DuelRng rng;

static LuaSandbox *fresh(uint64_t seed)
{
    journal_init(&j);
    rng_init(&rng, seed);
    LuaSandbox *sb = luasb_open(4u * 1024u * 1024u);
    CHECK(sb != NULL && det_install(sb, &rng, &j) == DET_OK);
    return sb;
}

static void test_install_arguments(void)
{
    LuaSandbox *sb = luasb_open(2u * 1024u * 1024u);
    journal_init(&j);
    rng_init(&rng, 1u);
    CHECK(det_install(NULL, &rng, &j) == DET_INVALID_ARGUMENT);
    CHECK(det_install(sb, NULL, &j) == DET_INVALID_ARGUMENT);
    CHECK(det_install(sb, &rng, NULL) == DET_INVALID_ARGUMENT);
    CHECK(det_install(sb, &rng, &j) == DET_OK);
    luasb_close(sb);
    LuaSandbox *tiny = luasb_open(20u * 1024u);
    if (tiny != NULL) {
        (void)det_install(tiny, &rng, &j);      /* may fail for lack of memory; it must not crash */
        luasb_close(tiny);
    }
    PASS("install_checks_its_arguments_and_survives_a_tiny_memory_limit");
}

static void test_pairs_is_ordered(void)
{
    LuaSandbox *sb = fresh(1u);
    int64_t r = 0;
    char err[160];
    CHECK(RUN(sb, "local t = {z = 1, a = 2, [10] = 3, [2] = 4, m = 5, [1] = 6} local s = 0 local i = 0 "
                  "for k, v in pairs(t) do i = i + 1 s = s * 10 + v end return s", &r, err) == LUASB_OK && r == 643251);
    CHECK(RUN(sb, "local order = {} for k in pairs({b = 1, a = 1, c = 1}) do order[#order + 1] = k end return #table.concat(order) * 100 + (table.concat(order) == 'abc' and 1 or 0)", &r, err) == LUASB_OK && r == 301);
    CHECK(RUN(sb, "local n = 0 for _ in pairs({}) do n = n + 1 end return n", &r, err) == LUASB_OK && r == 0);
    CHECK(RUN(sb, "local t = {10, 20, 30} local s = 0 for i, v in pairs(t) do s = s + i * v end return s", &r, err) == LUASB_OK && r == 140);
    luasb_close(sb);
    PASS("pairs_visits_integer_keys_then_string_keys_in_order");
}

static void test_pairs_rejects_unordered_keys(void)
{
    static const char *const bad[] = {
        "for _ in pairs({[1.5] = 1}) do end return 0",
        "for _ in pairs({[true] = 1}) do end return 0",
        "for _ in pairs({[{}] = 1}) do end return 0",
        "for _ in pairs({[print or function() end] = 1}) do end return 0",
        "for _ in pairs(5) do end return 0",
        "for _ in pairs(nil) do end return 0",
    };
    LuaSandbox *sb = fresh(1u);
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        int64_t r = 0;
        char err[160];
        CHECK(RUN(sb, bad[i], &r, err) == LUASB_SCRIPT_ERROR);
    }
    luasb_close(sb);
    PASS("pairs_refuses_keys_whose_order_would_depend_on_the_host");
}

static void test_next_is_gone_and_pairs_ignores_metamethods(void)
{
    LuaSandbox *sb = fresh(1u);
    int64_t r = 0;
    char err[160];
    CHECK(luasb_has_global(sb, "next") == 0);
    CHECK(RUN(sb, "return next({})", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "local t = setmetatable({a = 1}, {__pairs = function() error('used') end}) local n = 0 for _ in pairs(t) do n = n + 1 end return n", &r, err) == LUASB_OK && r == 1);
    luasb_close(sb);
    PASS("next_is_removed_and_the_pairs_metamethod_is_not_honored");
}

static void test_random_is_recorded_and_in_range(void)
{
    LuaSandbox *sb = fresh(2026u);
    int64_t r = 0;
    char err[160];
    journal_begin(&j);
    for (int i = 0; i < 200; i++) {
        CHECK(RUN(sb, "return duel.random(6)", &r, err) == LUASB_OK && r >= 1 && r <= 6);
    }
    CHECK(RUN(sb, "return duel.random(1)", &r, err) == LUASB_OK && r == 1);
    journal_commit(&j);
    CHECK(rngrec_count(&j) == 201u && rng.cursor >= 201u);
    luasb_close(sb);
    PASS("duel_random_is_in_range_and_every_draw_is_in_the_journal");
}

static void test_random_replays_exactly(void)
{
    LuaSandbox *sb = fresh(77u);
    int64_t r = 0;
    char err[160];
    uint32_t bounds[3] = {6u, 40u, 2u}, bad = 0;
    journal_begin(&j);
    CHECK(RUN(sb, "return duel.random(6) * 10000 + duel.random(40) * 10 + duel.random(2)", &r, err) == LUASB_OK);
    journal_commit(&j);
    CHECK(rngrec_replay(77u, &j, bounds, 3u, &bad) == RNGREC_OK);
    luasb_close(sb);
    LuaSandbox *again = fresh(77u);
    int64_t r2 = 0;
    journal_begin(&j);
    CHECK(RUN(again, "return duel.random(6) * 10000 + duel.random(40) * 10 + duel.random(2)", &r2, err) == LUASB_OK && r2 == r);
    journal_commit(&j);
    luasb_close(again);
    PASS("a_script_run_twice_with_one_seed_gives_the_same_draws");
}

static void test_random_needs_a_transaction_and_a_valid_bound(void)
{
    LuaSandbox *sb = fresh(5u);
    int64_t r = 0;
    char err[200];
    CHECK(RUN(sb, "return duel.random(6)", &r, err) == LUASB_SCRIPT_ERROR && strstr(err, "recorded") != NULL);
    CHECK(rng.cursor == 0u && journal_count(&j) == 0u);
    journal_begin(&j);
    CHECK(RUN(sb, "return duel.random(0)", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return duel.random(-3)", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return duel.random(2147483648)", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return duel.random(1.5)", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return duel.random('x')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return duel.random()", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(rng.cursor == 0u);
    CHECK(RUN(sb, "return duel.random(2147483647) > 0 and 1 or 0", &r, err) == LUASB_OK && r == 1);
    journal_discard(&j);
    luasb_close(sb);
    PASS("random_outside_a_transaction_or_with_a_bad_bound_draws_nothing");
}

static void test_a_discarded_transaction_gives_the_same_draws_again(void)
{
    LuaSandbox *sb = fresh(9u);
    int64_t r1 = 0, r2 = 0;
    char err[160];
    journal_begin(&j);
    uint32_t saved = rng.cursor;
    CHECK(RUN(sb, "return duel.random(1000)", &r1, err) == LUASB_OK);
    journal_discard(&j);
    rng_seek(&rng, saved);
    journal_begin(&j);
    CHECK(RUN(sb, "return duel.random(1000)", &r2, err) == LUASB_OK && r1 == r2);
    journal_commit(&j);
    luasb_close(sb);
    PASS("a_rolled_back_script_step_redraws_the_same_values");
}

static void test_math_random_stays_absent(void)
{
    LuaSandbox *sb = fresh(1u);
    int64_t r = 0;
    char err[96];
    CHECK(RUN(sb, "return math.random == nil and 1 or 0", &r, err) == LUASB_OK && r == 1);
    CHECK(luasb_has_global(sb, "duel") == 1);
    luasb_close(sb);
    PASS("only_the_engine_owned_random_exists");
}

int main(void)
{
    test_install_arguments();
    test_pairs_is_ordered();
    test_pairs_rejects_unordered_keys();
    test_next_is_gone_and_pairs_ignores_metamethods();
    test_random_is_recorded_and_in_range();
    test_random_replays_exactly();
    test_random_needs_a_transaction_and_a_valid_bound();
    test_a_discarded_transaction_gives_the_same_draws_again();
    test_math_random_stays_absent();
    return 0;
}
