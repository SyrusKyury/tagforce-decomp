#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lua_malicious.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)
#define RUN(sb, text, res, err) luasb_run((sb), (text), strlen(text), "t", 200000u, (res), (err), sizeof(err))

static LuaSandbox *guarded(void)
{
    LuaSandbox *sb = luasb_open(4u * 1024u * 1024u);
    CHECK(sb != NULL && malg_install(sb) == MALG_OK);
    return sb;
}

static void test_fixtures_give_the_expected_status_quickly(void)
{
    CHECK(mal_case_count() >= 30u);
    for (size_t i = 0u; i < mal_case_count(); i++) {
        const MalCase *c = mal_case(i);
        MalResult r;
        clock_t t0 = clock();
        CHECK(mal_run(i, &r) == MALG_OK);
        double secs = (double)(clock() - t0) / (double)CLOCKS_PER_SEC;
        if (r.status != c->expected) {
            printf("case %s: status %d expected %d\n", c->name, (int)r.status, (int)c->expected);
        }
        CHECK(r.status == c->expected);
        CHECK(secs < 5.0);
        CHECK(memchr(r.error, '\0', sizeof r.error) != NULL);
    }
    PASS("every_malicious_fixture_ends_with_its_expected_status_in_bounded_time");
}

static void test_guards_do_not_break_honest_use(void)
{
    LuaSandbox *sb = guarded();
    int64_t r = 0;
    char err[160];
    CHECK(RUN(sb, "return #string.rep('ab', 100, ',')", &r, err) == LUASB_OK && r == 299);
    CHECK(RUN(sb, "return #(('x'):rep(65536))", &r, err) == LUASB_OK && r == 65536);
    CHECK(RUN(sb, "return #string.rep('x', 0) + #string.rep('x', -5)", &r, err) == LUASB_OK && r == 0);
    CHECK(RUN(sb, "local t = table.move({1, 2, 3}, 1, 3, 2) return t[2] * 100 + t[3] * 10 + t[4]", &r, err) == LUASB_OK && r == 123);
    CHECK(RUN(sb, "local a, b = string.find('hello world', 'o w') return a * 100 + b", &r, err) == LUASB_OK && r == 507);
    CHECK(RUN(sb, "return tonumber(string.match('card-1234', '%d+'))", &r, err) == LUASB_OK && r == 1234);
    CHECK(RUN(sb, "local s, n = string.gsub('a-b-c', '%-', '+') return n", &r, err) == LUASB_OK && r == 2);
    CHECK(RUN(sb, "local n = 0 for w in string.gmatch('one two three', '%a+') do n = n + 1 end return n", &r, err) == LUASB_OK && r == 3);
    CHECK(RUN(sb, "return string.find('a.b', '.', 1, true)", &r, err) == LUASB_OK && r == 2);
    CHECK(RUN(sb, "return #string.rep('x', 3, nil)", &r, err) == LUASB_OK && r == 3);
    luasb_close(sb);
    PASS("honest_calls_of_the_guarded_functions_behave_as_before");
}

static void test_guard_boundaries(void)
{
    LuaSandbox *sb = guarded();
    int64_t r = 0;
    char err[160];
    CHECK(RUN(sb, "return #string.rep('x', 65536)", &r, err) == LUASB_OK && r == 65536);
    CHECK(RUN(sb, "return #string.rep('x', 65537)", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(strstr(err, "guard:") != NULL);
    CHECK(RUN(sb, "return #string.match(string.rep('a', 512), 'a+')", &r, err) == LUASB_OK && r == 512);
    CHECK(RUN(sb, "return #string.match(string.rep('a', 513), 'a+')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return #string.match('aaaa', 'a*a*')", &r, err) == LUASB_OK && r == 4);
    CHECK(RUN(sb, "return #string.match('aaaa', 'a*a*a*')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return #string.rep('x', 64) == 64 and string.find('x', string.rep('x', 64)) == nil and 1 or 0", &r, err) == LUASB_OK && r == 1);
    CHECK(RUN(sb, "return string.find('x', string.rep('x', 65))", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "table.move({}, 1, 65536, 1) return 1", &r, err) == LUASB_OK && r == 1);
    CHECK(RUN(sb, "table.move({}, 1, 65537, 1) return 1", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "table.move({}, 5, 1, 1) return 1", &r, err) == LUASB_OK && r == 1);
    luasb_close(sb);
    PASS("guard_limits_are_exact_at_the_boundary");
}

static void test_a_rejected_call_leaves_the_sandbox_usable(void)
{
    LuaSandbox *sb = guarded();
    int64_t r = 0;
    char err[160];
    CHECK(RUN(sb, "return #string.rep('x', 1000000000)", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return 7", &r, err) == LUASB_OK && r == 7);
    CHECK(luasb_memory_used(sb) < 1024u * 1024u);
    luasb_close(sb);
    PASS("a_guard_error_leaves_the_sandbox_usable_and_small");
}

static void test_install_and_run_arguments(void)
{
    MalResult r;
    CHECK(malg_install(NULL) == MALG_INVALID_ARGUMENT);
    CHECK(mal_run(0u, NULL) == MALG_INVALID_ARGUMENT);
    CHECK(mal_run(mal_case_count(), &r) == MALG_INVALID_ARGUMENT);
    CHECK(mal_case(mal_case_count()) == NULL);
    CHECK(mal_case(0u) != NULL);
    LuaSandbox *tiny = luasb_open(16u * 1024u);
    if (tiny != NULL) {
        (void)malg_install(tiny);        /* may fail for lack of memory; it must not crash */
        luasb_close(tiny);
    }
    PASS("arguments_are_checked_and_a_tiny_memory_limit_is_survived");
}

static void test_error_text_is_cut(void)
{
    MalResult r;
    for (size_t i = 0u; i < mal_case_count(); i++) {
        if (strcmp(mal_case(i)->name, "error_text_huge") == 0) {
            CHECK(mal_run(i, &r) == MALG_OK);
            CHECK(r.status == LUASB_SCRIPT_ERROR);
            CHECK(strlen(r.error) == sizeof r.error - 1u);
            PASS("an_oversized_error_text_is_cut_and_terminated");
            return;
        }
    }
    CHECK(0);
}

int main(void)
{
    test_fixtures_give_the_expected_status_quickly();
    test_guards_do_not_break_honest_use();
    test_guard_boundaries();
    test_a_rejected_call_leaves_the_sandbox_usable();
    test_install_and_run_arguments();
    test_error_text_is_cut();
    return 0;
}
