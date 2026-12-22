/* The sandboxed Lua state of a duel (decision record: ../vm-decision/DECISION.md).
 *
 * One LuaSandbox owns one lua_State. Lua never sees the host: only base (reduced), string (without dump), table, math
 * (integer subset, no random) and utf8 are opened, bytecode is refused, every allocation goes through a counting
 * allocator with a hard ceiling, and every run has an instruction budget. The lua_State pointer never leaves this
 * module: callers get statuses and integers.
 *
 * Failure effects: a failed run leaves the sandbox usable; globals the script set stay set (a duel creates a new
 * sandbox per script load). The error text is copied into the caller's buffer and truncated, always terminated.
 *
 * Threading: a sandbox belongs to one duel; no global state, so two sandboxes may run on two threads.
 */
#ifndef DUEL_LUA_H
#define DUEL_LUA_H

#include <stddef.h>
#include <stdint.h>

typedef enum LuaSbStatus {
    LUASB_OK = 0,
    LUASB_INVALID_ARGUMENT,   /* null pointer, zero limit, budget zero */
    LUASB_OUT_OF_MEMORY,      /* the ceiling was reached, or the system refused */
    LUASB_BUDGET_EXCEEDED,    /* the script used more instructions than allowed */
    LUASB_SCRIPT_ERROR,       /* a syntax or run-time error in the script */
    LUASB_BAD_RESULT,         /* the chunk returned something that is not an integer */
    LUASB_BINARY_CHUNK        /* the text starts with the bytecode signature */
} LuaSbStatus;

typedef struct LuaSandbox LuaSandbox;

/* Creates a sandbox whose total allocation never exceeds `memory_limit` bytes. Returns NULL on bad arguments or when
 * the state cannot be created inside the limit. */
LuaSandbox *luasb_open(size_t memory_limit);

/* Frees everything. Accepts NULL. */
void luasb_close(LuaSandbox *sandbox);

/* Bytes currently allocated by the VM (0 for NULL). */
size_t luasb_memory_used(const LuaSandbox *sandbox);

/* Runs a text chunk. It must return one integer, written to `result`. `instruction_budget` bounds the VM instructions
 * (counted in slices, so the real stop can overshoot by one slice). `error` may be NULL when `error_size` is 0. */
LuaSbStatus luasb_run(LuaSandbox *sandbox, const char *chunk, size_t length, const char *chunk_name,
                      uint32_t instruction_budget, int64_t *result, char *error, size_t error_size);

/* Like luasb_run, but the returned value is not required to be an integer: `inspect` is called with the lua_State whose stack
 * top is the chunk's single return value and returns 0 to accept it or nonzero to refuse it (status LUASB_BAD_RESULT). The
 * callback runs after the instruction budget has ended, must not call back into the sandbox, and must leave the stack
 * balanced. For the other modules of duel/lua only. `result` may be NULL when `inspect` is given. */
struct lua_State;
typedef int (*LuaSbInspect)(struct lua_State *state, void *context);
LuaSbStatus luasb_run_with(LuaSandbox *sandbox, const char *chunk, size_t length, const char *chunk_name,
                           uint32_t instruction_budget, LuaSbInspect inspect, void *inspect_ctx, int64_t *result,
                           char *error, size_t error_size);

/* The raw state, for the other modules of duel/lua only (determinism, registration). Nothing outside duel/lua may call
 * this: the duel core, the bridge and the trace layer never see a lua_State. */
struct lua_State;
struct lua_State *luasb_host_state(LuaSandbox *sandbox);

/* True when a global of that name is visible to scripts (used by tests of the allowed surface). */
int luasb_has_global(LuaSandbox *sandbox, const char *name);

#endif
