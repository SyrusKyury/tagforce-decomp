#include "duel_deccap.h"

#include <stdio.h>
#include <string.h>

void deccap_init(DecisionCapture *cap)
{
    if (cap != NULL) {
        memset(cap, 0, sizeof *cap);
    }
}

static int request_valid(const CapturedRequest *r)
{
    uint32_t i;
    uint32_t j;
    if (r->decision == 0u || r->chooser > 9u || r->choice_count == 0u || r->choice_count > DECCAP_CHOICES_MAX) {
        return 0;
    }
    for (i = 0u; i < r->choice_count; i++) {
        for (j = 0u; j < i; j++) {
            if (r->choice[j] == r->choice[i]) {
                return 0;
            }
        }
    }
    return 1;
}

static int answer_legal(const CapturedRequest *r, const DecisionAnswer *a)
{
    uint32_t i;
    uint32_t j;
    uint32_t k;
    if (a->count == 0u || a->count > DECCAP_ANSWER_MAX || a->count > r->choice_count) {
        return 0;
    }
    for (i = 0u; i < a->count; i++) {
        int found = 0;
        for (j = 0u; j < r->choice_count; j++) {
            if (r->choice[j] == a->token[i]) {
                found = 1;
            }
        }
        if (!found) {
            return 0;
        }
        for (k = 0u; k < i; k++) {
            if (a->token[k] == a->token[i]) {
                return 0;
            }
        }
    }
    return 1;
}

DeccapStatus deccap_ask(DecisionCapture *cap, HostChooser chooser, void *user, const CapturedRequest *request,
                        DecisionAnswer *answer)
{
    DecisionAnswer got;
    if (chooser == NULL || request == NULL || answer == NULL || !request_valid(request) ||
        (cap != NULL && cap->count > DECCAP_MAX)) {
        return DECCAP_INVALID_ARGUMENT;
    }
    memset(&got, 0, sizeof got);
    if (chooser(user, request, &got) != 0) {
        return DECCAP_CHOOSER_FAILED;
    }
    if (!answer_legal(request, &got)) {
        return DECCAP_ILLEGAL_ANSWER;
    }
    if (cap != NULL) {
        if (cap->count < DECCAP_MAX) {
            memset(&cap->rec[cap->count], 0, sizeof cap->rec[cap->count]);
            cap->rec[cap->count].request = *request;
            cap->rec[cap->count].answer = got;
            cap->count++;
        } else {
            cap->dropped++;
        }
    }
    *answer = got;
    return DECCAP_OK;
}

static int is_digest(const char *s)
{
    size_t i;
    if (s == NULL || strlen(s) != 64u) {
        return 0;
    }
    for (i = 0u; i < 64u; i++) {
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) {
            return 0;
        }
    }
    return 1;
}

DeccapStatus deccap_format(const DecisionCapture *cap, uint32_t index, uint32_t seq, uint32_t cause, uint32_t revision, uint32_t rng_cursor,
                           const char *state_hash, char *buf, size_t buf_size)
{
    size_t used;
    uint32_t i;
    int n;
    if (cap == NULL || buf == NULL || buf_size == 0u || !is_digest(state_hash) || seq == 0u || cause >= seq) {
        return DECCAP_INVALID_ARGUMENT;
    }
    if (index >= cap->count || cap->count > DECCAP_MAX) {
        return DECCAP_NO_SUCH_RECORD;
    }
    {
        const DecisionRecord *r = &cap->rec[index];
        n = snprintf(buf, buf_size, "{\"kind\":\"decision\",\"seq\":%u,\"cause\":%u,\"revision\":%u,\"actor\":\"p%u\",\"decision\":\"d%u\",\"choices\":[",
                     (unsigned)seq, (unsigned)cause, (unsigned)revision, (unsigned)r->request.chooser, (unsigned)r->request.decision);
        if (n < 0 || (size_t)n >= buf_size) {
            buf[0] = '\0';
            return DECCAP_BUFFER_TOO_SMALL;
        }
        used = (size_t)n;
        for (i = 0u; i < r->answer.count; i++) {
            n = snprintf(buf + used, buf_size - used, "%s\"choice-%u\"", i == 0u ? "" : ",", (unsigned)r->answer.token[i]);
            if (n < 0 || (size_t)n >= buf_size - used) {
                buf[0] = '\0';
                return DECCAP_BUFFER_TOO_SMALL;
            }
            used += (size_t)n;
        }
    }
    n = snprintf(buf + used, buf_size - used, "],\"rng_cursor\":%u,\"state_hash\":\"%s\"}", (unsigned)rng_cursor, state_hash);
    if (n < 0 || (size_t)n >= buf_size - used) {
        buf[0] = '\0';
        return DECCAP_BUFFER_TOO_SMALL;
    }
    return DECCAP_OK;
}
