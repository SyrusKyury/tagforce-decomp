#include "ai_hidden.h"

#include <string.h>

static AiPlace denied(void)
{
    AiPlace p;
    memset(&p, 0, sizeof p);
    p.status = AIQ_DENIED;
    return p;
}

AiPlace ai_ask_instance(const AiObservation *obs, uint32_t instance)
{
    if (obs == NULL || instance == 0u || obs->view_count > AI_VIEW_MAX_ENTRIES) {
        return denied();
    }
    for (uint32_t i = 0u; i < obs->view_count; i++) {
        const ViewEntry *e = &obs->view[i];
        if (e->instance == instance) {
            AiPlace p;
            memset(&p, 0, sizeof p);
            p.status = AIQ_OK;
            p.player = e->player;
            p.kind = e->kind;
            p.position = e->position;
            p.instance = e->instance;
            return p;
        }
    }
    return denied();
}

AiPlace ai_ask_token(const AiObservation *obs, uint32_t token)
{
    if (obs == NULL || token == 0u || obs->action_count > LEGAL_MAX_CHOICES + 1u) {
        return denied();
    }
    for (uint32_t i = 0u; i < obs->action_count; i++) {
        const LegalAction *a = &obs->action[i];
        if (a->token == token) {
            AiPlace p;
            memset(&p, 0, sizeof p);
            p.status = AIQ_OK;
            p.player = (uint8_t)((token >> 16) & 0xFFu);
            p.kind = (uint8_t)((token >> 8) & 0xFFu);
            p.position = (uint16_t)(token & 0xFFu);
            p.instance = a->visible_instance;
            return p;
        }
    }
    return denied();
}
