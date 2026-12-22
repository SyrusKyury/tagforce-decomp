#include "duel_status_cp.h"

#include <string.h>

#include "../../execution/serialize/duel_serialize.h"

typedef struct Out {
    uint8_t *p;
    size_t cap;
    size_t len;
} Out;

static void put(Out *o, uint32_t v)
{
    if (o->p != NULL && o->len + 4u <= o->cap) {
        o->p[o->len] = (uint8_t)v;
        o->p[o->len + 1u] = (uint8_t)(v >> 8);
        o->p[o->len + 2u] = (uint8_t)(v >> 16);
        o->p[o->len + 3u] = (uint8_t)(v >> 24);
    }
    o->len += 4u;
}

typedef struct In {
    const uint8_t *p;
    size_t len;
    size_t pos;
    int bad;
} In;

static uint32_t get(In *i)
{
    if (i->pos + 4u > i->len) {
        i->bad = 1;
        return 0u;
    }
    uint32_t v = (uint32_t)i->p[i->pos] | ((uint32_t)i->p[i->pos + 1u] << 8) | ((uint32_t)i->p[i->pos + 2u] << 16) |
                 ((uint32_t)i->p[i->pos + 3u] << 24);
    i->pos += 4u;
    return v;
}

static void body_write(Out *o, const StatusStore *st, const Schedule *sc, const EffectBook *bk)
{
    put(o, st->count);
    put(o, st->next_sequence);
    for (uint32_t i = 0u; i < st->count; i++) {
        const StatusEntry *e = &st->entry[i];
        put(o, e->id.value);
        put(o, e->spec.source_effect);
        put(o, e->spec.beneficiary.instance.value);
        put(o, e->spec.beneficiary.incarnation.value);
        put(o, (uint32_t)e->spec.kind);
        put(o, (uint32_t)e->spec.value);
        put(o, e->spec.duration_anchor);
        put(o, (uint32_t)e->spec.reset);
        put(o, e->spec.group);
        put(o, e->spec.position);
        put(o, e->created);
        put(o, (uint32_t)e->state);
    }
    put(o, sc->count);
    put(o, sc->last_closed_turn);
    for (uint32_t i = 0u; i < sc->count; i++) {
        const SchedEntry *e = &sc->entry[i];
        put(o, e->status.value);
        put(o, e->kind);
        put(o, e->player);
        put(o, e->phase);
        put(o, e->live);
        put(o, e->remaining);
        put(o, e->created_turn);
        put(o, e->include_current);
    }
    for (uint32_t i = 0u; i < BOOK_MAX_CARDS; i++) {
        const BookCard *c = &bk->card[i];
        put(o, c->card);
        put(o, c->printed_count);
        for (uint32_t k = 0u; k < BOOK_MAX_PRINTED; k++) {
            put(o, c->printed[k]);
        }
    }
    put(o, bk->copy_count);
    for (uint32_t i = 0u; i < bk->copy_count; i++) {
        const BookCopy *c = &bk->copy[i];
        put(o, c->alive);
        put(o, c->kind);
        put(o, c->mode);
        put(o, c->recipient);
        put(o, c->donor);
        put(o, c->captured_count);
        for (uint32_t k = 0u; k < BOOK_CAPTURE_MAX; k++) {
            put(o, c->captured[k]);
        }
    }
    put(o, bk->grant_count);
    for (uint32_t i = 0u; i < bk->grant_count; i++) {
        put(o, bk->grant[i].alive);
        put(o, bk->grant[i].card);
        put(o, bk->grant[i].key);
    }
}

