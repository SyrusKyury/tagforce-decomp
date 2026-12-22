/* The first slice of W06, life points only; card scripts use ../effects. Kept for the browser release slice.
 *
 * Typed operations proposed by a resolving effect (LUA-API-SPECIFICATION.md, callback lifecycle step 4).
 *
 * A resolving script does not change the duel: `ctx:gain_lp(player, amount)` and `ctx:lose_lp(player, amount)` only append a
 * typed operation to a list owned by the sandbox. Each call is validated when it is made (recipient inside the duel, amount an
 * integer in 1..OPS_AMOUNT_MAX, the capability granted, room in the list), so a bad call raises a script error at its line.
 * ops_resolve returns the list only when the whole script succeeded; on any failure the list is empty (all-or-nothing) and the
 * script is never run a second time.
 *
 * ops_apply then validates the list against the real life points, applies it to a copy, and writes one journal event per
 * operation inside one transaction; only a fully valid list changes `lp` and the journal.
 *
 * Journal event (kind OPS_EVENT_KIND, actor = recipient): value[0] = operation code, value[1] = amount. The cause field of the
 * trace kind "event" is not carried by the journal yet (unknown U-W06I-1).
 *
 * Threading: one sandbox, one thread; no global state; no allocation outside the sandbox.
 */
#ifndef LUA_OPERATIONS_H
#define LUA_OPERATIONS_H

#include <stddef.h>
#include <stdint.h>

#include "duel_lua.h"
#include "../../core/execution/journal/duel_journal.h"

#define OPS_MAX 64u
#define OPS_AMOUNT_MAX 1000000
#define OPS_LP_MAX 99999999
#define OPS_PLAYERS_MAX 4u
#define OPS_EVENT_KIND ((uint16_t)JOURNAL_KIND_LIFE_POINTS)
#define OPCAP_LIFE_POINTS 1u

typedef enum OpKind { OP_GAIN_LP = JOURNAL_LP_GAIN, OP_LOSE_LP = JOURNAL_LP_LOSS } OpKind;

typedef struct Op {
    OpKind kind;
    uint8_t player;
    int32_t amount;
} Op;

typedef struct OpList {
    uint32_t count;
    Op op[OPS_MAX];
} OpList;

typedef struct OpContext {
    uint8_t controller;         /* exposed to the script as ctx.controller */
    uint8_t player_count;       /* 2 or 4 */
    uint32_t capabilities;      /* OPCAP_* bits the effect is allowed to use */
} OpContext;

typedef enum OpsStatus {
    OPS_OK = 0,
    OPS_INVALID_ARGUMENT,   /* null pointer, bad context, or the list is not valid for these life points */
    OPS_SCRIPT_FAILED,      /* the script failed; `script_status` says how; the list is empty */
    OPS_INSTALL_FAILED,
    OPS_JOURNAL_ERROR       /* the journal refused; life points and journal unchanged */
} OpsStatus;

/* Adds the global `ctx` to a fresh sandbox. Once per sandbox. */
OpsStatus ops_install(LuaSandbox *sandbox);

/* Runs a resolve body (any chunk; its return value is ignored) with `ctx` bound to `context`. Collects the proposed operations
 * into `out`. `script_status` (may be NULL) receives the sandbox status; `error` as in luasb_run. */
OpsStatus ops_resolve(LuaSandbox *sandbox, const OpContext *context, const char *text, size_t length,
                      uint32_t instruction_budget, OpList *out, LuaSbStatus *script_status, char *error, size_t error_size);

/* Validates and applies a list. `lp` has `player_count` entries. Gains must stay at or below OPS_LP_MAX; losses stop at 0. */
OpsStatus ops_apply(const OpList *list, Journal *journal, int32_t *lp, uint8_t player_count);

#endif
