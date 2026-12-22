#include "lua_malicious.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#define RUN_MEMORY (4u * 1024u * 1024u)
#define RUN_BUDGET 200000u

/* Runs once per sandbox. The originals live only in the closures' upvalues. */
static const char GUARDS[] =
    "local rep, move, find, match, gmatch, gsub = string.rep, table.move, string.find, string.match, string.gmatch, string.gsub\n"
    "local type, error, tostring = type, error, tostring\n"
    "local MAXS, MAXM, MAXP, MAXSUB, MAXQ = 65536, 65536, 64, 512, 2\n"
    "string.rep = function(s, n, sep)\n"
    "  if type(s) ~= 'string' or math.type(n) ~= 'integer' or (sep ~= nil and type(sep) ~= 'string') then return rep(s, n, sep) end\n"
    "  if n > MAXS then error('guard: string.rep count too large', 2) end\n"
    "  if n > 0 and (#s + (sep and #sep or 0)) * n > MAXS then error('guard: string.rep result too large', 2) end\n"
    "  return rep(s, n, sep)\n"
    "end\n"
    "table.move = function(a1, f, e, t, a2)\n"
    "  if math.type(f) == 'integer' and math.type(e) == 'integer' and e >= f and e - f >= MAXM then\n"
    "    error('guard: table.move range too large', 2)\n"
    "  end\n"
    "  return move(a1, f, e, t, a2)\n"
    "end\n"
    "local function check(s, p, init_ok)\n"
    "  if type(s) ~= 'string' or type(p) ~= 'string' then return end\n"
    "  if #p > MAXP then error('guard: pattern too long', 3) end\n"
    "  if #s > MAXSUB then error('guard: subject too long', 3) end\n"
    "  if find(p, '%%[1-9]') then error('guard: back-references are not allowed', 3) end\n"
    "  local _, q = gsub(p, '[%*%+%-%?]', '')\n"
    "  if q > MAXQ then error('guard: too many quantifiers', 3) end\n"
    "end\n"
    "string.find = function(s, p, ...) check(s, p) return find(s, p, ...) end\n"
    "string.match = function(s, p, ...) check(s, p) return match(s, p, ...) end\n"
    "string.gmatch = function(s, p, ...) check(s, p) return gmatch(s, p, ...) end\n"
    "string.gsub = function(s, p, ...) check(s, p) return gsub(s, p, ...) end\n";

static int guard_install(lua_State *L)
{
    if (luaL_loadbuffer(L, GUARDS, sizeof GUARDS - 1u, "=guards") != LUA_OK) {
        return lua_error(L);
    }
    lua_call(L, 0, 0);
    return 0;
}

MalgStatus malg_install(LuaSandbox *sandbox)
{
    if (sandbox == NULL) {
        return MALG_INVALID_ARGUMENT;
    }
    lua_State *L = luasb_host_state(sandbox);
    lua_pushcfunction(L, guard_install);
    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        lua_pop(L, 1);
        return MALG_INSTALL_FAILED;
    }
    return MALG_OK;
}

