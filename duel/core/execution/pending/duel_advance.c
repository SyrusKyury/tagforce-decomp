#include "duel_advance.h"

#include <stddef.h>

typedef struct Adapter {
    RuleFn rule;
    void *user;
    const DuelCore *core;
    RuleOutput out;
} Adapter;

/* Runs the rule and refuses, inside the transaction, an output the core could not apply, so the step rolls back whole. */
static StepResult adapt(StepContext *ctx)
{
    Adapter *a = (Adapter *)ctx->user;
    ctx->user = a->user;
    a->out.next = RULE_CONTINUE;
    StepResult r = a->rule(ctx, &a->out);
    if (r != STEP_DONE) {
        return r;
    }
    if (a->out.next == RULE_NEED_DECISION && (!decision_id_valid(a->out.decision) || a->core->revision == UINT32_MAX)) {
        return STEP_FAULT;
    }
    if (a->out.next != RULE_CONTINUE && a->out.next != RULE_NEED_DECISION && a->out.next != RULE_FINISHED) {
        return STEP_FAULT;
    }
    return STEP_DONE;
}

AdvanceStatus duel_advance(DuelCore *core, DuelRng *rng, RuleFn rule, void *user, uint32_t max_steps, AdvanceReport *report)
{
    if (report != NULL) {
        report->steps = 0u;
        report->fault = STEP_DONE;
    }
    if (core == NULL || rng == NULL || rule == NULL || max_steps == 0u) {
        return ADVANCE_INVALID_ARGUMENT;
    }
    if (core->pending.active) {
        return ADVANCE_DECISION_PENDING;
    }
    for (uint32_t done = 0u; done < max_steps; done++) {
        Adapter a = {rule, user, core, {RULE_CONTINUE, {0u}, {0u}}};
        StepResult r = duel_step_run(rng, &core->journal, adapt, &a, 0u);
        if (r != STEP_DONE) {
            if (report != NULL) {
                report->fault = r;
            }
            return ADVANCE_FAULT;
        }
        if (report != NULL) {
            report->steps = done + 1u;
        }
        if (a.out.next == RULE_FINISHED) {
            return ADVANCE_FINISHED;
        }
        if (a.out.next == RULE_NEED_DECISION) {
            /* validated inside the step, so this cannot fail */
            return core_open_decision(core, a.out.decision, a.out.actor) == SUBMIT_OK ? ADVANCE_DECISION_PENDING : ADVANCE_FAULT;
        }
    }
    return ADVANCE_YIELDED;
}
