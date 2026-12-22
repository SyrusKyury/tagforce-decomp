/* A headless turn: the phase sequence of a turn run by duel_advance, with scripted answers instead of a client.
 *
 * Phases in order: DRAW, STANDBY, MAIN1, BATTLE, MAIN2, END. Each phase entry is one rule step that appends one journal event
 * (kind TURN_EVENT_PHASE: value0 = turn number, value1 = phase | player << 8). DRAW also draws one random number below
 * TURN_DECK_SIZE through the recorded generator (the stand-in for a deck position; real draws belong to the zones layer).
 * MAIN1 and MAIN2 ask the turn player for a decision (ids TURN_DECISION_MAIN1 / MAIN2): answer kind TURN_ANSWER_NEXT goes on to
 * the next phase, TURN_ANSWER_END_TURN jumps to END. BATTLE has no decision yet (no attackers exist in this layer: unknown
 * U-W05K-1, the battle decision comes with the rules layer). END passes the turn to the other player; the duel finishes
 * after `max_turns` turns.
 *
 * turn_play runs a whole duel headlessly: advance, answer each open decision from the script, repeat. Answers beyond the script
 * default to END_TURN. The same seed, turn count and script always give the same journal and digest (that is the contract).
 * A wrong actor or revision is not possible here (the answers are built from the open decision); a client path is duel_submit.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_TURN_H
#define DUEL_TURN_H

#include <stdint.h>

#include "../pending/duel_advance.h"

#define TURN_EVENT_PHASE ((uint16_t)JOURNAL_KIND_PHASE)
#define TURN_DECK_SIZE 40u
#define TURN_DECISION_MAIN1 1u
#define TURN_DECISION_MAIN2 2u
#define TURN_ANSWER_NEXT 1u
#define TURN_ANSWER_END_TURN 2u

typedef enum TurnPhase {
    PHASE_DRAW = 0,
    PHASE_STANDBY,
    PHASE_MAIN1,
    PHASE_BATTLE,
    PHASE_MAIN2,
    PHASE_END,
    PHASE_COUNT
} TurnPhase;

typedef struct TurnState {
    uint32_t turn;          /* 1-based */
    uint8_t player;         /* the turn player, 0 or 1 */
    uint8_t phase;          /* the phase the next step enters */
    uint32_t max_turns;
} TurnState;

typedef enum TurnStatus {
    TURN_OK = 0,
    TURN_INVALID_ARGUMENT,
    TURN_ADVANCE_FAILED,    /* the advance faulted or the decision could not be submitted */
    TURN_STEP_LIMIT         /* the safety bound on loop rounds was hit */
} TurnStatus;

typedef struct TurnResult {
    uint32_t events;        /* journal events */
    uint32_t turns;         /* turns completed */
    uint32_t digest;        /* FNV-1a over every journal event */
} TurnResult;

void turn_state_init(TurnState *ts, uint32_t max_turns);

/* The rule step for duel_advance; `ctx->user` is a TurnState. */
StepResult turn_rule(StepContext *ctx, RuleOutput *out);

/* Stable digest of a journal. */
uint32_t turn_digest(const Journal *journal);

/* Plays a whole duel of `max_turns` turns from `seed`; `answers[i]` answers the i-th decision (kind 1 or 2). */
TurnStatus turn_play(uint64_t seed, uint32_t max_turns, const uint8_t *answers, uint32_t answer_count, DuelCore *core,
                     TurnResult *result);

#endif
