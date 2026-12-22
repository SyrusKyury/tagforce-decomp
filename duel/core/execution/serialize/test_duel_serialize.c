#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_serialize.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static char buf[512];
static CanonWriter w;

static void begin(void) { CHECK(canon_init(&w, buf, sizeof buf) == CANON_OK); }

static int text_is(const char *want)
{
    size_t n = 0;
    return canon_finish(&w, &n) == CANON_OK && n == strlen(want) && memcmp(buf, want, n) == 0;
}

static int hash_is(const char *want)
{
    char hex[SHA256_HEX_SIZE];
    return canon_state_hash(&w, hex) == CANON_OK && strcmp(hex, want) == 0;
}

static void test_sha256_vectors(void)
{
    uint8_t d[SHA256_DIGEST_SIZE];
    char hex[SHA256_HEX_SIZE];
    Sha256 c;
    sha256_init(&c);
    sha256_update(&c, "abc", 3u);
    sha256_final(&c, d);
    sha256_to_hex(d, hex);
    CHECK(strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);
    sha256_init(&c);
    sha256_final(&c, d);
    sha256_to_hex(d, hex);
    CHECK(strcmp(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);
    /* 56 bytes: the padding spills into a second block. */
    sha256_init(&c);
    sha256_update(&c, "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56u);
    sha256_final(&c, d);
    sha256_to_hex(d, hex);
    CHECK(strcmp(hex, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1") == 0);
    /* The same text fed in pieces gives the same digest. */
    sha256_init(&c);
    sha256_update(&c, "ab", 2u);
    sha256_update(&c, "c", 1u);
    sha256_final(&c, d);
    sha256_to_hex(d, hex);
    CHECK(strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);
    PASS("sha256_matches_the_standard_vectors");
}

static void test_golden_state_hashes(void)
{
    begin();
    canon_begin_object(&w);
    canon_end_object(&w);
    CHECK(text_is("{}") && hash_is("3d6583d46f40a8887c5a07b9b3b72157b4c7b2f2c403beea3fa934877ff7641a"));
    begin();
    canon_begin_object(&w);
    canon_key(&w, "turn");
    canon_u32(&w, 1u);
    canon_end_object(&w);
    CHECK(text_is("{\"turn\":1}") && hash_is("3a91130949453684450e902afee335adb6027aa3c94a7475dd6792a7d5ba7e16"));
    begin();
    canon_begin_object(&w);
    canon_key(&w, "a");
    canon_u32(&w, 1u);
    canon_key(&w, "b");
    canon_u32(&w, 2u);
    canon_end_object(&w);
    CHECK(hash_is("68c0c4c224b0120fa54044b4cb7a9632373de574f347cce494c81daa90995cc3"));
    begin();
    canon_begin_object(&w);
    canon_key(&w, "players");
    canon_begin_array(&w);
    for (int i = 0; i < 2; i++) {
        canon_begin_object(&w);
        canon_key(&w, "id");
        canon_string(&w, i == 0 ? "p0" : "p1");
        canon_key(&w, "lp");
        canon_u32(&w, 8000u);
        canon_end_object(&w);
    }
    canon_end_array(&w);
    canon_key(&w, "rng_cursor");
    canon_u32(&w, 0u);
    canon_key(&w, "turn");
    canon_u32(&w, 1u);
    canon_end_object(&w);
    CHECK(hash_is("f83691c66c439eb5ef6efdf54d85efe3c2a89e05720b93e60d8e546564f5239b"));
    begin();
    canon_begin_object(&w);
    canon_key(&w, "seed");
    canon_u64_text(&w, UINT64_MAX);
    canon_end_object(&w);
    CHECK(text_is("{\"seed\":\"18446744073709551615\"}") && hash_is("1a3a5817fc0914a81ff8269814990fcaa42392b32c09e077e858a6264d37aa33"));
    begin();
    canon_begin_object(&w);
    canon_key(&w, "name");
    canon_string(&w, "Dragon \xC3\xA9");
    canon_end_object(&w);
    CHECK(hash_is("60e48fb4a6989319a48b066dd8ddb8d344667e1dbd9d4aede4fc5253b2ac4d24"));
    PASS("state_hash_matches_the_python_golden_vectors");
}

static void test_key_order_is_enforced(void)
{
    begin();
    canon_begin_object(&w);
    canon_key(&w, "b");
    canon_u32(&w, 1u);
    CHECK(canon_key(&w, "a") == CANON_BAD_KEY_ORDER);
    CHECK(canon_u32(&w, 2u) == CANON_BAD_KEY_ORDER);
    begin();
    canon_begin_object(&w);
    canon_key(&w, "a");
    canon_u32(&w, 1u);
    CHECK(canon_key(&w, "a") == CANON_BAD_KEY_ORDER);
    begin();
    canon_begin_object(&w);
    canon_key(&w, "ab");
    canon_u32(&w, 1u);
    CHECK(canon_key(&w, "a") == CANON_BAD_KEY_ORDER);
    begin();
    canon_begin_object(&w);
    canon_key(&w, "a");
    canon_u32(&w, 1u);
    CHECK(canon_key(&w, "ab") == CANON_OK);
    begin();
    canon_begin_object(&w);
    CHECK(canon_key(&w, "") == CANON_BAD_KEY_ORDER);
    PASS("keys_must_strictly_increase");
}

static void test_misplaced_values(void)
{
    begin();
    canon_begin_object(&w);
    CHECK(canon_u32(&w, 1u) == CANON_BAD_STATE);
    begin();
    canon_begin_object(&w);
    canon_key(&w, "a");
    CHECK(canon_end_object(&w) == CANON_BAD_STATE);
    begin();
    CHECK(canon_key(&w, "a") == CANON_BAD_STATE);
    begin();
    canon_u32(&w, 1u);
    CHECK(canon_u32(&w, 2u) == CANON_BAD_STATE);
    begin();
    canon_begin_array(&w);
    CHECK(canon_end_object(&w) == CANON_BAD_STATE);
    begin();
    CHECK(canon_end_array(&w) == CANON_BAD_STATE);
    begin();
    canon_begin_array(&w);
    size_t n;
    CHECK(canon_finish(&w, &n) == CANON_BAD_STATE);
    PASS("misplaced_values_and_unfinished_text_are_rejected");
}

static void test_arrays_and_strings(void)
{
    begin();
    canon_begin_array(&w);
    canon_u32(&w, 3u);
    canon_string(&w, "q\"\\");
    canon_begin_array(&w);
    canon_end_array(&w);
    canon_end_array(&w);
    CHECK(text_is("[3,\"q\\\"\\\\\",[]]"));
    begin();
    canon_begin_array(&w);
    CHECK(canon_string(&w, "tab\there") == CANON_BAD_STRING);
    begin();
    canon_begin_array(&w);
    CHECK(canon_string(&w, "bad\xC3") == CANON_BAD_STRING);
    begin();
    canon_begin_array(&w);
    CHECK(canon_string(&w, "\xC0\xAF") == CANON_BAD_STRING);
    begin();
    canon_begin_array(&w);
    CHECK(canon_string(&w, "\xED\xA0\x80") == CANON_BAD_STRING);
    begin();
    canon_begin_array(&w);
    CHECK(canon_string(&w, "\xF4\x90\x80\x80") == CANON_BAD_STRING);
    begin();
    canon_begin_array(&w);
    CHECK(canon_string(&w, "\xF0\x9F\x90\x89") == CANON_OK);
    begin();
    canon_begin_array(&w);
    CHECK(canon_string(&w, "x\x7F") == CANON_BAD_STRING);
    begin();
    canon_begin_array(&w);
    CHECK(canon_string(&w, "\xFF") == CANON_BAD_STRING);
    PASS("arrays_escaping_and_utf8_checks");
}

static void test_limits_and_arguments(void)
{
    char tiny[4];
    CanonWriter t;
    CHECK(canon_init(NULL, tiny, sizeof tiny) == CANON_INVALID_ARGUMENT);
    CHECK(canon_init(&t, NULL, 4u) == CANON_INVALID_ARGUMENT);
    CHECK(canon_init(&t, tiny, 0u) == CANON_INVALID_ARGUMENT);
    CHECK(canon_init(&t, tiny, sizeof tiny) == CANON_OK);
    canon_begin_array(&t);
    canon_u32(&t, 12345u);
    CHECK(canon_u32(&t, 1u) == CANON_OVERFLOW && t.status == CANON_OVERFLOW);
    begin();
    for (unsigned i = 0; i < CANON_MAX_DEPTH; i++) {
        CHECK(canon_begin_array(&w) == CANON_OK);
    }
    CHECK(canon_begin_array(&w) == CANON_TOO_DEEP);
    CHECK(canon_begin_object(NULL) == CANON_INVALID_ARGUMENT);
    CHECK(canon_end_object(NULL) == CANON_INVALID_ARGUMENT);
    CHECK(canon_begin_array(NULL) == CANON_INVALID_ARGUMENT);
    CHECK(canon_end_array(NULL) == CANON_INVALID_ARGUMENT);
    CHECK(canon_key(NULL, "a") == CANON_INVALID_ARGUMENT);
    CHECK(canon_u32(NULL, 1u) == CANON_INVALID_ARGUMENT);
    CHECK(canon_u64_text(NULL, 1u) == CANON_INVALID_ARGUMENT);
    CHECK(canon_string(NULL, "a") == CANON_INVALID_ARGUMENT);
    begin();
    canon_begin_object(&w);
    CHECK(canon_key(&w, NULL) == CANON_INVALID_ARGUMENT);
    CHECK(canon_string(&w, NULL) == CANON_INVALID_ARGUMENT);
    begin();
    canon_begin_object(&w);
    char longkey[CANON_MAX_KEY + 2];
    memset(longkey, 'k', sizeof longkey);
    longkey[sizeof longkey - 1u] = '\0';
    CHECK(canon_key(&w, longkey) == CANON_BAD_KEY_ORDER);
    PASS("limits_overflow_depth_and_null_arguments");
}

static void test_failed_writer_gives_no_hash(void)
{
    char hex[SHA256_HEX_SIZE] = "unchanged";
    size_t n = 7u;
    begin();
    canon_begin_object(&w);
    canon_key(&w, "b");
    canon_u32(&w, 1u);
    canon_key(&w, "a");
    canon_end_object(&w);
    CHECK(canon_state_hash(&w, hex) == CANON_BAD_KEY_ORDER && strcmp(hex, "unchanged") == 0);
    CHECK(canon_finish(&w, &n) == CANON_BAD_KEY_ORDER && n == 7u);
    CHECK(canon_finish(NULL, &n) == CANON_INVALID_ARGUMENT && canon_finish(&w, NULL) == CANON_INVALID_ARGUMENT);
    CHECK(canon_state_hash(&w, NULL) == CANON_INVALID_ARGUMENT);
    PASS("a_failed_writer_never_yields_a_hash");
}

static void test_null_input_stops_writes(void)
{
    char hex[SHA256_HEX_SIZE] = "unchanged";
    size_t n = 7u;
    begin();
    canon_begin_array(&w);
    canon_u32(&w, 1u);
    CHECK(canon_string(&w, NULL) == CANON_INVALID_ARGUMENT);
    CHECK(canon_u32(&w, 2u) == CANON_INVALID_ARGUMENT);
    CHECK(canon_end_array(&w) == CANON_INVALID_ARGUMENT);
    CHECK(canon_finish(&w, &n) == CANON_INVALID_ARGUMENT && n == 7u);
    CHECK(canon_state_hash(&w, hex) == CANON_INVALID_ARGUMENT && strcmp(hex, "unchanged") == 0);

    begin();
    canon_begin_object(&w);
    CHECK(canon_key(&w, NULL) == CANON_INVALID_ARGUMENT);
    CHECK(canon_end_object(&w) == CANON_INVALID_ARGUMENT);
    CHECK(canon_state_hash(&w, hex) == CANON_INVALID_ARGUMENT && strcmp(hex, "unchanged") == 0);

    begin();
    CHECK(canon_end_array(&w) == CANON_BAD_STATE);
    CHECK(canon_key(&w, NULL) == CANON_BAD_STATE);
    CHECK(canon_string(&w, NULL) == CANON_BAD_STATE);
    PASS("null_input_preserves_the_first_writer_error");
}

int main(void)
{
    test_sha256_vectors();
    test_golden_state_hashes();
    test_key_order_is_enforced();
    test_misplaced_values();
    test_arrays_and_strings();
    test_limits_and_arguments();
    test_failed_writer_gives_no_hash();
    test_null_input_stops_writes();
    return 0;
}
