#include "duel_movecap.h"

#include <stdio.h>
#include <string.h>

void movecap_init(MoveCapture *cap)
{
    if (cap != NULL) {
        memset(cap, 0, sizeof *cap);
    }
}

MovecapStatus movecap_run(MoveCapture *cap, HostMove host, void *user, const MoveDesc *move)
{
    if (host == NULL || move == NULL || move->instance == 0u || move->kind < MOVE_DRAW || move->kind > MOVE_SUMMON ||
        (cap != NULL && cap->count > MOVECAP_MAX)) {
        return MOVECAP_INVALID_ARGUMENT;
    }
    if (host(user, move) != 0) {
        if (cap != NULL) {
            cap->failed++;
        }
        return MOVECAP_HOST_FAILED;
    }
    if (cap != NULL) {
        if (cap->count < MOVECAP_MAX) {
            cap->rec[cap->count] = *move;
            cap->count++;
        } else {
            cap->dropped++;
        }
    }
    return MOVECAP_OK;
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

MovecapStatus movecap_format(const MoveCapture *cap, uint32_t index, uint32_t seq, uint32_t cause, uint32_t revision,
                             uint32_t rng_cursor, const char *state_hash, char *buf, size_t buf_size)
{
    const char *name;
    int n;
    if (cap == NULL || buf == NULL || buf_size == 0u || !is_digest(state_hash) || seq == 0u || cause >= seq) {
        return MOVECAP_INVALID_ARGUMENT;
    }
    if (index >= cap->count || cap->count > MOVECAP_MAX) {
        return MOVECAP_NO_SUCH_RECORD;
    }
    switch (cap->rec[index].kind) {
    case MOVE_DRAW:
        name = "card_drawn";
        break;
    case MOVE_SUMMON:
        name = "card_summoned";
        break;
    default:
        name = "card_moved";
        break;
    }
    n = snprintf(buf, buf_size, "{\"kind\":\"event\",\"seq\":%u,\"cause\":%u,\"revision\":%u,\"event\":\"%s\",\"rng_cursor\":%u,\"state_hash\":\"%s\"}",
                 (unsigned)seq, (unsigned)cause, (unsigned)revision, name, (unsigned)rng_cursor, state_hash);
    if (n < 0 || (size_t)n >= buf_size) {
        buf[0] = '\0';
        return MOVECAP_BUFFER_TOO_SMALL;
    }
    return MOVECAP_OK;
}
