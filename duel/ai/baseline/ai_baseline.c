#include "ai_baseline.h"

#include <stddef.h>

static uint32_t non_decline_count(const LegalList *list)
{
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < list->count; i++) {
        n += list->action[i].kind != LEGAL_KIND_DECLINE;
    }
    return n;
}

AiStatus ai_choose_first(const LegalList *list, uint32_t *index)
{
    if (list == NULL || index == NULL || list->count == 0u || list->count > LEGAL_MAX_CHOICES + 1u) {
        return AI_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < list->count; i++) {
        if (list->action[i].kind != LEGAL_KIND_DECLINE) {
            *index = i;
            return AI_OK;
        }
    }
    *index = list->action[0].index;     /* only a decline is legal */
    return AI_OK;
}

AiStatus ai_choose_seeded(const LegalList *list, DuelRng *ai_rng, uint32_t *index)
{
    if (list == NULL || ai_rng == NULL || index == NULL || list->count == 0u || list->count > LEGAL_MAX_CHOICES + 1u) {
        return AI_INVALID_ARGUMENT;
    }
    uint32_t options = non_decline_count(list);
    if (options == 0u) {
        *index = list->action[0].index;
        return AI_OK;
    }
    uint32_t pick = 0u;
    if (options > 1u && rng_below(ai_rng, options, &pick) != RNG_OK) {
        return AI_RNG_ERROR;
    }
    for (uint32_t i = 0u; i < list->count; i++) {
        if (list->action[i].kind != LEGAL_KIND_DECLINE) {
            if (pick == 0u) {
                *index = i;
                return AI_OK;
            }
            pick--;
        }
    }
    return AI_INVALID_ARGUMENT;         /* not reachable: pick < options */
}
