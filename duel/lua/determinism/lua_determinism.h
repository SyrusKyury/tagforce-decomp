/* What makes a script's behavior a function of the duel alone: iteration order and randomness.
 *
 *   pairs     replaced by an ordered version: integer keys ascending, then string keys in byte order. Any other key type
 *             (float, boolean, table, function) is an error, because the order of those depends on addresses or hashing.
 *             `next` is removed so a script cannot reach the native table order around it. `__pairs` metamethods are ignored.
 *   duel.random(n)   an integer in 1..n taken from the duel RNG through the recorded draw (rngrec), so the draw appears in the
 *             journal with its cursor and a replay reproduces it. It needs an open journal transaction; outside one it is
 *             an error, not a silent unrecorded draw. `math.random` stays absent.
 *
 * String keys are compared with Lua's `<`, which uses the C library's collation: the host must keep the "C" locale (never call
 * setlocale), as the decision record requires. Threading: the installed functions keep pointers to the duel's generator and
 * journal; the sandbox must not outlive them and must run on the duel's own thread.
 */
#ifndef LUA_DETERMINISM_H
#define LUA_DETERMINISM_H

#include "duel_lua.h"
#include "../../core/execution/journal/duel_journal.h"
#include "../../core/execution/rng/duel_rng.h"

typedef enum DetStatus {
    DET_OK = 0,
    DET_INVALID_ARGUMENT,   /* null pointer */
    DET_INSTALL_FAILED      /* the Lua side could not be set up (out of memory) */
} DetStatus;

/* Installs the ordered `pairs` and `duel.random` in the sandbox and removes `next`. Safe to call once per sandbox. */
DetStatus det_install(LuaSandbox *sandbox, DuelRng *rng, Journal *journal);

#endif
