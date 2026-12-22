#include "duel_rngcap.h"

#include <stdio.h>
#include <string.h>

void rngcap_init(RngCapture *cap)
{
    if (cap != NULL) {
        memset(cap, 0, sizeof *cap);
    }
}

RngCapStatus rngcap_draw(RngCapture *cap, HostDraw draw, void *user, uint32_t bound, uint32_t *out)
{
    uint32_t value = 0u;
    if (draw == NULL || out == NULL || bound == 0u || (cap != NULL && cap->count > RNGCAP_MAX)) {
        return RNGCAP_INVALID_ARGUMENT;
    }
    uint32_t cursor_after = cap != NULL ? cap->cursor : 0u;
    if (draw(user, bound, &value, &cursor_after) != 0) {
        if (cap != NULL) {
            cap->failed++;
            if (cursor_after != cap->cursor) {
                cap->dropped++;
                cap->cursor = cursor_after;
            }
        }
        return RNGCAP_HOST_FAILED;
    }
    if (cap != NULL) {
        /* Preserve the host result even if the capture cannot describe it. */
        const int cursor_valid = cursor_after > cap->cursor;
        cap->cursor = cursor_after;
        if (cursor_valid && cap->count < RNGCAP_MAX) {
            cap->rec[cap->count].cursor = cap->cursor;
            cap->rec[cap->count].bound = bound;
            cap->rec[cap->count].value = value;
            cap->count++;
        } else {
            cap->dropped++;
        }
    }
    *out = value;
    return RNGCAP_OK;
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

RngCapStatus rngcap_format(const RngCapture *cap, uint32_t index, uint32_t seq, uint32_t cause, uint32_t revision,
                           const char *state_hash, char *buf, size_t buf_size)
{
    int n;
    if (cap == NULL || buf == NULL || buf_size == 0u || !is_digest(state_hash) || seq == 0u || cause >= seq) {
        return RNGCAP_INVALID_ARGUMENT;
    }
    if (index >= cap->count || cap->count > RNGCAP_MAX) {
        return RNGCAP_NO_SUCH_RECORD;
    }
    n = snprintf(buf, buf_size, "{\"kind\":\"rng\",\"seq\":%u,\"cause\":%u,\"revision\":%u,\"rng_cursor\":%u,\"state_hash\":\"%s\"}",
                 (unsigned)seq, (unsigned)cause, (unsigned)revision, (unsigned)cap->rec[index].cursor, state_hash);
    if (n < 0 || (size_t)n >= buf_size) {
        buf[0] = '\0';
        return RNGCAP_BUFFER_TOO_SMALL;
    }
    return RNGCAP_OK;
}
