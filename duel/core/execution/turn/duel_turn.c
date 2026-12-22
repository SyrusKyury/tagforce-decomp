#include "duel_turn.h"

#include <stddef.h>

void turn_state_init(TurnState *ts, uint32_t max_turns)
{
    if (ts == NULL) {
        return;
    }
    ts->turn = 1u;
    ts->player = 0u;
    ts->phase = PHASE_DRAW;
    ts->max_turns = max_turns;
}

StepResult turn_rule(StepContext *ctx, RuleOutput *out)
{
    TurnState *ts;
    uint32_t phase;
    uint32_t die = 0u;
    StepResult r;
    if (ctx == NULL || out == NULL || ctx->user == NULL) {
        return STEP_FAULT;
    }
    ts = (TurnState *)ctx->user;
    phase = ts->phase;
    if (phase >= PHASE_COUNT || ts->turn == 0u || ts->player > 1u) {
        return STEP_FAULT;
    }
    if (phase == PHASE_DRAW) {
        r = step_draw(ctx, TURN_DECK_SIZE, &die);
        if (r != STEP_DONE) {
            return r;
        }
    }
    if (journal_append(ctx->journal, TURN_EVENT_PHASE, ts->player, ts->turn, phase | ((uint32_t)ts->player << 8), NULL) !=
        JOURNAL_OK) {
        return STEP_DRAW_REFUSED;
    }
    /* The state changes only after every append and draw succeeded, so a rolled back step leaves it untouched. */
    out->next = RULE_CONTINUE;
    if (phase == PHASE_MAIN1 || phase == PHASE_MAIN2) {
        out->next = RULE_NEED_DECISION;
        out->decision.value = (phase == PHASE_MAIN1) ? TURN_DECISION_MAIN1 : TURN_DECISION_MAIN2;
        out->actor.value = ts->player;
        ts->phase = (uint8_t)(phase + 1u);
        return STEP_DONE;
    }
    if (phase == PHASE_END) {
        if (ts->turn >= ts->max_turns) {
            out->next = RULE_FINISHED;
            return STEP_DONE;
        }
        ts->turn += 1u;
        ts->player = (uint8_t)(1u - ts->player);
        ts->phase = PHASE_DRAW;
        return STEP_DONE;
    }
    ts->phase = (uint8_t)(phase + 1u);
    return STEP_DONE;
}

uint32_t turn_digest(const Journal *journal)
{
    uint32_t d = 2166136261u;
    uint32_t i;
    uint32_t k;
    if (journal == NULL) {
        return 0u;
    }
    for (i = 0u; i < journal_count(journal); i++) {
        JournalEvent e;
        uint32_t w[4];
        if (journal_get(journal, i, &e) != JOURNAL_OK) {
            return 0u;
        }
        w[0] = e.id.value;
        w[1] = e.kind;
        w[2] = e.value[0];
        w[3] = e.value[1];
        for (k = 0u; k < 4u; k++) {
            uint32_t b;
            for (b = 0u; b < 4u; b++) {
                d ^= (w[k] >> (8u * b)) & 0xFFu;
                d *= 16777619u;
            }
        }
    }
    return d;
}

TurnStatus turn_play(uint64_t seed, uint32_t max_turns, const uint8_t *answers, uint32_t answer_count, DuelCore *core,
                     TurnResult *result)
{
    DuelRng rng;
    TurnState ts;
    uint32_t used = 0u;
    uint32_t rounds;
    if (core == NULL || result == NULL || max_turns == 0u || max_turns > 100u || (answers == NULL && answer_count > 0u)) {
        return TURN_INVALID_ARGUMENT;
    }
    core_init(core);
    if (rng_init(&rng, seed) != RNG_OK) {
        return TURN_INVALID_ARGUMENT;
    }
    turn_state_init(&ts, max_turns);
    result->events = 0u;
    result->turns = 0u;
    result->digest = 0u;
    for (rounds = 0u; rounds < max_turns * 8u + 8u; rounds++) {
        AdvanceStatus st = duel_advance(core, &rng, turn_rule, &ts, 64u, NULL);
        if (st == ADVANCE_FINISHED) {
            result->events = journal_count(&core->journal);
            result->turns = ts.turn;
            result->digest = turn_digest(&core->journal);
            return TURN_OK;
        }
        if (st == ADVANCE_DECISION_PENDING) {
            SubmittedDecision who;
            Action act;
            uint8_t kind = TURN_ANSWER_END_TURN;
            if (used < answer_count) {
                kind = answers[used];
            }
            used++;
            if (kind != TURN_ANSWER_NEXT && kind != TURN_ANSWER_END_TURN) {
                return TURN_INVALID_ARGUMENT;
            }
            who.id = core->pending.id;
            who.revision = core->pending.revision;
            who.actor = core->pending.actor;
            act.kind = kind;
            act.param[0] = 0u;
            act.param[1] = 0u;
            if (duel_submit(core, &who, &act, NULL) != SUBMIT_OK) {
                return TURN_ADVANCE_FAILED;
            }
            if (kind == TURN_ANSWER_END_TURN) {
                ts.phase = PHASE_END;
            }
            continue;
        }
        if (st == ADVANCE_YIELDED) {
            continue;
        }
        return TURN_ADVANCE_FAILED;
    }
    return TURN_STEP_LIMIT;
}
