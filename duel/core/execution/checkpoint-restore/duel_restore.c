#include "duel_restore.h"

#include <stdint.h>
#include <string.h>

typedef struct Cursor {
    const char *p;
    const char *end;
    int bad;
} Cursor;

static int lit(Cursor *c, const char *text)
{
    size_t n = strlen(text);
    if (c->bad || (size_t)(c->end - c->p) < n || memcmp(c->p, text, n) != 0) {
        c->bad = 1;
        return 0;
    }
    c->p += n;
    return 1;
}

static uint32_t num(Cursor *c)
{
    uint64_t v = 0u;
    const char *start = c->p;
    while (!c->bad && c->p < c->end && *c->p >= '0' && *c->p <= '9') {
        v = v * 10u + (uint64_t)(*c->p - '0');
        if (v > 4294967295u) {
            c->bad = 1;
        }
        c->p++;
    }
    if (c->p == start || (c->p - start > 1 && *start == '0')) {
        c->bad = 1;
    }
    return c->bad ? 0u : (uint32_t)v;
}

/* The major schema number: the integer after the last "\"version\":" in the text. */
static int schema_major(const char *text, size_t length, uint32_t *major)
{
    static const char KEY[] = "\"version\":";
    const char *found = NULL;
    for (size_t i = 0u; i + sizeof KEY - 1u <= length; i++) {
        if (memcmp(text + i, KEY, sizeof KEY - 1u) == 0) {
            found = text + i + sizeof KEY - 1u;
        }
    }
    if (found == NULL) {
        return 0;
    }
    Cursor c = {found, text + length, 0};
    uint32_t v = num(&c);
    if (c.bad) {
        return 0;
    }
    *major = v;
    return 1;
}

static int parse(Cursor *c, DuelCore *work, uint32_t *event_count)
{
    uint32_t n = 0u;
    lit(c, "{\"events\":[");
    if (!c->bad && c->p < c->end && *c->p != ']') {
        for (;;) {
            if (n >= JOURNAL_CAPACITY) {
                return 0;
            }
            lit(c, "[");
            JournalEvent *e = &work->journal.events[n];
            uint32_t id = num(c);
            lit(c, ",");
            uint32_t kind = num(c);
            lit(c, ",");
            uint32_t actor = num(c);
            lit(c, ",");
            uint32_t v0 = num(c);
            lit(c, ",");
            uint32_t v1 = num(c);
            lit(c, "]");
            if (c->bad || kind > 65535u || actor > 255u) {
                return 0;
            }
            e->id.value = id;
            e->kind = (uint16_t)kind;
            e->actor = (uint8_t)actor;
            e->value[0] = v0;
            e->value[1] = v1;
            n++;
            if (c->p < c->end && *c->p == ',') {
                c->p++;
                continue;
            }
            break;
        }
    }
    lit(c, "],\"pending\":{\"active\":");
    uint32_t active = num(c);
    lit(c, ",\"actor\":");
    uint32_t actor = num(c);
    lit(c, ",\"id\":");
    uint32_t id = num(c);
    lit(c, ",\"revision\":");
    uint32_t prev = num(c);
    lit(c, "},\"revision\":");
    uint32_t revision = num(c);
    lit(c, ",\"version\":");
    (void)num(c);
    lit(c, "}");
    if (c->bad || c->p != c->end || active > 1u || actor > 255u) {
        return 0;
    }
    work->pending.active = active == 1u;
    work->pending.actor.value = (uint8_t)actor;
    work->pending.id.value = id;
    work->pending.revision = prev;
    work->revision = revision;
    *event_count = n;
    return 1;
}

static int consistent(const DuelCore *work, uint32_t count)
{
    for (uint32_t i = 0u; i < count; i++) {
        if (work->journal.events[i].id.value != i + 1u) {
            return 0;
        }
    }
    if (work->pending.active) {
        if (work->pending.id.value == 0u || work->pending.actor.value >= TEAMS_MAX_PLAYERS || work->pending.revision == 0u ||
            work->pending.revision > work->revision) {
            return 0;
        }
    } else if (work->pending.id.value != 0u || work->pending.actor.value != 0u || work->pending.revision != 0u) {
        return 0;
    }
    return 1;
}

CkptRestoreStatus checkpoint_restore(const char *data, size_t length, DuelCore *core)
{
    if (data == NULL || core == NULL) {
        return CKPT_RESTORE_INVALID_ARGUMENT;
    }
    if (!checkpoint_verify(data, length)) {
        return CKPT_RESTORE_BAD_HASH;
    }
    size_t text = length - SHA256_HEX_SIZE - 1u;
    uint32_t major = 0u;
    if (!schema_major(data, text, &major)) {
        return CKPT_RESTORE_BAD_FORMAT;
    }
    if (major != CKPT_SCHEMA_MAJOR) {
        return CKPT_RESTORE_INCOMPATIBLE;
    }
    DuelCore work;
    core_init(&work);
    Cursor c = {data, data + text, 0};
    uint32_t count = 0u;
    if (!parse(&c, &work, &count)) {
        return CKPT_RESTORE_BAD_FORMAT;
    }
    if (!consistent(&work, count)) {
        return CKPT_RESTORE_INCONSISTENT;
    }
    work.journal.committed = count;
    work.journal.ids.last = count;
    *core = work;
    return CKPT_RESTORE_OK;
}

CkptRestoreStatus checkpoint_read(const CheckpointStore *store, const char *path, char *work, size_t work_size, DuelCore *core)
{
    if (store == NULL || store->read == NULL || path == NULL || work == NULL || work_size < CKPT_ENCODED_MAX || core == NULL) {
        return CKPT_RESTORE_INVALID_ARGUMENT;
    }
    size_t len = 0u;
    if (store->read(store->context, path, work, CKPT_ENCODED_MAX, &len) != 0) {
        return CKPT_RESTORE_READ_FAILED;
    }
    return checkpoint_restore(work, len, core);
}
