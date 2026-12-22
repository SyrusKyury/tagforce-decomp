/* One effect activation in two committed phases: pay the cost, then resolve (spec: "A normal negation does not refund an
 * already committed cost. An invalid command from Lua rolls back its open transition").
 *
 *   cost phase     a script that proposes only lose_lp operations. They must be payable (no player loses more than they have) and
 *                  are then applied and committed to the journal. A cost that fails, is not payable or contains a gain changes nothing and
 *                  the effect is not activated.
 *   resolve phase  a script that proposes operations. It is applied only if the script succeeded AND the whole list is valid
 *                  against the life points as they are after the cost. Any failure here discards the proposed operations; the
 *                  cost stays paid and committed.
 *
 * Each script runs at most once: a failure is reported, never retried. On every outcome the journal holds only whole committed
 * transactions and no transaction is left open.
 */
#ifndef LUA_FAILURE_H
#define LUA_FAILURE_H

#include <stddef.h>
#include <stdint.h>

#include "../operations/lua_operations.h"

typedef enum EffectOutcome {
    EFFECT_RESOLVED = 0,        /* cost paid and resolution applied */
    EFFECT_COST_FAILED,         /* nothing changed */
    EFFECT_RESOLVE_FAILED,      /* the cost stays paid; the resolution changed nothing */
    EFFECT_INVALID_ARGUMENT
} EffectOutcome;

typedef struct EffectScripts {
    const char *cost;           /* may be NULL: an effect without cost */
    size_t cost_length;
    const char *resolve;
    size_t resolve_length;
} EffectScripts;

typedef struct EffectReport {
    OpsStatus phase_status;     /* status of the failing phase, OPS_OK when resolved */
    LuaSbStatus script_status;  /* sandbox status of the failing phase */
    uint32_t cost_events;       /* journal events the cost committed */
    uint32_t resolve_events;    /* journal events the resolution committed */
    char error[160];            /* the script's error text, terminated */
} EffectReport;

/* `sandbox` must have ops_install done. `lp` has context->player_count entries. `report` may be NULL. */
EffectOutcome effect_run(LuaSandbox *sandbox, const OpContext *context, const EffectScripts *scripts, Journal *journal,
                         int32_t *lp, uint32_t instruction_budget, EffectReport *report);

#endif