StcpStatus stcp_write(const StatusStore *store, const Schedule *sched, const EffectBook *book, uint8_t *buf, size_t cap, size_t *len)
{
    if (len != NULL) {
        *len = 0u;
    }
    if (store == NULL || sched == NULL || book == NULL || len == NULL || (cap > 0u && buf == NULL) || store->count > STATUS_MAX ||
        sched->count > SCHED_MAX || book->copy_count > BOOK_MAX_COPIES || book->grant_count > BOOK_MAX_GRANTS) {
        return STCP_INVALID_ARGUMENT;
    }
    Out measure = {NULL, 0u, 0u};
    body_write(&measure, store, sched, book);
    size_t total = 8u + measure.len + SHA256_DIGEST_SIZE;
    *len = total;
    if (total > STCP_MAX_BYTES) {
        return STCP_INVALID_ARGUMENT;
    }
    if (total > cap) {
        return STCP_BUFFER_TOO_SMALL;
    }
    memcpy(buf, "STCP", 4u);
    Out head = {buf + 4u, 4u, 0u};
    put(&head, STCP_VERSION);
    Out body = {buf + 8u, measure.len, 0u};
    body_write(&body, store, sched, book);
    Sha256 h;
    sha256_init(&h);
    sha256_update(&h, buf + 8u, measure.len);
    sha256_final(&h, buf + 8u + measure.len);
    return STCP_OK;
}

typedef struct Temp {
    StatusStore st;
    Schedule sc;
    EffectBook bk;
} Temp;

static int bounded(uint32_t v, uint32_t lo, uint32_t hi)
{
    return v >= lo && v <= hi;
}

static StcpStatus body_read(In *in, Temp *t)
{
    StatusStore *st = &t->st;
    Schedule *sc = &t->sc;
    EffectBook *bk = &t->bk;
    memset(t, 0, sizeof *t);
    st->count = get(in);
    st->next_sequence = get(in);
    if (in->bad || st->count > STATUS_MAX || st->next_sequence < 1u) {
        return in->bad ? STCP_TRUNCATED : STCP_INVALID_CONTENT;
    }
    for (uint32_t i = 0u; i < st->count; i++) {
        StatusEntry *e = &st->entry[i];
        e->id.value = get(in);
        e->spec.source_effect = get(in);
        e->spec.beneficiary.instance.value = get(in);
        e->spec.beneficiary.incarnation.value = get(in);
        uint32_t kind = get(in);
        e->spec.value = (int32_t)get(in);
        e->spec.duration_anchor = get(in);
        uint32_t reset = get(in);
        e->spec.group = get(in);
        uint32_t pos = get(in);
        e->created = get(in);
        uint32_t state = get(in);
        if (in->bad) {
            return STCP_TRUNCATED;
        }
        if (e->id.value != i + 1u || e->spec.source_effect == 0u || e->spec.beneficiary.instance.value == 0u ||
            e->spec.beneficiary.incarnation.value == 0u || !bounded(kind, STATUS_ATK, STATUS_LEVEL) ||
            !bounded(reset, STATUS_RESET_NEVER, STATUS_RESET_ON_FACE_DOWN) || pos > 255u || !bounded(state, STATUS_ACTIVE, STATUS_EXPIRED) ||
            e->created == 0u || e->created >= st->next_sequence) {
            return STCP_INVALID_CONTENT;
        }
        e->spec.kind = (StatusKind)kind;
        e->spec.reset = (StatusReset)reset;
        e->spec.position = (uint8_t)pos;
        e->state = (StatusState)state;
    }
    sc->count = get(in);
    sc->last_closed_turn = get(in);
    if (in->bad || sc->count > SCHED_MAX) {
        return in->bad ? STCP_TRUNCATED : STCP_INVALID_CONTENT;
    }
    for (uint32_t i = 0u; i < sc->count; i++) {
        SchedEntry *e = &sc->entry[i];
        e->status.value = get(in);
        uint32_t kind = get(in), player = get(in), phase = get(in), live = get(in);
        e->remaining = get(in);
        e->created_turn = get(in);
        uint32_t inc = get(in);
        if (in->bad) {
            return STCP_TRUNCATED;
        }
        /* a deadline that fired or was cancelled stays in the list: only a live one needs closures left */
        if (!bounded(e->status.value, 1u, st->count) || !bounded(kind, SCHED_TURN_CLOSE, SCHED_PHASE_ENTRY) || player > 1u || phase > 255u ||
            live > 1u || !bounded(e->remaining, live ? 1u : 0u, 1000u) || e->created_turn == 0u || inc > 1u) {
            return STCP_INVALID_CONTENT;
        }
        e->kind = (uint8_t)kind;
        e->player = (uint8_t)player;
        e->phase = (uint8_t)phase;
        e->live = (uint8_t)live;
        e->include_current = (uint8_t)inc;
    }
    for (uint32_t i = 0u; i < BOOK_MAX_CARDS; i++) {
        BookCard *c = &bk->card[i];
        c->card = get(in);
        c->printed_count = get(in);
        for (uint32_t k = 0u; k < BOOK_MAX_PRINTED; k++) {
            c->printed[k] = get(in);
        }
        if (in->bad) {
            return STCP_TRUNCATED;
        }
        if (c->printed_count > BOOK_MAX_PRINTED || (c->card == 0u && c->printed_count != 0u)) {
            return STCP_INVALID_CONTENT;
        }
        for (uint32_t k = 0u; k < c->printed_count; k++) {
            if (c->printed[k] == 0u) {
                return STCP_INVALID_CONTENT;
            }
        }
    }
    bk->copy_count = get(in);
    if (in->bad || bk->copy_count > BOOK_MAX_COPIES) {
        return in->bad ? STCP_TRUNCATED : STCP_INVALID_CONTENT;
    }
    for (uint32_t i = 0u; i < bk->copy_count; i++) {
        BookCopy *c = &bk->copy[i];
        uint32_t alive = get(in), kind = get(in), mode = get(in);
        c->recipient = get(in);
        c->donor = get(in);
        c->captured_count = get(in);
        for (uint32_t k = 0u; k < BOOK_CAPTURE_MAX; k++) {
            c->captured[k] = get(in);
        }
        if (in->bad) {
            return STCP_TRUNCATED;
        }
        if (alive > 1u || !bounded(kind, COPY_SNAPSHOT, COPY_LINKED) || !bounded(mode, COPY_APPEND, COPY_REPLACE) || c->recipient == 0u ||
            c->donor == 0u || c->captured_count > BOOK_CAPTURE_MAX) {
            return STCP_INVALID_CONTENT;
        }
        c->alive = (uint8_t)alive;
        c->kind = (uint8_t)kind;
        c->mode = (uint8_t)mode;
    }
    bk->grant_count = get(in);
    if (in->bad || bk->grant_count > BOOK_MAX_GRANTS) {
        return in->bad ? STCP_TRUNCATED : STCP_INVALID_CONTENT;
    }
    for (uint32_t i = 0u; i < bk->grant_count; i++) {
        uint32_t alive = get(in);
        bk->grant[i].card = get(in);
        bk->grant[i].key = get(in);
        if (in->bad) {
            return STCP_TRUNCATED;
        }
        if (alive > 1u || bk->grant[i].card == 0u || bk->grant[i].key == 0u) {
            return STCP_INVALID_CONTENT;
        }
        bk->grant[i].alive = (uint8_t)alive;
    }
    if (in->pos != in->len) {
        return STCP_INVALID_CONTENT;        /* trailing bytes inside the hashed body */
    }
    return STCP_OK;
}

