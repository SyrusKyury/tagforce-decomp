/* Library guards and malicious-script fixtures for the sandbox.
 *
 * The instruction budget (vm-native) counts VM instructions only. A loop that runs inside a C library function never reaches the
 * count hook, so three families escape it and are limited here, before any script runs:
 *   string.rep     result length (with separator) at most MALG_MAX_STRING bytes and a repeat count at most MALG_MAX_STRING
 *                  (string.rep('', 2e9) otherwise spins for seconds without allocating).
 *   table.move     at most MALG_MAX_MOVE elements.
 *   string.find / match / gmatch / gsub   pattern at most MALG_MAX_PATTERN bytes, subject at most MALG_MAX_SUBJECT bytes,
 *                  at most MALG_MAX_QUANTIFIERS of the characters * + - ? in the pattern (escaped ones and those inside a
 *                  class are counted too: the check is conservative) and no back-reference (%1..%9). With those limits the
 *                  backtracking matcher is polynomial and small (the worst case was minutes with 12 quantifiers).
 * A rejected call raises a Lua error whose text starts with "guard:".
 *
 * Fixtures: a fixed table of malicious scripts, each with the exact status the sandbox answers. Running one uses a fresh sandbox.
 * Two are not failures by design: recursion through pcall ends normally (the C-stack error is caught by the script itself, the
 * recursion is bounded at about 200 levels) and is expected OK. Plain recursion exhausts the 4 MiB ceiling before the Lua stack limit.
 */
#ifndef LUA_MALICIOUS_H
#define LUA_MALICIOUS_H

#include <stddef.h>

#include "duel_lua.h"

#define MALG_MAX_STRING 65536
#define MALG_MAX_MOVE 65536
#define MALG_MAX_PATTERN 64
#define MALG_MAX_SUBJECT 512
#define MALG_MAX_QUANTIFIERS 2

typedef enum MalgStatus {
    MALG_OK = 0,
    MALG_INVALID_ARGUMENT,
    MALG_INSTALL_FAILED
} MalgStatus;

/* Replaces the functions above by guarded versions. Call once per sandbox, before the script. */
MalgStatus malg_install(LuaSandbox *sandbox);

typedef struct MalCase {
    const char *name;
    LuaSbStatus expected;     /* the exact status of a correct sandbox */
    const char *text_prefix;  /* the script is text_prefix followed by `repeat` copies of repeat_unit, then text_suffix */
    const char *repeat_unit;
    size_t repeat;
    const char *text_suffix;
} MalCase;

typedef struct MalResult {
    LuaSbStatus status;
    char error[160];          /* cut and terminated */
} MalResult;

size_t mal_case_count(void);

/* The fixture at `index`; NULL when out of range. */
const MalCase *mal_case(size_t index);

/* Runs the fixture in a fresh sandbox (memory ceiling 4 MiB, 200000 instructions) with the guards installed. */
MalgStatus mal_run(size_t index, MalResult *result);

#endif
