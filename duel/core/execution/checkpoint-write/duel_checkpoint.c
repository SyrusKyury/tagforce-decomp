#include "duel_checkpoint.h"

#include <stdio.h>
#include <string.h>

#define VERSION 1u

static void encode_events(CanonWriter *w, const Journal *journal)
{
    canon_begin_array(w);
    for (uint32_t i = 0u; i < journal->committed; i++) {
        const JournalEvent *e = &journal->events[i];
        canon_begin_array(w);
        canon_u32(w, e->id.value);
        canon_u32(w, e->kind);
        canon_u32(w, e->actor);
        canon_u32(w, e->value[0]);
        canon_u32(w, e->value[1]);
        canon_end_array(w);
    }
    canon_end_array(w);
}

CkptStatus checkpoint_encode(const DuelCore *core, char *out, size_t capacity, size_t *length, char *hex)
{
    if (core == NULL || out == NULL || length == NULL || capacity < 4u) {
        return CKPT_INVALID_ARGUMENT;
    }
    if (core->journal.open || core->journal.staged != 0u) {
        return CKPT_NOT_SAFE;
    }
    CanonWriter w;
    if (canon_init(&w, out, capacity - 70u) != CANON_OK) {      /* leave room for "\n", the hash and "\n" */
        return CKPT_ENCODE_FAILED;
    }
    canon_begin_object(&w);
    canon_key(&w, "events");
    encode_events(&w, &core->journal);
    canon_key(&w, "pending");
    canon_begin_object(&w);
    canon_key(&w, "active");
    canon_u32(&w, core->pending.active ? 1u : 0u);
    canon_key(&w, "actor");
    canon_u32(&w, core->pending.actor.value);
    canon_key(&w, "id");
    canon_u32(&w, core->pending.id.value);
    canon_key(&w, "revision");
    canon_u32(&w, core->pending.revision);
    canon_end_object(&w);
    canon_key(&w, "revision");
    canon_u32(&w, core->revision);
    canon_key(&w, "version");
    canon_u32(&w, VERSION);
    canon_end_object(&w);
    size_t text = 0u;
    char digest[SHA256_HEX_SIZE];
    if (canon_finish(&w, &text) != CANON_OK || canon_state_hash(&w, digest) != CANON_OK) {
        return CKPT_ENCODE_FAILED;
    }
    out[text] = '\n';
    memcpy(out + text + 1u, digest, SHA256_HEX_SIZE - 1u);
    out[text + SHA256_HEX_SIZE] = '\n';
    *length = text + SHA256_HEX_SIZE + 1u;
    if (hex != NULL) {
        memcpy(hex, digest, SHA256_HEX_SIZE);
    }
    return CKPT_OK;
}

int checkpoint_verify(const char *data, size_t length)
{
    static const char TAG[] = "tf1-state-hash-v1\n";
    if (data == NULL || length < SHA256_HEX_SIZE + 2u || data[length - 1u] != '\n' || data[length - SHA256_HEX_SIZE - 1u] != '\n') {
        return 0;
    }
    size_t text = length - SHA256_HEX_SIZE - 1u;
    Sha256 ctx;
    uint8_t digest[SHA256_DIGEST_SIZE];
    char hex[SHA256_HEX_SIZE];
    sha256_init(&ctx);
    sha256_update(&ctx, TAG, sizeof TAG - 1u);
    sha256_update(&ctx, data, text);
    sha256_final(&ctx, digest);
    sha256_to_hex(digest, hex);
    return memcmp(hex, data + text + 1u, SHA256_HEX_SIZE - 1u) == 0;
}

CkptStatus checkpoint_write(const CheckpointStore *store, const char *path, const DuelCore *core, char *work, size_t work_size,
                            char *hex)
{
    if (store == NULL || store->write == NULL || store->read == NULL || store->replace == NULL || store->remove == NULL ||
        path == NULL || core == NULL || work == NULL || work_size < CKPT_WORK_SIZE || strlen(path) == 0u || strlen(path) > CKPT_PATH_MAX) {
        return CKPT_INVALID_ARGUMENT;
    }
    char tmp[CKPT_PATH_MAX + 8u];
    (void)snprintf(tmp, sizeof tmp, "%s.tmp", path);
    size_t length = 0u;
    CkptStatus st = checkpoint_encode(core, work, CKPT_ENCODED_MAX, &length, hex);
    if (st != CKPT_OK) {
        return st;
    }
    if (store->write(store->context, tmp, work, length) != 0) {
        (void)store->remove(store->context, tmp);
        return CKPT_WRITE_FAILED;
    }
    char *back = work + CKPT_ENCODED_MAX;
    size_t back_len = 0u;
    if (store->read(store->context, tmp, back, CKPT_ENCODED_MAX, &back_len) != 0 || back_len != length ||
        memcmp(back, work, length) != 0 || !checkpoint_verify(back, back_len)) {
        (void)store->remove(store->context, tmp);
        return CKPT_VERIFY_FAILED;
    }
    if (store->replace(store->context, tmp, path) != 0) {
        (void)store->remove(store->context, tmp);
        return CKPT_REPLACE_FAILED;
    }
    return CKPT_OK;
}

static int stdio_write(void *context, const char *path, const void *data, size_t size)
{
    (void)context;
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        return 1;
    }
    int bad = fwrite(data, 1u, size, f) != size;
    bad |= fflush(f) != 0;
    bad |= fclose(f) != 0;
    return bad;
}

static int stdio_read(void *context, const char *path, void *buffer, size_t capacity, size_t *size)
{
    (void)context;
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return 1;
    }
    size_t n = fread(buffer, 1u, capacity, f);
    int bad = ferror(f) != 0 || (n == capacity && fgetc(f) != EOF);
    fclose(f);
    *size = n;
    return bad;
}

static int stdio_replace(void *context, const char *from_path, const char *to_path)
{
    (void)context;
    if (rename(from_path, to_path) == 0) {
        return 0;
    }
#ifdef _WIN32
    if (remove(to_path) == 0) {
        return rename(from_path, to_path) != 0;
    }
#endif
    return 1;
}

static int stdio_remove(void *context, const char *path)
{
    (void)context;
    if (remove(path) == 0) {
        return 0;
    }
    FILE *f = fopen(path, "rb");
    if (f != NULL) {
        fclose(f);
        return 1;
    }
    return 0;       /* it was not there */
}

CheckpointStore checkpoint_stdio_store(void)
{
    CheckpointStore s = {NULL, stdio_write, stdio_read, stdio_replace, stdio_remove};
    return s;
}
