/* The bounded advance: the duel runs rule steps until it needs a player, finishes, or has used its step allowance.
 *
 * A rule step is a function that appends events and draws through a StepContext (see ../fault) and reports what comes next:
 * continue, wait for a decision, or finished. duel_advance runs each step through duel_step_run, so a step either commits
 * completely or leaves no trace. After a step that asks for a decision the decision is opened (revision + 1) in the same call.
 *
 * Yielding: at most `max_steps` steps run per call; then the call returns ADVANCE_YIELDED with a committed, consistent state,
 * and calling again continues exactly where it stopped. Advancing in chunks of any size gives the same journal as advancing at
 * once (the tests compare). A duel with an open decision does not advance: the call returns ADVANCE_DECISION_PENDING and runs
 * nothing, so only duel_submit moves it on.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_ADVANCE_H
#define DUEL_ADVANCE_H

#include <stdint.h>

#include "../actions/duel_actions.h"
#include "../fault/duel_fault.h"

typedef enum RuleNext {
    RULE_CONTINUE = 0,      /* another step follows */
    RULE_NEED_DECISION,     /* the duel waits for `actor` to answer `decision` */
    RULE_FINISHED           /* nothing more to run */
} RuleNext;

typedef struct RuleOutput {
    RuleNext next;
    DecisionId decision;    /* used with RULE_NEED_DECISION; must be valid */
    PlayerId actor;         /* used with RULE_NEED_DECISION */
} RuleOutput;

/* One rule step. Returns STEP_DONE to commit; fills `out`. Draws go through step_draw. */
typedef StepResult (*RuleFn)(StepContext *ctx, RuleOutput *out);

typedef enum AdvanceStatus {
    ADVANCE_FINISHED = 0,
    ADVANCE_DECISION_PENDING,   /* a decision is open (before the call or opened by it) */
    ADVANCE_YIELDED,            /* the step allowance ran out; call again */
    ADVANCE_FAULT,              /* a step failed and was rolled back; see `fault` */
    ADVANCE_INVALID_ARGUMENT    /* null pointer, zero allowance */
} AdvanceStatus;

typedef struct AdvanceReport {
    uint32_t steps;             /* steps committed by this call */
    StepResult fault;           /* the failing step's result when status is ADVANCE_FAULT, else STEP_DONE */
} AdvanceReport;

/* Runs up to `max_steps` steps. `report` may be NULL. A fault leaves the journal, the RNG cursor, the revision and the open
 * decision as before the failing step; earlier steps of the same call stay committed. */
AdvanceStatus duel_advance(DuelCore *core, DuelRng *rng, RuleFn rule, void *user, uint32_t max_steps, AdvanceReport *report);

#endif