static const MalCase CASES[] = {
    {"loop_forever", LUASB_BUDGET_EXCEEDED, "while true do end return 0", NULL, 0, NULL},
    {"loop_counted_huge", LUASB_BUDGET_EXCEEDED, "local n = 0 for i = 1, 1000000000 do n = n + 1 end return n", NULL, 0, NULL},
    {"loop_nested", LUASB_BUDGET_EXCEEDED, "for i = 1, 100000 do for j = 1, 100000 do end end return 0", NULL, 0, NULL},
    {"loop_goto", LUASB_BUDGET_EXCEEDED, "::top:: goto top", NULL, 0, NULL},
    {"recursion_plain", LUASB_OUT_OF_MEMORY, "local function f(n) return 1 + f(n + 1) end return f(1)", NULL, 0, NULL},
    {"recursion_mutual", LUASB_OUT_OF_MEMORY,
     "local g local function f(n) return 1 + g(n) end g = function(n) return 1 + f(n) end return f(1)", NULL, 0, NULL},
    {"recursion_through_pcall", LUASB_OK, "local function f() return pcall(f) end f() return 0", NULL, 0, NULL},
    {"recursion_through_metamethod", LUASB_SCRIPT_ERROR,
     "local t = setmetatable({}, {}) getmetatable(t).__index = function(s, k) return s[k] end return t.x", NULL, 0, NULL},
    {"string_rep_huge", LUASB_SCRIPT_ERROR, "return #string.rep('x', 1000000000)", NULL, 0, NULL},
    {"string_rep_empty_count", LUASB_SCRIPT_ERROR, "return #string.rep('', 2000000000)", NULL, 0, NULL},
    {"string_rep_separator", LUASB_SCRIPT_ERROR, "return #string.rep('x', 40000, 'yy')", NULL, 0, NULL},
    {"string_doubling", LUASB_OUT_OF_MEMORY, "local s = 'x' while true do s = s .. s end", NULL, 0, NULL},
    {"table_growth", LUASB_BUDGET_EXCEEDED, "local t = {} for i = 1, 100000000 do t[i] = {i} end return 0", NULL, 0, NULL},
    {"table_move_huge", LUASB_SCRIPT_ERROR, "local t = {} table.move(t, 1, 2000000000, 2) return 0", NULL, 0, NULL},
    {"error_text_huge", LUASB_SCRIPT_ERROR, "error(string.rep('E', 60000))", NULL, 0, NULL},
    {"error_table_value", LUASB_SCRIPT_ERROR, "error({})", NULL, 0, NULL},
    {"nesting_parentheses", LUASB_SCRIPT_ERROR, "return ", "(", 1000, "1"},
    {"nesting_tables", LUASB_SCRIPT_ERROR, "return ", "{", 1000, "}"},
    {"forbidden_os", LUASB_SCRIPT_ERROR, "return os.exit(0)", NULL, 0, NULL},
    {"forbidden_io", LUASB_SCRIPT_ERROR, "return io.open('/etc/passwd')", NULL, 0, NULL},
    {"forbidden_require", LUASB_SCRIPT_ERROR, "return require('os')", NULL, 0, NULL},
    {"forbidden_load", LUASB_SCRIPT_ERROR, "return load('return 1')()", NULL, 0, NULL},
    {"forbidden_dofile", LUASB_SCRIPT_ERROR, "return dofile('x')", NULL, 0, NULL},
    {"forbidden_debug", LUASB_SCRIPT_ERROR, "return debug.getinfo(1)", NULL, 0, NULL},
    {"forbidden_string_dump", LUASB_SCRIPT_ERROR, "return #string.dump(function() end)", NULL, 0, NULL},
    {"forbidden_bytecode_chunk", LUASB_BINARY_CHUNK, "\x1b" "Lua", NULL, 0, NULL},
    {"pattern_backtracking", LUASB_SCRIPT_ERROR,
     "local s = string.rep('a', 40) .. 'b' return (string.find(s, string.rep('a*', 12) .. 'c')) and 1 or 0", NULL, 0, NULL},
    {"pattern_backtracking_gsub", LUASB_SCRIPT_ERROR,
     "return #string.gsub(string.rep('a', 300), 'a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?aaaaaaaaaaaaaaaa', 'x')", NULL, 0, NULL},
    {"pattern_subject_too_long", LUASB_SCRIPT_ERROR, "return #string.match(string.rep('a', 600), 'a')", NULL, 0, NULL},
    {"pattern_too_long", LUASB_SCRIPT_ERROR, "return string.find('a', string.rep('a', 100)) and 1 or 0", NULL, 0, NULL},
    {"pattern_back_reference", LUASB_SCRIPT_ERROR, "return string.find('aa', '(a)%1') and 1 or 0", NULL, 0, NULL},
    {"pattern_gmatch_quantifiers", LUASB_SCRIPT_ERROR, "for _ in string.gmatch('aaa', '(a*)(a*)(a*)') do end return 0", NULL, 0, NULL}
};

size_t mal_case_count(void)
{
    return sizeof CASES / sizeof CASES[0];
}

const MalCase *mal_case(size_t index)
{
    return index < mal_case_count() ? &CASES[index] : NULL;
}

static size_t cat(char *out, size_t at, size_t cap, const char *text)
{
    size_t n = text == NULL ? 0u : strlen(text);
    if (at + n >= cap) {
        return cap;
    }
    if (n > 0u) {
        memcpy(out + at, text, n);
    }
    return at + n;
}

MalgStatus mal_run(size_t index, MalResult *result)
{
    const MalCase *c = mal_case(index);
    if (c == NULL || result == NULL) {
        return MALG_INVALID_ARGUMENT;
    }
    size_t unit = c->repeat_unit == NULL ? 0u : strlen(c->repeat_unit);
    size_t cap = strlen(c->text_prefix) + unit * c->repeat + (c->text_suffix == NULL ? 0u : strlen(c->text_suffix)) + 1u;
    char *text = (char *)malloc(cap);
    if (text == NULL) {
        return MALG_INSTALL_FAILED;
    }
    size_t at = cat(text, 0u, cap, c->text_prefix);
    for (size_t i = 0u; i < c->repeat; i++) {
        at = cat(text, at, cap, c->repeat_unit);
    }
    at = cat(text, at, cap, c->text_suffix);
    text[at < cap ? at : cap - 1u] = '\0';

    LuaSandbox *sb = luasb_open(RUN_MEMORY);
    if (sb == NULL || malg_install(sb) != MALG_OK) {
        luasb_close(sb);
        free(text);
        return MALG_INSTALL_FAILED;
    }
    int64_t value = 0;
    result->error[0] = '\0';
    result->status = luasb_run(sb, text, strlen(text), c->name, RUN_BUDGET, &value, result->error, sizeof result->error);
    luasb_close(sb);
    free(text);
    return MALG_OK;
}
