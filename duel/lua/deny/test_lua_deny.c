#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_lua.h"
#include "lua_deny.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)
#define RUN(sb, text, res, err) luasb_run((sb), (text), strlen(text), "t", 200000u, (res), (err), sizeof(err))

/* Expression that is 1 when the denied name is absent from the script's world. */
static void absent_expression(const char *name, char *out, size_t size)
{
    snprintf(out, size, "return %s == nil and 1 or 0", name);   /* a field of a library that exists is nil when removed */
}

static void test_table_lists_only_valid_unique_names(void)
{
    CHECK(deny_count() >= 20u);
    for (size_t i = 0; i < deny_count(); i++) {
        DenyReason r;
        const char *n = deny_name(i, &r);
        CHECK(n != NULL && strlen(n) > 0u && (int)r >= 0 && (int)r <= (int)DENY_HOST_OUTPUT);
        for (size_t j = i + 1u; j < deny_count(); j++) {
            CHECK(strcmp(n, deny_name(j, NULL)) != 0);
        }
    }
    CHECK(deny_name(deny_count(), NULL) == NULL);
    PASS("the_deny_table_has_unique_named_entries");
}

static void test_is_denied(void)
{
    CHECK(deny_is_denied("os") && deny_is_denied("string.dump") && deny_is_denied("math.random"));
    CHECK(!deny_is_denied("string") && !deny_is_denied("string.rep") && !deny_is_denied("") && !deny_is_denied(NULL));
    PASS("denied_names_are_found_exactly");
}

static void test_sandbox_matches_the_contract(void)
{
    LuaSandbox *sb = luasb_open(2u * 1024u * 1024u);
    for (size_t i = 0; i < deny_count(); i++) {
        char code[96];
        int64_t r = 0;
        char err[96];
        absent_expression(deny_name(i, NULL), code, sizeof code);
        CHECK(RUN(sb, code, &r, err) == LUASB_OK && r == 1);
    }
    luasb_close(sb);
    PASS("every_denied_name_is_absent_from_the_sandbox");
}

static void test_escape_routes_fail(void)
{
    static const char *const routes[] = {
        "return os.execute('true')",
        "return io.open('/etc/passwd')",
        "return require('os')",
        "return package.loadlib('x', 'y')",
        "return debug.getinfo(1)",
        "return load('return 1')()",
        "return dofile('/etc/passwd')",
        "return loadfile('/etc/passwd')",
        "return string.dump(function() end)",
        "return _G.os.time()",
        "return _ENV.io.write('x')",
        "return getmetatable('').__index.dump('x')",
        "return (setmetatable({}, {__index = _G})).os.time()",
        "return select('#', print('x'))",
        "return math.random(10)",
    };
    LuaSandbox *sb = luasb_open(2u * 1024u * 1024u);
    for (size_t i = 0; i < sizeof routes / sizeof routes[0]; i++) {
        int64_t r = 0;
        char err[160];
        LuaSbStatus st = RUN(sb, routes[i], &r, err);
        CHECK(st == LUASB_SCRIPT_ERROR || st == LUASB_BAD_RESULT);
    }
    luasb_close(sb);
    PASS("known_escape_routes_all_fail_without_effect");
}

static void test_allowed_surface_still_works(void)
{
    LuaSandbox *sb = luasb_open(2u * 1024u * 1024u);
    int64_t r = 0;
    char err[96];
    CHECK(RUN(sb, "return #string.rep('a', 5) + math.abs(-3) + #table.concat({'x','y'}) + utf8.len('ab')", &r, err) == LUASB_OK && r == 5 + 3 + 2 + 2);
    luasb_close(sb);
    PASS("denying_the_dangerous_names_leaves_the_allowed_libraries_working");
}

int main(void)
{
    test_table_lists_only_valid_unique_names();
    test_is_denied();
    test_sandbox_matches_the_contract();
    test_escape_routes_fail();
    test_allowed_surface_still_works();
    return 0;
}
