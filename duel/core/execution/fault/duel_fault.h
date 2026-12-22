/* A step of the duel that either commits completely or leaves no trace, even when it fails after taking random draws.
 *
 * duel_step_run wraps a step function. Before the step it records the RNG cursor and opens a journal transaction; the step
 * draws and appends through a StepContext. If the step returns anything but STEP_DONE (a rule fault, an injected fault, a
 * refused draw) the transaction is discarded and the RNG cursor is put back, so the journal, the event numbering and the
 * generator are exactly as before the step. A failed draw also forces rollback even if the callback ignores its result.
 *
 * Fault injection: StepContext carries `fail_after_draws`. The call completing draw N returns
 * STEP_FAULT_INJECTED. Zero means no injection. This makes "fail right after the draw" testable
 * without a debugger or a special build.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_FAULT_H
#define DUEL_FAULT_H

#include <stdint.h>

#include "../rng/duel_rng.h"
#include "../journal/duel_journal.h"
#include "../rng-cursor/duel_rngrec.h"

typedef enum StepResult {
    STEP_DONE = 0,
    STEP_FAULT,                 /* the step itself decided to fail */
    STEP_FAULT_INJECTED,        /* the harness injected a failure */
    STEP_DRAW_REFUSED,          /* the generator or journal refused a draw */
    STEP_BAD_ARGUMENT           /* returned by duel_step_run only: null pointer */
} StepResult;

typedef struct StepContext {
    DuelRng *rng;
    Journal *journal;
    uint32_t draws;             /* draws taken by the current step */
    uint32_t fail_after_draws;  /* 0 = never; n = fail on the n-th draw */
    void *user;                 /* the step's own data */
    StepResult draw_error;      /* first draw failure, owned by the step runner */
} StepContext;

typedef StepResult (*StepFn)(StepContext *ctx);

/* A recorded draw below `bound`. Returns STEP_DONE, STEP_FAULT_INJECTED or STEP_DRAW_REFUSED. */
StepResult step_draw(StepContext *ctx, uint32_t bound, uint32_t *out);

/* Runs `step`. The first draw error takes precedence over the callback result. Only STEP_DONE commits. */
StepResult duel_step_run(DuelRng *rng, Journal *journal, StepFn step, void *user, uint32_t fail_after_draws);

#endif
