#include "duel_accept.h"

#include <stddef.h>

void accept_init(AcceptSession *session)
{
    if (session == NULL) {
        return;
    }
    core_init(&session->core);
    session->receipts = 0u;
    session->has_last = false;
    session->last.number = 0u;
    session->last.who.id.value = 0u;
    session->last.who.revision = 0u;
    session->last.who.actor.value = 0u;
    session->last.action.kind = 0u;
    session->last.action.param[0] = 0u;
    session->last.action.param[1] = 0u;
    session->last.revision_after = 0u;
}

SubmitStatus accept_open_decision(AcceptSession *session, DecisionId id, PlayerId actor)
{
    if (session == NULL) {
        return SUBMIT_INVALID_ARGUMENT;
    }
    return core_open_decision(&session->core, id, actor);
}

static int same_submission(const Receipt *last, const SubmittedDecision *who, const Action *action)
{
    return last->who.id.value == who->id.value && last->who.revision == who->revision && last->who.actor.value == who->actor.value &&
           last->action.kind == action->kind && last->action.param[0] == action->param[0] &&
           last->action.param[1] == action->param[1];
}

AcceptStatus accept_submit(AcceptSession *session, const SubmittedDecision *who, const Action *action, Receipt *receipt,
                           ValidateStatus *reason)
{
    if (session == NULL || who == NULL || action == NULL) {
        return ACCEPT_INVALID_ARGUMENT;
    }
    ValidateStatus v = VALIDATE_OK;
    if (session->has_last && same_submission(&session->last, who, action) && !session->core.pending.active) {
        if (reason != NULL) {
            *reason = VALIDATE_OK;
        }
        if (receipt != NULL) {
            *receipt = session->last;
        }
        return ACCEPT_DUPLICATE;
    }
    if (session->receipts == UINT32_MAX) {
        return ACCEPT_LIMIT;
    }
    SubmitStatus st = duel_submit(&session->core, who, action, &v);
    if (reason != NULL) {
        *reason = v;
    }
    switch (st) {
    case SUBMIT_OK:
        break;
    case SUBMIT_STALE:
        return ACCEPT_STALE;
    case SUBMIT_JOURNAL_ERROR:
        return ACCEPT_JOURNAL_ERROR;
    case SUBMIT_REVISION_LIMIT:
        return ACCEPT_LIMIT;
    case SUBMIT_INVALID_ARGUMENT:
    default:
        return ACCEPT_INVALID_ARGUMENT;
    }
    session->receipts += 1u;
    session->last.number = session->receipts;
    session->last.who = *who;
    session->last.action = *action;
    session->last.revision_after = session->core.revision;
    session->has_last = true;
    if (receipt != NULL) {
        *receipt = session->last;
    }
    return ACCEPT_OK;
}
