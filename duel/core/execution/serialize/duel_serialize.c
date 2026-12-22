#include "duel_serialize.h"

#include <string.h>

/* ---------- SHA-256 (FIPS 180-4) ---------- */

static const uint32_t K[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

static uint32_t rotr(uint32_t x, unsigned n)
{
    return (x >> n) | (x << (32u - n));
}

static void sha256_block(Sha256 *ctx, const uint8_t *p)
{
    uint32_t w[64];
    for (unsigned i = 0; i < 16u; i++) {
        w[i] = ((uint32_t)p[i * 4u] << 24) | ((uint32_t)p[i * 4u + 1u] << 16) | ((uint32_t)p[i * 4u + 2u] << 8) |
               (uint32_t)p[i * 4u + 3u];
    }
    for (unsigned i = 16u; i < 64u; i++) {
        uint32_t s0 = rotr(w[i - 15u], 7u) ^ rotr(w[i - 15u], 18u) ^ (w[i - 15u] >> 3);
        uint32_t s1 = rotr(w[i - 2u], 17u) ^ rotr(w[i - 2u], 19u) ^ (w[i - 2u] >> 10);
        w[i] = w[i - 16u] + s0 + w[i - 7u] + s1;
    }
    uint32_t a = ctx->h[0], b = ctx->h[1], c = ctx->h[2], d = ctx->h[3];
    uint32_t e = ctx->h[4], f = ctx->h[5], g = ctx->h[6], h = ctx->h[7];
    for (unsigned i = 0; i < 64u; i++) {
        uint32_t t1 = h + (rotr(e, 6u) ^ rotr(e, 11u) ^ rotr(e, 25u)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        uint32_t t2 = (rotr(a, 2u) ^ rotr(a, 13u) ^ rotr(a, 22u)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    ctx->h[0] += a;
    ctx->h[1] += b;
    ctx->h[2] += c;
    ctx->h[3] += d;
    ctx->h[4] += e;
    ctx->h[5] += f;
    ctx->h[6] += g;
    ctx->h[7] += h;
}

void sha256_init(Sha256 *ctx)
{
    static const uint32_t init[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                                     0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    memcpy(ctx->h, init, sizeof init);
    ctx->block_len = 0u;
    ctx->total_len = 0u;
}

void sha256_update(Sha256 *ctx, const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    ctx->total_len += (uint64_t)len;
    while (len > 0u) {
        size_t room = 64u - ctx->block_len;
        size_t take = len < room ? len : room;
        memcpy(ctx->block + ctx->block_len, p, take);
        ctx->block_len += (uint32_t)take;
        p += take;
        len -= take;
        if (ctx->block_len == 64u) {
            sha256_block(ctx, ctx->block);
            ctx->block_len = 0u;
        }
    }
}

void sha256_final(Sha256 *ctx, uint8_t out[SHA256_DIGEST_SIZE])
{
    uint64_t bits = ctx->total_len * 8u;
    uint8_t pad = 0x80u;
    sha256_update(ctx, &pad, 1u);
    pad = 0u;
    while (ctx->block_len != 56u) {
        sha256_update(ctx, &pad, 1u);
    }
    uint8_t length[8];
    for (unsigned i = 0; i < 8u; i++) {
        length[i] = (uint8_t)(bits >> (56u - 8u * i));
    }
    sha256_update(ctx, length, 8u);
    for (unsigned i = 0; i < 8u; i++) {
        out[i * 4u] = (uint8_t)(ctx->h[i] >> 24);
        out[i * 4u + 1u] = (uint8_t)(ctx->h[i] >> 16);
        out[i * 4u + 2u] = (uint8_t)(ctx->h[i] >> 8);
        out[i * 4u + 3u] = (uint8_t)ctx->h[i];
    }
}

void sha256_to_hex(const uint8_t digest[SHA256_DIGEST_SIZE], char out[SHA256_HEX_SIZE])
{
    static const char hex[] = "0123456789abcdef";
    for (unsigned i = 0; i < SHA256_DIGEST_SIZE; i++) {
        out[i * 2u] = hex[digest[i] >> 4];
        out[i * 2u + 1u] = hex[digest[i] & 0x0Fu];
    }
    out[64] = '\0';
}

/* ---------- canonical writer ---------- */

static CanonStatus fail(CanonWriter *w, CanonStatus status)
{
    if (w->status == CANON_OK) {
        w->status = status;
    }
    return w->status;
}

static CanonStatus put(CanonWriter *w, const char *bytes, size_t n)
{
    if (w->len + n > w->cap) {
        return fail(w, CANON_OVERFLOW);
    }
    memcpy(w->buf + w->len, bytes, n);
    w->len += n;
    return CANON_OK;
}

/* Number of bytes of a well-formed, non-control UTF-8 text, or -1. Rejects overlong forms, surrogates and > U+10FFFF. */
static int utf8_text_ok(const uint8_t *s, size_t n)
{
    size_t i = 0;
    while (i < n) {
        uint8_t c = s[i];
        if (c < 0x20u || c == 0x7Fu) {
            return 0;
        }
        if (c < 0x80u) {
            i += 1u;
            continue;
        }
        size_t extra;
        uint32_t cp;
        uint32_t min;
        if ((c & 0xE0u) == 0xC0u) {
            extra = 1u;
            cp = c & 0x1Fu;
            min = 0x80u;
        } else if ((c & 0xF0u) == 0xE0u) {
            extra = 2u;
            cp = c & 0x0Fu;
            min = 0x800u;
        } else if ((c & 0xF8u) == 0xF0u) {
            extra = 3u;
            cp = c & 0x07u;
            min = 0x10000u;
        } else {
            return 0;
        }
        if (i + extra >= n) {
            return 0;
        }
        for (size_t k = 1; k <= extra; k++) {
            if ((s[i + k] & 0xC0u) != 0x80u) {
                return 0;
            }
            cp = (cp << 6) | (s[i + k] & 0x3Fu);
        }
        if (cp < min || cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) {
            return 0;
        }
        i += extra + 1u;
    }
    return 1;
}

static CanonStatus put_quoted(CanonWriter *w, const char *text, size_t n)
{
    if (!utf8_text_ok((const uint8_t *)text, n)) {
        return fail(w, CANON_BAD_STRING);
    }
    put(w, "\"", 1u);
    for (size_t i = 0; i < n; i++) {
        if (text[i] == '"' || text[i] == '\\') {
            put(w, "\\", 1u);
        }
        put(w, &text[i], 1u);
    }
    return put(w, "\"", 1u);
}

/* Common start of every value: checks its place and writes the separator. */
static CanonStatus begin_value(CanonWriter *w)
{
    if (w->status != CANON_OK) {
        return w->status;
    }
    if (w->depth == 0u) {
        if (w->root_done) {
            return fail(w, CANON_BAD_STATE);
        }
        return CANON_OK;
    }
    CanonLevel *lv = &w->level[w->depth - 1u];
    if (lv->is_object) {
        if (!lv->expect_value) {
            return fail(w, CANON_BAD_STATE);
        }
        lv->expect_value = 0u;
        return CANON_OK;
    }
    if (lv->count > 0u) {
        put(w, ",", 1u);
    }
    lv->count += 1u;
    return w->status;
}

/* Marks the root complete when a value closes at depth 0. */
static void end_value(CanonWriter *w)
{
    if (w->depth == 0u) {
        w->root_done = 1u;
    }
}

CanonStatus canon_init(CanonWriter *w, char *buf, size_t cap)
{
    if (w == NULL || buf == NULL || cap == 0u) {
        return CANON_INVALID_ARGUMENT;
    }
    memset(w, 0, sizeof *w);
    w->buf = buf;
    w->cap = cap;
    return CANON_OK;
}

static CanonStatus begin_container(CanonWriter *w, uint8_t is_object)
{
    if (w == NULL) {
        return CANON_INVALID_ARGUMENT;
    }
    if (begin_value(w) != CANON_OK) {
        return w->status;
    }
    if (w->depth >= CANON_MAX_DEPTH) {
        return fail(w, CANON_TOO_DEEP);
    }
    memset(&w->level[w->depth], 0, sizeof w->level[0]);
    w->level[w->depth].is_object = is_object;
    w->depth += 1u;
    return put(w, is_object ? "{" : "[", 1u);
}

static CanonStatus end_container(CanonWriter *w, uint8_t is_object)
{
    if (w == NULL) {
        return CANON_INVALID_ARGUMENT;
    }
    if (w->status != CANON_OK) {
        return w->status;
    }
    if (w->depth == 0u || w->level[w->depth - 1u].is_object != is_object || w->level[w->depth - 1u].expect_value) {
        return fail(w, CANON_BAD_STATE);
    }
    w->depth -= 1u;
    put(w, is_object ? "}" : "]", 1u);
    end_value(w);
    return w->status;
}

CanonStatus canon_begin_object(CanonWriter *w) { return begin_container(w, 1u); }
CanonStatus canon_end_object(CanonWriter *w) { return end_container(w, 1u); }
CanonStatus canon_begin_array(CanonWriter *w) { return begin_container(w, 0u); }
CanonStatus canon_end_array(CanonWriter *w) { return end_container(w, 0u); }

CanonStatus canon_key(CanonWriter *w, const char *key)
{
    if (w == NULL) {
        return CANON_INVALID_ARGUMENT;
    }
    if (key == NULL) {
        return fail(w, CANON_INVALID_ARGUMENT);
    }
    if (w->status != CANON_OK) {
        return w->status;
    }
    if (w->depth == 0u || !w->level[w->depth - 1u].is_object || w->level[w->depth - 1u].expect_value) {
        return fail(w, CANON_BAD_STATE);
    }
    CanonLevel *lv = &w->level[w->depth - 1u];
    size_t n = strlen(key);
    if (n == 0u || n > CANON_MAX_KEY) {
        return fail(w, CANON_BAD_KEY_ORDER);
    }
    if (lv->has_key) {
        /* Byte order of UTF-8 equals code point order. memcmp then length decides a prefix. */
        size_t m = n < lv->key_len ? n : lv->key_len;
        int c = memcmp(key, lv->key, m);
        if (c < 0 || (c == 0 && n <= lv->key_len)) {
            return fail(w, CANON_BAD_KEY_ORDER);
        }
    }
    if (lv->count > 0u) {
        put(w, ",", 1u);
    }
    if (put_quoted(w, key, n) != CANON_OK || put(w, ":", 1u) != CANON_OK) {
        return w->status;
    }
    memcpy(lv->key, key, n);
    lv->key_len = (uint8_t)n;
    lv->has_key = 1u;
    lv->expect_value = 1u;
    lv->count += 1u;
    return CANON_OK;
}

static CanonStatus put_decimal(CanonWriter *w, uint64_t value)
{
    char tmp[21];
    size_t i = sizeof tmp;
    do {
        tmp[--i] = (char)('0' + (int)(value % 10u));
        value /= 10u;
    } while (value != 0u);
    return put(w, &tmp[i], sizeof tmp - i);
}

CanonStatus canon_u32(CanonWriter *w, uint32_t value)
{
    if (w == NULL) {
        return CANON_INVALID_ARGUMENT;
    }
    if (begin_value(w) != CANON_OK) {
        return w->status;
    }
    put_decimal(w, value);
    end_value(w);
    return w->status;
}

CanonStatus canon_u64_text(CanonWriter *w, uint64_t value)
{
    if (w == NULL) {
        return CANON_INVALID_ARGUMENT;
    }
    if (begin_value(w) != CANON_OK) {
        return w->status;
    }
    put(w, "\"", 1u);
    put_decimal(w, value);
    put(w, "\"", 1u);
    end_value(w);
    return w->status;
}

CanonStatus canon_string(CanonWriter *w, const char *text)
{
    if (w == NULL) {
        return CANON_INVALID_ARGUMENT;
    }
    if (text == NULL) {
        return fail(w, CANON_INVALID_ARGUMENT);
    }
    if (begin_value(w) != CANON_OK) {
        return w->status;
    }
    put_quoted(w, text, strlen(text));
    end_value(w);
    return w->status;
}

CanonStatus canon_finish(const CanonWriter *w, size_t *len_out)
{
    if (w == NULL || len_out == NULL) {
        return CANON_INVALID_ARGUMENT;
    }
    if (w->status != CANON_OK) {
        return w->status;
    }
    if (w->depth != 0u || !w->root_done) {
        return CANON_BAD_STATE;
    }
    *len_out = w->len;
    return CANON_OK;
}

CanonStatus canon_state_hash(const CanonWriter *w, char hex_out[SHA256_HEX_SIZE])
{
    size_t len = 0u;
    if (hex_out == NULL) {
        return CANON_INVALID_ARGUMENT;
    }
    CanonStatus s = canon_finish(w, &len);
    if (s != CANON_OK) {
        return s;
    }
    static const char tag[] = "tf1-state-hash-v1\n";
    Sha256 ctx;
    uint8_t digest[SHA256_DIGEST_SIZE];
    sha256_init(&ctx);
    sha256_update(&ctx, tag, sizeof tag - 1u);
    sha256_update(&ctx, w->buf, len);
    sha256_final(&ctx, digest);
    sha256_to_hex(digest, hex_out);
    return CANON_OK;
}
