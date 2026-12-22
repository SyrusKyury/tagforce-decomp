#include "ai_legal.h"

#include <string.h>

#include "../../core/state/views/duel_views.h"

/* player (2 bits), zone kind (4 bits), position (8 bits) and a marker bit so a token is never zero. */
static uint32_t token_of(ZoneId zone, uint32_t position)
{
    return 0x80000000u | ((uint32_t)zone.player << 16) | ((uint32_t)zone.kind << 8) | (position & 0xFFu);
}

static int before(const LegalAction *a, const LegalAction *b)
{
    if (a->kind != b->kind) {
        return a->kind < b->kind;
    }
    if (a->token != b->token) {
        return a->token < b->token;
    }
    return a->amount < b->amount;
}

static int same(const LegalAction *a, const LegalAction *b)
{
    return a->kind == b->kind && a->token == b->token && a->amount == b->amount;
}

static uint32_t position_of(const ZoneTable *table, InstanceId instance, ZoneId zone)
{
    uint32_t span = zones_is_slot_zone((ZoneKind)zone.kind) ? zones_capacity((ZoneKind)zone.kind) : table->count[zone.player][zone.kind];
    for (uint32_t pos = 0u; pos < span; pos++) {
        if (table->item[zone.player][zone.kind][pos] == instance.value) {
            return pos;
        }
    }
    return 0u;
}

LegalStatus legal_build(const PendingDecision *pending, const DecisionRequest *request, const ZoneTable *table,
                        PlayerId viewer, LegalList *list)
{
    if (list != NULL) {
        list->count = 0u;
    }
    if (pending == NULL || request == NULL || table == NULL || list == NULL || request->count > LEGAL_MAX_CHOICES) {
        return LEGAL_INVALID_ARGUMENT;
    }
    if (!pending->active || pending->id.value != request->id.value || pending->revision != request->revision ||
        pending->actor.value != request->actor.value) {
        return LEGAL_STALE;
    }
    if (viewer.value != pending->actor.value) {
        return LEGAL_NOT_ACTOR;
    }
    LegalAction work[LEGAL_MAX_CHOICES];
    uint32_t src[LEGAL_MAX_CHOICES];
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < request->count; i++) {
        const Choice *c = &request->choice[i];
        if (c->kind == LEGAL_KIND_DECLINE) {
            return LEGAL_INVALID_ARGUMENT;
        }
        LegalAction a;
        memset(&a, 0, sizeof a);        /* padding included: lists are compared bytewise */
        a.kind = c->kind;
        a.amount = c->amount;
        if (c->instance != 0u) {
            InstanceId inst = {c->instance};
            ZoneId zone = {0u, 0u};
            if (zones_locate(table, inst, &zone) != ZONES_OK) {
                return LEGAL_UNKNOWN_CARD;
            }
            a.token = token_of(zone, position_of(table, inst, zone));
            a.visible_instance = view_can_see(viewer.value, zone.player, (ZoneKind)zone.kind) ? c->instance : 0u;
        }
        /* insertion sort by (kind, token, amount); an exact duplicate is dropped */
        uint32_t at = n;
        int dup = 0;
        while (at > 0u && before(&a, &work[at - 1u])) {
            at--;
        }
        if (at > 0u && same(&a, &work[at - 1u])) {
            dup = 1;
        }
        if (!dup) {
            for (uint32_t k = n; k > at; k--) {
                work[k] = work[k - 1u];
                src[k] = src[k - 1u];
            }
            work[at] = a;
            src[at] = i;
            n++;
        }
    }
    for (uint32_t i = 0u; i < n; i++) {
        list->action[i] = work[i];
        list->action[i].index = i;
        list->source[i] = src[i];
    }
    if (request->optional) {
        LegalAction d;
        memset(&d, 0, sizeof d);
        d.index = n;
        d.kind = LEGAL_KIND_DECLINE;
        list->action[n] = d;
        list->source[n] = LEGAL_NO_SOURCE;
        n++;
    }
    if (n == 0u) {
        return LEGAL_NO_ACTIONS;
    }
    list->count = n;
    return LEGAL_OK;
}

LegalStatus legal_to_action(const DecisionRequest *request, const LegalList *list, uint32_t index, Action *out)
{
    if (request == NULL || list == NULL || out == NULL || index >= list->count) {
        return LEGAL_INVALID_ARGUMENT;
    }
    if (list->source[index] == LEGAL_NO_SOURCE) {
        out->kind = LEGAL_KIND_DECLINE;
        out->param[0] = 0u;
        out->param[1] = 0u;
        return LEGAL_OK;
    }
    if (list->source[index] >= request->count) {
        return LEGAL_INVALID_ARGUMENT;
    }
    const Choice *c = &request->choice[list->source[index]];
    out->kind = c->kind;
    out->param[0] = c->instance;
    out->param[1] = c->amount;
    return LEGAL_OK;
}
