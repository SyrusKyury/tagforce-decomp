/* Validation of a submitted decision against the decision the duel is waiting for.
 *
 * submit_decision carries a decision id, the state revision the player saw and the actor. The duel accepts it only when all
 * three match what it is waiting for; otherwise it is rejected with DECISION_STALE and NOTHING in the duel changes.
 * Checking is read only: this module never mutates the pending decision, so accepting "once" is the caller's job
 * (it clears the pending decision after a successful commit).
 *
 * The reason is reported so a client can tell a stale view (revision), a duplicate or old submission (decision id) and a
 * submission from the wrong player (actor). When several fields differ the first reason in that order wins: actor is
 * checked first, so a wrong player never learns whether its id or revision were right.
 *
 * Threading: no state, no allocation; safe from any thread on distinct data.
 */
#ifndef DUEL_VALIDATE_H
#define DUEL_VALIDATE_H

#include <stdbool.h>
#include <stdint.h>

#include "../ids2/duel_ids2.h"
#include "../teams/duel_teams.h"

/* What the duel is waiting for. `active` is false when no decision is pending. */
typedef struct PendingDecision {
    bool active;
    DecisionId id;
    uint32_t revision;
    PlayerId actor;
} PendingDecision;

/* What a client submitted. */
typedef struct SubmittedDecision {
    DecisionId id;
    uint32_t revision;
    PlayerId actor;
} SubmittedDecision;

typedef enum ValidateStatus {
    VALIDATE_OK = 0,
    VALIDATE_INVALID_ARGUMENT,  /* null pointer or a zero decision id */
    VALIDATE_NO_PENDING,        /* DECISION_STALE: nothing is pending */
    VALIDATE_WRONG_ACTOR,       /* DECISION_STALE: not the player the duel waits for */
    VALIDATE_WRONG_REVISION,    /* DECISION_STALE: the client saw another state revision */
    VALIDATE_WRONG_DECISION     /* DECISION_STALE: another decision id */
} ValidateStatus;

/* Checks `submitted` against `pending`. Pure; never changes either argument. */
ValidateStatus validate_submission(const PendingDecision *pending, const SubmittedDecision *submitted);

/* True for the four statuses that the interface reports as DECISION_STALE. */
bool validate_is_stale(ValidateStatus status);

#endif
