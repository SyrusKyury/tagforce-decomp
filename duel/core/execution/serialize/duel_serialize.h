/* Canonical state text and the state hash (trace/values/VALUES.md and trace/hash/HASH.md, version 1).
 *
 * The writer produces the exact bytes the Python reference produces: keys sorted by code point, no whitespace, unsigned
 * integers up to u32, 64-bit values as decimal text, no null, float or boolean. Sorting is ENFORCED, not assumed: a key
 * that is not strictly greater than the previous key of the same object is an error, so a caller cannot emit a form that
 * depends on iteration order. Text must already be NFC (this module cannot normalize); it is checked for well-formed
 * UTF-8 and for control characters.
 *
 * The first error is sticky: every later call is ignored and the status stays, so a caller can write a whole state and
 * check once. A failed writer never yields a hash.
 *
 * state_hash = SHA-256( "tf1-state-hash-v1" 0x0A canonical_text ), as 64 lowercase hex characters.
 *
 * Threading: a writer and a Sha256 belong to one caller. No allocation; the caller supplies the output buffer.
 */
#ifndef DUEL_SERIALIZE_H
#define DUEL_SERIALIZE_H

#include <stddef.h>
#include <stdint.h>

#define SHA256_DIGEST_SIZE 32u
#define SHA256_HEX_SIZE 65u        /* 64 characters and the terminator */
#define CANON_MAX_DEPTH 16u
#define CANON_MAX_KEY 64u

typedef struct Sha256 {
    uint32_t h[8];
    uint8_t block[64];
    uint32_t block_len;
    uint64_t total_len;
} Sha256;

void sha256_init(Sha256 *ctx);
void sha256_update(Sha256 *ctx, const void *data, size_t len);
void sha256_final(Sha256 *ctx, uint8_t out[SHA256_DIGEST_SIZE]);
/* Writes 64 lowercase hex characters and a terminator. */
void sha256_to_hex(const uint8_t digest[SHA256_DIGEST_SIZE], char out[SHA256_HEX_SIZE]);

typedef enum CanonStatus {
    CANON_OK = 0,
    CANON_INVALID_ARGUMENT,  /* null pointer or zero capacity */
    CANON_OVERFLOW,          /* the buffer is full */
    CANON_BAD_STATE,         /* a value in the wrong place: no key, a second root, a mismatched end */
    CANON_BAD_KEY_ORDER,     /* a key not strictly greater than the previous one, or longer than CANON_MAX_KEY */
    CANON_BAD_STRING,        /* malformed UTF-8 or a control character */
    CANON_TOO_DEEP
} CanonStatus;

typedef struct CanonLevel {
    uint8_t is_object;
    uint8_t expect_value;
    uint8_t has_key;
    uint8_t key_len;
    uint32_t count;
    uint8_t key[CANON_MAX_KEY];
} CanonLevel;

typedef struct CanonWriter {
    char *buf;
    size_t cap;
    size_t len;
    CanonStatus status;
    uint32_t depth;
    uint8_t root_done;
    CanonLevel level[CANON_MAX_DEPTH];
} CanonWriter;

CanonStatus canon_init(CanonWriter *w, char *buf, size_t cap);
CanonStatus canon_begin_object(CanonWriter *w);
CanonStatus canon_end_object(CanonWriter *w);
CanonStatus canon_begin_array(CanonWriter *w);
CanonStatus canon_end_array(CanonWriter *w);
CanonStatus canon_key(CanonWriter *w, const char *key);
CanonStatus canon_u32(CanonWriter *w, uint32_t value);
CanonStatus canon_u64_text(CanonWriter *w, uint64_t value);
CanonStatus canon_string(CanonWriter *w, const char *text);

/* Length of the canonical text. Valid only after the root value is closed. */
CanonStatus canon_finish(const CanonWriter *w, size_t *len_out);

/* Hash of the finished text with the domain tag. */
CanonStatus canon_state_hash(const CanonWriter *w, char hex_out[SHA256_HEX_SIZE]);

#endif
