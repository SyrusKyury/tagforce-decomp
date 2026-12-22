#include "lua_failure.h"

#include <string.h>

static int cost_is_payable(const OpList *list, const int32_t *lp, uint8_t player_count)
{
    int64_t owed[OPS_PLAYERS_MAX] = {0, 0, 0, 0};
    for (uint32_t i = 0u; i < list->count; i++) {
        const Op *op = &list->op[i];
        if (op->kind != OP_LOSE_LP || op->player >= player_count) {
            return 0;
        }
        owed[op->player] += op->amount;
    }
    for (uint8_t p = 0u; p < player_count; p++) {
        if (owed[p] > lp[p]) {
            return 0;
        }
    }
    return 1;
}

EffectOutcome effect_run(LuaSandbox *sandbox, const OpContext *context, const EffectScripts *scripts, Journal *journal,
                         int32_t *lp, uint32_t instruction_budget, EffectReport *report)
{
    EffectReport local;
    EffectReport *rep = report != NULL ? report : &local;
    memset(rep, 0, sizeof *rep);
    rep->script_status = LUASB_OK;
    if (sandbox == NULL || context == NULL || scripts == NULL || journal == NULL || lp == NULL || scripts->resolve == NULL ||
        (scripts->cost == NULL && scripts->cost_length != 0u) || journal->open) {
        return EFFECT_INVALID_ARGUMENT;
    }
    OpList list;
    if (scripts->cost != NULL) {
        rep->phase_status = ops_resolve(sandbox, context, scripts->cost, scripts->cost_length, instruction_budget, &list,
                                        &rep->script_status, rep->error, sizeof rep->error);
        if (rep->phase_status != OPS_OK) {
            return rep->phase_status == OPS_INVALID_ARGUMENT ? EFFECT_INVALID_ARGUMENT : EFFECT_COST_FAILED;
        }
        if (!cost_is_payable(&list, lp, context->player_count)) {
            rep->phase_status = OPS_INVALID_ARGUMENT;
            return EFFECT_COST_FAILED;
        }
        uint32_t before = journal_count(journal);
        rep->phase_status = ops_apply(&list, journal, lp, context->player_count);
        if (rep->phase_status != OPS_OK) {
            return EFFECT_COST_FAILED;
        }
        rep->cost_events = journal_count(journal) - before;
    }
    rep->phase_status = ops_resolve(sandbox, context, scripts->resolve, scripts->resolve_length, instruction_budget, &list,
                                    &rep->script_status, rep->error, sizeof rep->error);
    if (rep->phase_status != OPS_OK) {
        return EFFECT_RESOLVE_FAILED;
    }
    uint32_t before = journal_count(journal);
    rep->phase_status = ops_apply(&list, journal, lp, context->player_count);
    if (rep->phase_status != OPS_OK) {
        return EFFECT_RESOLVE_FAILED;
    }
    rep->resolve_events = journal_count(journal) - before;
    return EFFECT_RESOLVED;
}
