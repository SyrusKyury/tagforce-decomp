#include "duel_fault.h"

#include <stddef.h>

StepResult step_draw(StepContext *ctx, uint32_t bound, uint32_t *out)
{
    if (ctx == NULL) {
        return STEP_DRAW_REFUSED;
    }
    if (ctx->draw_error != STEP_DONE) {
        return ctx->draw_error;
    }
    if (rngrec_draw_below(ctx->rng, ctx->journal, bound, out) != RNGREC_OK) {
        ctx->draw_error = STEP_DRAW_REFUSED;
        return ctx->draw_error;
    }
    ctx->draws += 1u;
    if (ctx->fail_after_draws != 0u && ctx->draws >= ctx->fail_after_draws) {
        ctx->draw_error = STEP_FAULT_INJECTED;
    }
    return ctx->draw_error;
}

StepResult duel_step_run(DuelRng *rng, Journal *journal, StepFn step, void *user, uint32_t fail_after_draws)
{
    if (rng == NULL || journal == NULL || step == NULL) {
        return STEP_BAD_ARGUMENT;
    }
    uint32_t saved_cursor = rng->cursor;
    if (journal_begin(journal) != JOURNAL_OK) {
        return STEP_DRAW_REFUSED;
    }
    StepContext ctx = {rng, journal, 0u, fail_after_draws, user, STEP_DONE};
    StepResult r = step(&ctx);
    if (ctx.draw_error != STEP_DONE) {
        r = ctx.draw_error;
    }
    if (r == STEP_DONE) {
        if (journal_commit(journal) == JOURNAL_OK) {
            return STEP_DONE;
        }
        r = STEP_DRAW_REFUSED;
    }
    journal_discard(journal);
    rng_seek(rng, saved_cursor);
    return r;
}
