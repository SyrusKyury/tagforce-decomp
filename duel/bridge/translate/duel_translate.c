#include "duel_translate.h"

#include <stdio.h>
#include <string.h>

void timeline_init(Timeline *t)
{
    if (t != NULL) {
        memset(t, 0, sizeof *t);
    }
}

TransStatus timeline_add(Timeline *t, TransStream stream, uint32_t index, uint32_t cause,
                         uint32_t revision, uint32_t rng_cursor)
{
    if (t == NULL || t->count > TRANS_TIMELINE_MAX || (stream != TS_RNG && stream != TS_MOVE && stream != TS_DECISION)) {
        return TRANS_INVALID_ARGUMENT;
    }
    if (t->count == TRANS_TIMELINE_MAX) {
        return TRANS_BUFFER_TOO_SMALL;
    }
    t->entry[t->count].stream = (uint32_t)stream;
    t->entry[t->count].index = index;
    t->entry[t->count].cause = cause;
    t->entry[t->count].revision = revision;
    t->entry[t->count].rng_cursor = rng_cursor;
    t->count++;
    return TRANS_OK;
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

static int name_ok(const char *s, size_t max, int allow_dot_underscore)
{
    size_t i;
    size_t n;
    if (s == NULL) {
        return 0;
    }
    n = strlen(s);
    if (n == 0u || n > max) {
        return 0;
    }
    for (i = 0u; i < n; i++) {
        char c = s[i];
        int alnum = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        int other = c == '-' || (allow_dot_underscore && (c == '.' || c == '_'));
        if (!(alnum || (i > 0u && other))) {
            return 0;
        }
    }
    return 1;
}

static int revision_ok(const char *s)
{
    size_t i;
    size_t n;
    if (s == NULL) {
        return 0;
    }
    n = strlen(s);
    if (n == 0u || n > 64u) {
        return 0;
    }
    for (i = 0u; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x20u || c == '"' || c == '\\' || c >= 0x7Fu) {
            return 0;
        }
    }
    return 1;
}

TransStatus trans_header(const HeaderParams *p, char *buf, size_t buf_size)
{
    int n;
    if (buf != NULL && buf_size > 0u) {
        buf[0] = '\0';
    }
    if (p == NULL || buf == NULL || buf_size == 0u || !name_ok(p->duel, 64u, 1) || !revision_ok(p->build_revision) ||
        !is_digest(p->logic_manifest) || !is_digest(p->strategy_manifest) || !is_digest(p->presentation_manifest) ||
        !is_digest(p->initial_snapshot) || !name_ok(p->rng_algorithm, 32u, 0)) {
        return TRANS_INVALID_ARGUMENT;
    }
    n = snprintf(buf, buf_size,
                 "{\"kind\":\"header\",\"schema\":1,\"duel\":\"%s\",\"build_revision\":\"%s\",\"edition\":\"US\","
                 "\"logic_manifest\":\"%s\",\"strategy_manifest\":\"%s\",\"presentation_manifest\":\"%s\","
                 "\"initial_snapshot\":\"%s\",\"rng\":{\"algorithm\":\"%s\",\"seed\":\"%llu\"}}\n",
                 p->duel, p->build_revision, p->logic_manifest, p->strategy_manifest, p->presentation_manifest, p->initial_snapshot,
                 p->rng_algorithm, (unsigned long long)p->seed);
    if (n < 0 || (size_t)n >= buf_size) {
        buf[0] = '\0';
        return TRANS_BUFFER_TOO_SMALL;
    }
    return TRANS_OK;
}

static TransStatus fail(char *buf, size_t *length, TransStatus st)
{
    buf[0] = '\0';
    *length = 0u;
    return st;
}

TransStatus trans_build(const Timeline *timeline, const RngCapture *rng, const MoveCapture *moves, const DecisionCapture *decisions,
                        StateHashFn hash, void *user, char *buf, size_t buf_size, size_t *length)
{
    uint32_t next_idx[4] = {0u, 0u, 0u, 0u};
    uint32_t i;
    size_t used = 0u;
    if (length != NULL) {
        *length = 0u;
    }
    if (buf != NULL && buf_size > 0u) {
        buf[0] = '\0';
    }
    if (timeline == NULL || rng == NULL || moves == NULL || decisions == NULL || hash == NULL || buf == NULL || buf_size == 0u ||
        length == NULL || timeline->count > TRANS_TIMELINE_MAX || rng->count > RNGCAP_MAX || moves->count > MOVECAP_MAX ||
        decisions->count > DECCAP_MAX) {
        return TRANS_INVALID_ARGUMENT;
    }
    if (rng->dropped != 0u || moves->dropped != 0u || decisions->dropped != 0u) {
        return fail(buf, length, TRANS_LOSSY);
    }
    for (i = 0u; i < timeline->count; i++) {
        const TimelineEntry *entry = &timeline->entry[i];
        uint32_t s = entry->stream;
        if (s < TS_RNG || s > TS_DECISION || entry->index != next_idx[s] || entry->cause >= i + 1u ||
            (i > 0u && (entry->revision < timeline->entry[i - 1u].revision ||
                       entry->rng_cursor < timeline->entry[i - 1u].rng_cursor ||
                       (s != TS_RNG && entry->rng_cursor != timeline->entry[i - 1u].rng_cursor)))) {
            return fail(buf, length, TRANS_MISMATCH);
        }
        next_idx[s]++;
    }
    if (next_idx[TS_RNG] != rng->count || next_idx[TS_MOVE] != moves->count || next_idx[TS_DECISION] != decisions->count) {
        return fail(buf, length, TRANS_MISMATCH);
    }
    for (i = 0u; i < timeline->count; i++) {
        char digest[65];
        char line[640];
        uint32_t seq = i + 1u;
        uint32_t idx = timeline->entry[i].index;
        TransStatus ok = TRANS_OK;
        size_t len;
        memset(digest, 0, sizeof digest);
        const TimelineEntry *entry = &timeline->entry[i];
        const uint32_t revision = entry->revision;
        const uint32_t cursor = entry->rng_cursor;
        const uint32_t cause = entry->cause;
        if (entry->stream == TS_RNG && cursor != rng->rec[idx].cursor) {
            return fail(buf, length, TRANS_MISMATCH);
        }
        if (hash(user, seq, digest) != 0 || digest[64] != '\0' || !is_digest(digest)) {
            return fail(buf, length, TRANS_HASH_FAILED);
        }
        if (timeline->entry[i].stream == TS_RNG) {
            if (rngcap_format(rng, idx, seq, cause, revision, digest, line, sizeof line) != RNGCAP_OK) {
                ok = TRANS_FORMAT_FAILED;
            }
        } else if (timeline->entry[i].stream == TS_MOVE) {
            if (movecap_format(moves, idx, seq, cause, revision, cursor, digest, line, sizeof line) != MOVECAP_OK) {
                ok = TRANS_FORMAT_FAILED;
            }
        } else {
            if (deccap_format(decisions, idx, seq, cause, revision, cursor, digest, line, sizeof line) != DECCAP_OK) {
                ok = TRANS_FORMAT_FAILED;
            }
        }
        if (ok != TRANS_OK) {
            return fail(buf, length, ok);
        }
        len = strlen(line);
        if (used + len + 2u > buf_size) {
            return fail(buf, length, TRANS_BUFFER_TOO_SMALL);
        }
        memcpy(buf + used, line, len);
        buf[used + len] = '\n';
        used += len + 1u;
        buf[used] = '\0';
    }
    *length = used;
    return TRANS_OK;
}
