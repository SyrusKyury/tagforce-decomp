#include "duel_rebind.h"

#include <stddef.h>
#include <string.h>

RebindStatus rebind_open(RebindQueue *q, const Manifest *active)
{
    ProviderSession probe;
    if (q == NULL || active == NULL || prov_session_open(&probe, active) != PROV_OK) {
        return REBIND_INVALID_ARGUMENT;
    }
    memset(q, 0, sizeof *q);
    q->active = *active;
    return REBIND_OK;
}

RebindStatus rebind_request(RebindQueue *q, const Claim *claim, const Chain *chain)
{
    uint32_t i;
    if (q == NULL || claim == NULL || claim->claimant == 0u || q->count > PROV_MAX) {
        return REBIND_INVALID_ARGUMENT;
    }
    for (i = 0u; i < q->count; i++) {
        if (q->entry[i].claim.claimant == claim->claimant) {
            return REBIND_DUPLICATE_CLAIMANT;
        }
    }
    if (q->count == PROV_MAX) {
        return REBIND_FULL;
    }
    q->entry[q->count].claim = *claim;
    q->entry[q->count].state = REBIND_PENDING;
    q->entry[q->count].reason = 0u;
    q->entry[q->count].chain_state = chain != NULL ? (uint32_t)chain->state : (uint32_t)CHAIN_IDLE;
    q->count++;
    return REBIND_OK;
}

uint32_t rebind_pending_count(const RebindQueue *q)
{
    uint32_t i;
    uint32_t n = 0u;
    if (q == NULL || q->count > PROV_MAX) {
        return 0u;
    }
    for (i = 0u; i < q->count; i++) {
        if (q->entry[i].state == REBIND_PENDING) {
            n++;
        }
    }
    return n;
}

RebindStatus rebind_start_next(RebindQueue *q, const EngineOffer *engine, const ClientNeed *client)
{
    Agreement agreed;
    Claim claims[PROV_MAX];
    uint32_t index[PROV_MAX];
    uint32_t n = 0u;
    uint32_t i;
    uint32_t r;
    Resolution res;
    if (q == NULL || engine == NULL || client == NULL || q->count > PROV_MAX) {
        return REBIND_INVALID_ARGUMENT;
    }
    if (negotiate(engine, client, &agreed) != NEGOTIATE_OK) {
        return REBIND_INCOMPATIBLE;
    }
    for (i = 0u; i < q->count; i++) {
        if (q->entry[i].state == REBIND_PENDING) {
            claims[n] = q->entry[i].claim;
            index[n] = i;
            n++;
        }
    }
    if (n == 0u) {
        return REBIND_OK;
    }
    if (prov_resolve(&q->active, claims, n, &res) != PROV_OK) {
        return REBIND_INVALID_ARGUMENT;     /* nothing applied: the entries stay pending */
    }
    for (i = 0u; i < n; i++) {
        q->entry[index[i]].state = REBIND_APPLIED;
        for (r = 0u; r < res.reject_count; r++) {
            if (res.reject[r].claimant == claims[i].claimant) {
                q->entry[index[i]].state = REBIND_REJECTED;
                q->entry[index[i]].reason = res.reject[r].reason;
            }
        }
    }
    q->active = res.manifest;
    return REBIND_OK;
}

RebindStatus rebind_state(const RebindQueue *q, uint32_t claimant, RebindEntry *out)
{
    uint32_t i;
    if (q == NULL || out == NULL || q->count > PROV_MAX) {
        return REBIND_INVALID_ARGUMENT;
    }
    for (i = 0u; i < q->count; i++) {
        if (q->entry[i].claim.claimant == claimant) {
            *out = q->entry[i];
            return REBIND_OK;
        }
    }
    return REBIND_NOT_FOUND;
}
