#include "duel_verify.h"

#include <stddef.h>
#include <string.h>

void verify_init(VerifyBook *book)
{
    if (book != NULL) {
        memset(book, 0, sizeof *book);
    }
}

static int find(const VerifyBook *book, BindingKey key)
{
    uint32_t i;
    for (i = 0u; i < book->count; i++) {
        if (prov_key_compare(book->entry[i].key, key) == 0) {
            return (int)i;
        }
    }
    return -1;
}

VerifyStatus verify_run(VerifyBook *book, BindingKey key, VerifyScenario scenario, const char *reference, const char *produced)
{
    ShadowReport rep;
    int at;
    ScenarioResult *r;
    if (book == NULL || reference == NULL || produced == NULL || (unsigned)scenario >= VERIFY_SCENARIOS ||
        book->count > VERIFY_KEYS_MAX) {
        return VERIFY_INVALID_ARGUMENT;
    }
    if (shadow_compare(reference, produced, &rep) != SHADOW_OK) {
        return VERIFY_BAD_TRACE;
    }
    at = find(book, key);
    if (at < 0) {
        if (book->count == VERIFY_KEYS_MAX) {
            return VERIFY_FULL;
        }
        at = (int)book->count;
        memset(&book->entry[at], 0, sizeof book->entry[at]);
        book->entry[at].key = key;
        book->count++;
    }
    r = &book->entry[at].scenario[scenario];
    memset(r, 0, sizeof *r);
    r->ran = 1u;
    r->same = rep.reason == SHADOW_SAME ? 1u : 0u;
    if (!r->same) {
        r->report = rep;
    }
    return VERIFY_OK;
}

VerifyState verify_state(const VerifyBook *book, BindingKey key)
{
    int at;
    uint32_t s;
    int all_ran = 1;
    if (book == NULL || book->count > VERIFY_KEYS_MAX) {
        return VERIFY_UNQUALIFIED;
    }
    at = find(book, key);
    if (at < 0) {
        return VERIFY_UNQUALIFIED;
    }
    for (s = 0u; s < VERIFY_SCENARIOS; s++) {
        const ScenarioResult *r = &book->entry[at].scenario[s];
        if (r->ran && !r->same) {
            return VERIFY_DIVERGED;
        }
        if (!r->ran) {
            all_ran = 0;
        }
    }
    return all_ran ? VERIFY_QUALIFIED : VERIFY_UNQUALIFIED;
}

VerifyStatus verify_first_difference(const VerifyBook *book, BindingKey key, VerifyScenario *scenario, ShadowReport *report)
{
    int at;
    uint32_t s;
    if (book == NULL || scenario == NULL || report == NULL || book->count > VERIFY_KEYS_MAX) {
        return VERIFY_INVALID_ARGUMENT;
    }
    at = find(book, key);
    if (at < 0) {
        return VERIFY_NOT_FOUND;
    }
    for (s = 0u; s < VERIFY_SCENARIOS; s++) {
        const ScenarioResult *r = &book->entry[at].scenario[s];
        if (r->ran && !r->same) {
            *scenario = (VerifyScenario)s;
            *report = r->report;
            return VERIFY_OK;
        }
    }
    return VERIFY_NOT_FOUND;
}

VerifyStatus verify_gate(const VerifyBook *book, const Manifest *manifest, BindingKey *out, uint32_t cap, uint32_t *total)
{
    uint32_t i;
    uint32_t n = 0u;
    if (book == NULL || manifest == NULL || total == NULL || (out == NULL && cap > 0u) || manifest->count > PROV_MAX) {
        return VERIFY_INVALID_ARGUMENT;
    }
    for (i = 0u; i < manifest->count; i++) {
        if (manifest->item[i].provider == PROV_SCRIPT && verify_state(book, manifest->item[i].key) != VERIFY_QUALIFIED) {
            if (n < cap) {
                out[n] = manifest->item[i].key;
            }
            n++;
        }
    }
    *total = n;
    return VERIFY_OK;
}
