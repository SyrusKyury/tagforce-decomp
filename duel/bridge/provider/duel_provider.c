#include "duel_provider.h"

#include <stddef.h>
#include <string.h>

int prov_key_compare(BindingKey a, BindingKey b)
{
    if (a.edition != b.edition) {
        return a.edition < b.edition ? -1 : 1;
    }
    if (a.definition != b.definition) {
        return a.definition < b.definition ? -1 : 1;
    }
    if (a.capability != b.capability) {
        return a.capability < b.capability ? -1 : 1;
    }
    return 0;
}

void prov_manifest_init(Manifest *m)
{
    if (m != NULL) {
        memset(m, 0, sizeof *m);
    }
}

static int find(const Manifest *m, BindingKey key)
{
    uint32_t i;
    for (i = 0u; i < m->count; i++) {
        if (prov_key_compare(m->item[i].key, key) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static ProvStatus insert_sorted(Manifest *m, BindingKey key, uint32_t provider, uint32_t revision)
{
    uint32_t at;
    if (m->count >= PROV_MAX) {
        return PROV_FULL;
    }
    at = m->count;
    while (at > 0u && prov_key_compare(m->item[at - 1u].key, key) > 0) {
        m->item[at] = m->item[at - 1u];
        at--;
    }
    m->item[at].key = key;
    m->item[at].provider = provider;
    m->item[at].revision = revision;
    m->count++;
    return PROV_OK;
}

ProvStatus prov_manifest_add_original(Manifest *m, BindingKey key)
{
    if (m == NULL || m->count > PROV_MAX) {
        return PROV_INVALID_ARGUMENT;
    }
    if (find(m, key) >= 0) {
        return PROV_INVALID_ARGUMENT;
    }
    return insert_sorted(m, key, PROV_ORIGINAL, 1u);
}

static void reject(Resolution *out, uint32_t claimant, RejectReason reason)
{
    uint32_t at = out->reject_count;
    while (at > 0u && out->reject[at - 1u].claimant > claimant) {
        out->reject[at] = out->reject[at - 1u];
        at--;
    }
    out->reject[at].claimant = claimant;
    out->reject[at].reason = (uint32_t)reason;
    out->reject_count++;
}

static int base_valid(const Manifest *m)
{
    uint32_t i;
    if (m->count > PROV_MAX) {
        return 0;
    }
    for (i = 0u; i < m->count; i++) {
        if ((m->item[i].provider != PROV_ORIGINAL && m->item[i].provider != PROV_SCRIPT) || m->item[i].revision == 0u) {
            return 0;
        }
        if (i > 0u && prov_key_compare(m->item[i - 1u].key, m->item[i].key) >= 0) {
            return 0;
        }
    }
    return 1;
}

ProvStatus prov_resolve(const Manifest *base, const Claim *claims, uint32_t count, Resolution *out)
{
    uint32_t i;
    uint32_t j;
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (base == NULL || out == NULL || (claims == NULL && count > 0u) || count > PROV_MAX || !base_valid(base)) {
        return PROV_INVALID_ARGUMENT;
    }
    out->manifest = *base;
    for (i = 0u; i < count; i++) {
        const Claim *c = &claims[i];
        int bad = c->claimant == 0u || (c->op != CLAIM_ADD && c->op != CLAIM_REPLACE);
        int dup_claimant = 0;
        int same_key = 0;
        for (j = 0u; j < count; j++) {
            if (j != i && claims[j].claimant == c->claimant) {
                dup_claimant = 1;
            }
            if (j != i && prov_key_compare(claims[j].key, c->key) == 0) {
                same_key = 1;
            }
        }
        if (bad || dup_claimant) {
            reject(out, c->claimant, REJECT_BAD_CLAIM);
        } else if (same_key) {
            reject(out, c->claimant, REJECT_DUPLICATE_CLAIM);
        } else {
            int at = find(base, c->key);
            if (c->op == CLAIM_ADD) {
                if (at >= 0) {
                    reject(out, c->claimant, REJECT_OCCUPIED);
                } else if (insert_sorted(&out->manifest, c->key, PROV_SCRIPT, 1u) != PROV_OK) {
                    memset(out, 0, sizeof *out);
                    return PROV_FULL;
                }
            } else if (at < 0) {
                reject(out, c->claimant, REJECT_MISSING_TARGET);
            } else if (base->item[at].revision != c->expected_revision) {
                reject(out, c->claimant, REJECT_WRONG_REVISION);
            } else {
                int where = find(&out->manifest, c->key);
                out->manifest.item[where].provider = PROV_SCRIPT;
                out->manifest.item[where].revision = base->item[at].revision + 1u;
            }
        }
    }
    return PROV_OK;
}

ProvStatus prov_session_open(ProviderSession *s, const Manifest *manifest)
{
    if (s == NULL || manifest == NULL || !base_valid(manifest)) {
        return PROV_INVALID_ARGUMENT;
    }
    memset(s, 0, sizeof *s);
    s->frozen = *manifest;
    return PROV_OK;
}

ProvStatus prov_commit(ProviderSession *s, BindingKey key, uint32_t provider, uint32_t occurrence)
{
    int at;
    uint32_t i;
    if (s == NULL || occurrence == 0u || s->committed_count > PROV_OCCURRENCE_MAX) {
        return PROV_INVALID_ARGUMENT;
    }
    at = find(&s->frozen, key);
    if (at < 0) {
        return PROV_NOT_FOUND;
    }
    if (s->frozen.item[at].provider != provider) {
        return PROV_NOT_ACTIVE;
    }
    for (i = 0u; i < s->committed_count; i++) {
        if (s->committed[i].binding == (uint32_t)at && s->committed[i].occurrence == occurrence) {
            return PROV_DUPLICATE;
        }
    }
    if (s->committed_count == PROV_OCCURRENCE_MAX) {
        return PROV_FULL;
    }
    s->committed[s->committed_count].binding = (uint32_t)at;
    s->committed[s->committed_count].occurrence = occurrence;
    s->committed_count++;
    return PROV_OK;
}

ProvStatus prov_request_rebind(ProviderSession *s, const Claim *claim)
{
    if (s == NULL || claim == NULL || s->pending_count > PROV_MAX) {
        return PROV_INVALID_ARGUMENT;
    }
    if (s->pending_count == PROV_MAX) {
        return PROV_FULL;
    }
    s->pending[s->pending_count] = *claim;
    s->pending_count++;
    return PROV_OK;
}

ProvStatus prov_next(const ProviderSession *s, Resolution *out)
{
    if (s == NULL || out == NULL || s->pending_count > PROV_MAX) {
        if (out != NULL) {
            memset(out, 0, sizeof *out);
        }
        return PROV_INVALID_ARGUMENT;
    }
    return prov_resolve(&s->frozen, s->pending, s->pending_count, out);
}
