/* Runs a fixed set of scripts through the sandbox and prints one line per script: "<name> <status> <result or error>".
 * The same program is built natively and for wasm32; the two outputs must be byte for byte equal (check_wasm.py). */
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "../vm-native/duel_lua.h"

typedef struct Case {
    const char *name;
    const char *text;
    uint32_t budget;
} Case;

static const Case CASES[] = {
    {"arith", "return 6 * 7", 100000u},
    {"intdiv", "return -7 // 2", 100000u},
    {"mod", "return -7 % 3", 100000u},
    {"overflow_wrap", "return math.maxinteger + 1", 100000u},
    {"shift", "return 1 << 62", 100000u},
    {"strlen", "return #string.rep('ab', 1000)", 100000u},
    {"utf8", "return utf8.len('h\xc3\xa9llo')", 100000u},
    {"sort", "local t = {5,3,9,1} table.sort(t) return t[1] * 1000 + t[2] * 100 + t[3] * 10 + t[4]", 100000u},
    {"find", "return string.find('hello world', 'wor')", 100000u},
    {"closure", "local function f(n) if n < 2 then return n end return f(n-1) + f(n-2) end return f(20)", 1000000u},
    {"pcall", "local ok, e = pcall(error, 'x') return ok and 1 or 2", 100000u},
    {"syntax", "return +", 100000u},
    {"runtime", "local x = nil return x.y", 100000u},
    {"budget", "while true do end", 50000u},
    {"memory", "local t = {} for i = 1, 10000000 do t[i] = i end return #t", 1000000000u},
    {"float", "return 1.5", 100000u},
    {"nobyte", "return load('return 1')", 100000u},
    {"noos", "return os.time()", 100000u},
};

int main(void)
{
    LuaSandbox *base = NULL;
    (void)base;
    for (size_t i = 0; i < sizeof CASES / sizeof CASES[0]; i++) {
        LuaSandbox *sb = luasb_open(2u * 1024u * 1024u);
        int64_t r = 0;
        char err[160];
        if (sb == NULL) {
            printf("%s open-failed\n", CASES[i].name);
            return 1;
        }
        LuaSbStatus st = luasb_run(sb, CASES[i].text, strlen(CASES[i].text), CASES[i].name, CASES[i].budget, &r, err, sizeof err);
        if (st == LUASB_OK) {
            printf("%s %d %" PRId64 "\n", CASES[i].name, (int)st, r);
        } else {
            printf("%s %d %s\n", CASES[i].name, (int)st, err);
        }
        luasb_close(sb);
    }
    return 0;
}
