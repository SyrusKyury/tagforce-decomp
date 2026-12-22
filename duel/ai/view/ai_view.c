#include "ai_view.h"

#include <string.h>

AiViewStatus ai_observe(const PendingDecision *pending, const DecisionRequest *request, const ZoneTable *table,
                        const TeamLayout *layout, PlayerId viewer, AiObservation *obs, LegalList *host_list)
{
    if (obs == NULL) {
        return AIVIEW_INVALID_ARGUMENT;
    }
    memset(obs, 0, sizeof *obs);
    if (pending == NULL || request == NULL || table == NULL || layout == NULL) {
        return AIVIEW_INVALID_ARGUMENT;
    }
    LegalList list;
    memset(&list, 0, sizeof list);
    LegalStatus ls = legal_build(pending, request, table, viewer, &list);
    if (ls != LEGAL_OK) {
        memset(obs, 0, sizeof *obs);
        switch (ls) {
        case LEGAL_NOT_ACTOR:
            return AIVIEW_NOT_ACTOR;
        case LEGAL_STALE:
            return AIVIEW_STALE;
        case LEGAL_NO_ACTIONS:
            return AIVIEW_NO_ACTIONS;
        case LEGAL_UNKNOWN_CARD:
            return AIVIEW_BAD_STATE;
        case LEGAL_OK:
        case LEGAL_INVALID_ARGUMENT:
        default:
            return AIVIEW_INVALID_ARGUMENT;
        }
    }
    obs->action_count = list.count;
    memcpy(obs->action, list.action, list.count * sizeof list.action[0]);
    size_t need = 0u;
    ViewStatus vs = view_build(table, layout, viewer.value, obs->view, AI_VIEW_MAX_ENTRIES, &need);
    if (vs != VIEW_OK) {
        memset(obs, 0, sizeof *obs);
        return vs == VIEW_BUFFER_TOO_SMALL ? AIVIEW_INVALID_ARGUMENT : AIVIEW_BAD_STATE;
    }
    if (host_list != NULL) {
        *host_list = list;
    }
    obs->view_count = (uint32_t)need;
    obs->self = viewer.value;
    obs->revision = pending->revision;
    return AIVIEW_OK;
}

static void public_list(const AiObservation *obs, LegalList *out)
{
    memset(out, 0, sizeof *out);
    out->count = obs->action_count <= LEGAL_MAX_CHOICES + 1u ? obs->action_count : LEGAL_MAX_CHOICES + 2u;
    memcpy(out->action, obs->action, sizeof obs->action);
}

AiStatus ai_decide_first(const AiObservation *obs, uint32_t *index)
{
    if (obs == NULL) {
        return AI_INVALID_ARGUMENT;
    }
    LegalList list;
    public_list(obs, &list);
    return ai_choose_first(&list, index);
}

AiStatus ai_decide_seeded(const AiObservation *obs, DuelRng *ai_rng, uint32_t *index)
{
    if (obs == NULL) {
        return AI_INVALID_ARGUMENT;
    }
    LegalList list;
    public_list(obs, &list);
    return ai_choose_seeded(&list, ai_rng, index);
}