StcpStatus stcp_restore(StatusStore *store, Schedule *sched, EffectBook *book, const uint8_t *buf, size_t len)
{
    if (store == NULL || sched == NULL || book == NULL || buf == NULL) {
        return STCP_INVALID_ARGUMENT;
    }
    if (len < 8u + SHA256_DIGEST_SIZE) {
        return STCP_TRUNCATED;
    }
    if (memcmp(buf, "STCP", 4u) != 0) {
        return STCP_BAD_MAGIC;
    }
    In head = {buf + 4u, 4u, 0u, 0};
    if (get(&head) != STCP_VERSION) {
        return STCP_BAD_VERSION;
    }
    size_t body_len = len - 8u - SHA256_DIGEST_SIZE;
    uint8_t digest[SHA256_DIGEST_SIZE];
    Sha256 h;
    sha256_init(&h);
    sha256_update(&h, buf + 8u, body_len);
    sha256_final(&h, digest);
    if (memcmp(digest, buf + 8u + body_len, SHA256_DIGEST_SIZE) != 0) {
        return STCP_BAD_HASH;
    }
    Temp t;
    In in = {buf + 8u, body_len, 0u, 0};
    StcpStatus s = body_read(&in, &t);
    if (s != STCP_OK) {
        return s;
    }
    *store = t.st;
    *sched = t.sc;
    *book = t.bk;
    return STCP_OK;
}
