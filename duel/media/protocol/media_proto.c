#include "media_proto.h"

#include <stddef.h>
#include <string.h>

static void put32(uint8_t *o, uint32_t v)
{
    o[0] = (uint8_t)(v & 0xFFu);
    o[1] = (uint8_t)((v >> 8) & 0xFFu);
    o[2] = (uint8_t)((v >> 16) & 0xFFu);
    o[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint32_t get32(const uint8_t *i)
{
    return (uint32_t)i[0] | ((uint32_t)i[1] << 8) | ((uint32_t)i[2] << 16) | ((uint32_t)i[3] << 24);
}

MprotoStatus mproto_init(Mproto *p, uint32_t max_request, uint32_t max_reply, uint32_t timeout)
{
    if (p == NULL || max_request == 0u || max_reply == 0u || timeout == 0u) {
        return MPROTO_INVALID_ARGUMENT;
    }
    memset(p, 0, sizeof *p);
    p->max_request = max_request;
    p->max_reply = max_reply;
    p->timeout = timeout;
    p->next_id = 1u;
    return MPROTO_OK;
}

MprotoStatus mproto_encode(const MprotoHeader *h, uint32_t limit, uint8_t *out)
{
    if (h == NULL || out == NULL || h->id == 0u) {
        return MPROTO_INVALID_ARGUMENT;
    }
    if (h->length > limit) {
        return MPROTO_TOO_BIG;
    }
    put32(out, MPROTO_MAGIC);
    out[4] = (uint8_t)(h->kind & 0xFFu);
    out[5] = (uint8_t)(h->kind >> 8);
    out[6] = 0u;
    out[7] = 0u;
    put32(out + 8, h->id);
    put32(out + 12, h->length);
    return MPROTO_OK;
}

MprotoStatus mproto_decode(const uint8_t *in, size_t in_size, uint32_t limit, MprotoHeader *h)
{
    if (h != NULL) {
        memset(h, 0, sizeof *h);
    }
    if (in == NULL || h == NULL) {
        return MPROTO_INVALID_ARGUMENT;
    }
    if (in_size < MPROTO_HEADER_SIZE || get32(in) != MPROTO_MAGIC || in[6] != 0u || in[7] != 0u || get32(in + 8) == 0u) {
        return MPROTO_BAD_FRAME;
    }
    if (get32(in + 12) > limit) {
        return MPROTO_TOO_BIG;
    }
    h->kind = (uint16_t)((uint32_t)in[4] | ((uint32_t)in[5] << 8));
    h->id = get32(in + 8);
    h->length = get32(in + 12);
    return MPROTO_OK;
}

static MprotoSlot *find(Mproto *p, uint32_t id)
{
    uint32_t i;
    if (id == 0u) {
        return NULL;
    }
    for (i = 0u; i < MPROTO_SLOTS; i++) {
        if (p->slot[i].state != MPROTO_FREE && p->slot[i].id == id) {
            return &p->slot[i];
        }
    }
    return NULL;
}

MprotoStatus mproto_request(Mproto *p, uint32_t now, uint16_t kind, uint32_t payload_length, uint32_t *id)
{
    uint32_t i;
    if (p == NULL || id == NULL || p->next_id == 0u) {
        return MPROTO_INVALID_ARGUMENT;
    }
    if (payload_length > p->max_request) {
        return MPROTO_TOO_BIG;
    }
    for (i = 0u; i < MPROTO_SLOTS; i++) {
        if (p->slot[i].state == MPROTO_FREE) {
            p->slot[i].state = MPROTO_PENDING;
            p->slot[i].id = p->next_id;
            p->slot[i].deadline = now + p->timeout;
            p->slot[i].kind = kind;
            p->slot[i].reply_length = 0u;
            *id = p->next_id;
            p->next_id++;
            return MPROTO_OK;
        }
    }
    return MPROTO_NO_SLOT;
}

MprotoStatus mproto_reply(Mproto *p, uint32_t id, uint32_t worker_status, uint32_t payload_length)
{
    MprotoSlot *s;
    if (p == NULL) {
        return MPROTO_INVALID_ARGUMENT;
    }
    s = find(p, id);
    if (s == NULL || s->state != MPROTO_PENDING) {
        return MPROTO_IGNORED;
    }
    if (payload_length > p->max_reply) {
        s->state = MPROTO_REPLY_TOO_BIG;
        return MPROTO_TOO_BIG;
    }
    s->reply_length = payload_length;
    s->state = worker_status != 0u ? MPROTO_WORKER_ERROR : MPROTO_DONE;
    return MPROTO_OK;
}

uint32_t mproto_tick(Mproto *p, uint32_t now)
{
    uint32_t i;
    uint32_t n = 0u;
    if (p == NULL) {
        return 0u;
    }
    for (i = 0u; i < MPROTO_SLOTS; i++) {
        if (p->slot[i].state == MPROTO_PENDING && (int32_t)(now - p->slot[i].deadline) >= 0) {
            p->slot[i].state = MPROTO_TIMED_OUT;
            n++;
        }
    }
    return n;
}

uint32_t mproto_poll_worker(Mproto *p, MediaWorker *w, uint32_t now)
{
    uint32_t n = mproto_tick(p, now);
    if (n > 0u && w != NULL && worker_available(w)) {
        (void)worker_report_unresponsive(w, now);
    }
    return n;
}

MprotoStatus mproto_result(const Mproto *p, uint32_t id, MprotoState *state, uint32_t *reply_length)
{
    uint32_t i;
    if (p == NULL || state == NULL || id == 0u) {
        return MPROTO_INVALID_ARGUMENT;
    }
    for (i = 0u; i < MPROTO_SLOTS; i++) {
        if (p->slot[i].state != MPROTO_FREE && p->slot[i].id == id) {
            *state = (MprotoState)p->slot[i].state;
            if (reply_length != NULL) {
                *reply_length = p->slot[i].reply_length;
            }
            return MPROTO_OK;
        }
    }
    return MPROTO_NOT_FOUND;
}

MprotoStatus mproto_release(Mproto *p, uint32_t id)
{
    MprotoSlot *s;
    if (p == NULL || id == 0u) {
        return MPROTO_INVALID_ARGUMENT;
    }
    s = find(p, id);
    if (s == NULL) {
        return MPROTO_NOT_FOUND;
    }
    memset(s, 0, sizeof *s);
    return MPROTO_OK;
}
