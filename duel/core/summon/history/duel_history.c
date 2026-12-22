#include "duel_history.h"

#include <stddef.h>
#include <string.h>

void history_init(SummonHistory *h)
{
    if (h != NULL) {
        memset(h, 0, sizeof *h);
    }
}

HistoryStatus history_record(SummonHistory *h, Journal *journal, const SummonAttempt *attempt, uint32_t instance, uint32_t incarnation,
                             uint8_t player, SummonOrigin origin, uint32_t responsible_effect)
{
    if (h == NULL || journal == NULL || attempt == NULL || instance == 0u || incarnation == 0u || player > 1u ||
        (origin != ORIGIN_DIRECT && origin != ORIGIN_BY_EFFECT) || (origin == ORIGIN_BY_EFFECT) != (responsible_effect != 0u) ||
        (attempt->state != ATT_COMPLETED && attempt->state != ATT_DENIED)) {
        return HISTORY_INVALID_ARGUMENT;
    }
    if (h->count >= HISTORY_MAX) {
        return HISTORY_FULL;
    }
    uint8_t completed = attempt->state == ATT_COMPLETED ? 1u : 0u;
    uint8_t proper = attempt->proper ? 1u : 0u;
    uint32_t packed = attempt->route_window | ((uint32_t)origin << 8) | ((uint32_t)completed << 16) | ((uint32_t)proper << 24);
    if (journal_append(journal, SUMMON_EVENT_KIND, player, instance, packed, NULL) != JOURNAL_OK) {
        return HISTORY_JOURNAL_ERROR;
    }
    SummonRecord *r = &h->rec[h->count++];
    r->instance = instance;
    r->incarnation = incarnation;
    r->route_window = attempt->route_window;
    r->origin = (uint8_t)origin;
    r->responsible_effect = responsible_effect;
    r->completed = completed;
    r->proper = proper;
    r->player = player;
    return HISTORY_OK;
}

const SummonRecord *history_latest(const SummonHistory *h, uint32_t instance, uint32_t incarnation)
{
    if (h == NULL) {
        return NULL;
    }
    for (uint32_t i = h->count; i > 0u; i--) {
        if (h->rec[i - 1u].instance == instance && h->rec[i - 1u].incarnation == incarnation) {
            return &h->rec[i - 1u];
        }
    }
    return NULL;
}

int history_revival_allowed(const SummonHistory *h, uint32_t instance)
{
    if (h == NULL) {
        return 0;
    }
    for (uint32_t i = h->count; i > 0u; i--) {
        const SummonRecord *r = &h->rec[i - 1u];
        if (r->instance == instance) {
            return r->completed && r->proper;
        }
    }
    return 0;
}
