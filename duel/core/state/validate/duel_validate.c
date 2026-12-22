#include "duel_validate.h"

#include <stddef.h>

ValidateStatus validate_submission(const PendingDecision *pending, const SubmittedDecision *submitted)
{
    if (pending == NULL || submitted == NULL || !decision_id_valid(submitted->id)) {
        return VALIDATE_INVALID_ARGUMENT;
    }
    if (!pending->active) {
        return VALIDATE_NO_PENDING;
    }
    if (pending->actor.value != submitted->actor.value) {
        return VALIDATE_WRONG_ACTOR;
    }
    if (pending->revision != submitted->revision) {
        return VALIDATE_WRONG_REVISION;
    }
    if (!decision_id_equal(pending->id, submitted->id)) {
        return VALIDATE_WRONG_DECISION;
    }
    return VALIDATE_OK;
}

bool validate_is_stale(ValidateStatus status)
{
    return status == VALIDATE_NO_PENDING || status == VALIDATE_WRONG_ACTOR || status == VALIDATE_WRONG_REVISION ||
           status == VALIDATE_WRONG_DECISION;
}
