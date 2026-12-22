#include "duel_actions.h"

#include <stddef.h>

void core_init(DuelCore *core)
{
    if (core == NULL) {
        return;
    }
    journal_init(&core->journal);
    core->pending.active = false;
    core->pending.id.value = 0u;
    core->pending.revision = 0u;
    core->pending.actor.value = 0u;
    core->revision = 0u;
}

SubmitStatus core_check_decision(const DuelCore *core, DecisionId id)
{
    if (core == NULL || !decision_id_valid(id) || core->pending.active) {
        return SUBMIT_INVALID_ARGUMENT;
    }
    /* Opening and submitting each advance the revision once. */
    if (core->revision >= UINT32_MAX - 1u) {
        return SUBMIT_REVISION_LIMIT;
    }
    const Journal *journal = &core->journal;
    if (journal->committed + journal->staged >= JOURNAL_CAPACITY || journal->ids.last == UINT32_MAX) {
        return SUBMIT_JOURNAL_ERROR;
    }
    return SUBMIT_OK;
}

SubmitStatus core_open_decision(DuelCore *core, DecisionId id, PlayerId actor)
{
    SubmitStatus status = core_check_decision(core, id);
    if (status != SUBMIT_OK) {
        return status;
    }
    core->revision += 1u;
    core->pending.active = true;
    core->pending.id = id;
    core->pending.revision = core->revision;
    core->pending.actor = actor;
    return SUBMIT_OK;
}

SubmitStatus duel_submit(DuelCore *core, const SubmittedDecision *who, const Action *action, ValidateStatus *reason)
{
    if (core == NULL || who == NULL || action == NULL) {
        return SUBMIT_INVALID_ARGUMENT;
    }
    ValidateStatus v = validate_submission(&core->pending, who);
    if (reason != NULL) {
        *reason = v;
    }
    if (v == VALIDATE_INVALID_ARGUMENT) {
        return SUBMIT_INVALID_ARGUMENT;
    }
    if (validate_is_stale(v)) {
        return SUBMIT_STALE;
    }
    if (core->revision == UINT32_MAX) {
        return SUBMIT_REVISION_LIMIT;
    }
    if (journal_begin(&core->journal) != JOURNAL_OK) {
        return SUBMIT_JOURNAL_ERROR;
    }
    if (journal_append(&core->journal, (uint16_t)ACTION_EVENT_KIND, who->actor.value, who->id.value, action->kind, NULL) != JOURNAL_OK) {
        journal_discard(&core->journal);
        return SUBMIT_JOURNAL_ERROR;
    }
    if (journal_commit(&core->journal) != JOURNAL_OK) {
        journal_discard(&core->journal);
        return SUBMIT_JOURNAL_ERROR;
    }
    core->revision += 1u;
    core->pending.active = false;
    core->pending.id.value = 0u;            /* an inactive decision is all zero: checkpoint_restore requires it (U-W11I-1) */
    core->pending.revision = 0u;
    core->pending.actor.value = 0u;
    return SUBMIT_OK;
}
