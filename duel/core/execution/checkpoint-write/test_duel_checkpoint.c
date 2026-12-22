#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_checkpoint.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static char work[CKPT_WORK_SIZE];
static DuelCore core;

/* An in-memory store with two files and a failure injector: the n-th call (1-based, over all operations) fails. */
typedef struct Mem {
    char name[2][64];
    char data[2][CKPT_ENCODED_MAX];
    size_t size[2];
    int used[2];
    int calls;
    int fail_at;
    int corrupt_read;
} Mem;

static Mem mem;

static int slot(const char *path, int create)
{
    for (int i = 0; i < 2; i++) {
        if (mem.used[i] && strcmp(mem.name[i], path) == 0) {
            return i;
        }
    }
    if (!create) {
        return -1;
    }
    for (int i = 0; i < 2; i++) {
        if (!mem.used[i]) {
            mem.used[i] = 1;
            snprintf(mem.name[i], sizeof mem.name[i], "%s", path);
            mem.size[i] = 0u;
            return i;
        }
    }
    return -1;
}

static int failing(void)
{
    mem.calls++;
    return mem.fail_at != 0 && mem.calls == mem.fail_at;
}

static int m_write(void *c, const char *path, const void *data, size_t size)
{
    (void)c;
    if (failing()) {
        return 1;
    }
    int i = slot(path, 1);
    if (i < 0) {
        return 1;
    }
    memcpy(mem.data[i], data, size);
    mem.size[i] = size;
    return 0;
}

static int m_read(void *c, const char *path, void *buffer, size_t capacity, size_t *size)
{
    (void)c;
    if (failing()) {
        return 1;
    }
    int i = slot(path, 0);
    if (i < 0 || mem.size[i] > capacity) {
        return 1;
    }
    memcpy(buffer, mem.data[i], mem.size[i]);
    if (mem.corrupt_read && mem.size[i] > 10u) {
        ((char *)buffer)[5] ^= 1;
    }
    *size = mem.size[i];
    return 0;
}

static int m_replace(void *c, const char *from_path, const char *to_path)
{
    (void)c;
    if (failing()) {
        return 1;
    }
    int f = slot(from_path, 0);
    if (f < 0) {
        return 1;
    }
    int t = slot(to_path, 1);
    if (t < 0) {
        return 1;
    }
    memcpy(mem.data[t], mem.data[f], mem.size[f]);
    mem.size[t] = mem.size[f];
    mem.used[f] = 0;
    return 0;
}

static int m_remove(void *c, const char *path)
{
    (void)c;
    int i = slot(path, 0);
    if (i >= 0) {
        mem.used[i] = 0;
    }
    return 0;
}

static CheckpointStore mem_store(void)
{
    CheckpointStore s = {NULL, m_write, m_read, m_replace, m_remove};
    return s;
}

static void reset_mem(void)
{
    memset(&mem, 0, sizeof mem);
}

static void make_core(uint32_t events, int pending)
{
    core_init(&core);
    /* Exercise full legacy checkpoints by opening before the final journal slots fill. */
    if (pending) {
        DecisionId d = {7u};
        PlayerId p = {1u};
        CHECK(core_open_decision(&core, d, p) == SUBMIT_OK);
    }
    for (uint32_t i = 0u; i < events; i++) {
        CHECK(journal_begin(&core.journal) == JOURNAL_OK);
        CHECK(journal_append(&core.journal, 1u, (uint8_t)(i % 2u), i, 4000000000u + i, NULL) == JOURNAL_OK);
        CHECK(journal_commit(&core.journal) == JOURNAL_OK);
    }
}

static void test_encode_matches_the_documented_form(void)
{
    static char out[CKPT_ENCODED_MAX];
    size_t len = 0u;
    char hex[SHA256_HEX_SIZE];
    make_core(2u, 1);
    CHECK(checkpoint_encode(&core, out, sizeof out, &len, hex) == CKPT_OK);
    const char *want = "{\"events\":[[1,1,0,0,4000000000],[2,1,1,1,4000000001]],\"pending\":{\"active\":1,\"actor\":1,\"id\":7,\"revision\":1},\"revision\":1,\"version\":1}\n";
    CHECK(strncmp(out, want, strlen(want)) == 0);
    CHECK(len == strlen(want) + 64u + 1u && out[len - 1u] == '\n' && memcmp(out + strlen(want), hex, 64u) == 0);
    CHECK(checkpoint_verify(out, len));
    CHECK(checkpoint_encode(&core, out, sizeof out, &len, NULL) == CKPT_OK);
    PASS("encode_writes_sorted_canonical_text_then_the_state_hash");
}

static void test_encode_is_deterministic_and_sensitive(void)
{
    static char a[CKPT_ENCODED_MAX], b[CKPT_ENCODED_MAX];
    size_t la = 0u, lb = 0u;
    make_core(5u, 0);
    CHECK(checkpoint_encode(&core, a, sizeof a, &la, NULL) == CKPT_OK && checkpoint_encode(&core, b, sizeof b, &lb, NULL) == CKPT_OK);
    CHECK(la == lb && memcmp(a, b, la) == 0);
    make_core(5u, 1);
    CHECK(checkpoint_encode(&core, b, sizeof b, &lb, NULL) == CKPT_OK && (la != lb || memcmp(a, b, la) != 0));
    PASS("the_same_state_gives_the_same_bytes_and_another_state_other_bytes");
}

static void test_verify_rejects_damaged_data(void)
{
    static char out[CKPT_ENCODED_MAX];
    size_t len = 0u;
    make_core(3u, 1);
    CHECK(checkpoint_encode(&core, out, sizeof out, &len, NULL) == CKPT_OK && checkpoint_verify(out, len));
    out[10] ^= 1;
    CHECK(!checkpoint_verify(out, len));
    out[10] ^= 1;
    CHECK(checkpoint_verify(out, len));
    CHECK(!checkpoint_verify(out, len - 1u));
    CHECK(!checkpoint_verify(out, 10u) && !checkpoint_verify(NULL, 100u) && !checkpoint_verify(out, 0u));
    out[len - 5u] = out[len - 5u] == '0' ? '1' : '0';
    CHECK(!checkpoint_verify(out, len));
    PASS("verify_rejects_a_changed_text_a_changed_hash_and_a_truncation");
}

static void test_write_replaces_the_old_checkpoint(void)
{
    reset_mem();
    CheckpointStore st = mem_store();
    char hex[SHA256_HEX_SIZE];
    make_core(3u, 0);
    CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, hex) == CKPT_OK);
    int i = slot("duel.ckpt", 0);
    CHECK(i >= 0 && checkpoint_verify(mem.data[i], mem.size[i]) && slot("duel.ckpt.tmp", 0) < 0);
    make_core(6u, 1);
    CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, NULL) == CKPT_OK);
    i = slot("duel.ckpt", 0);
    CHECK(i >= 0 && strstr(mem.data[i], "[6,1,1,5") != NULL && slot("duel.ckpt.tmp", 0) < 0);
    PASS("a_successful_write_replaces_the_checkpoint_and_leaves_no_temporary_file");
}

static void test_every_failure_leaves_the_old_checkpoint_untouched(void)
{
    static char old_bytes[CKPT_ENCODED_MAX];
    CheckpointStore st = mem_store();
    for (int fail = 1; fail <= 4; fail++) {
        reset_mem();
        make_core(3u, 0);
        CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, NULL) == CKPT_OK);
        int i = slot("duel.ckpt", 0);
        size_t old_size = mem.size[i];
        memcpy(old_bytes, mem.data[i], old_size);
        make_core(8u, 1);
        mem.calls = 0;
        mem.fail_at = fail;                  /* 1 write, 2 read, 3 replace */
        CkptStatus r = checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, NULL);
        i = slot("duel.ckpt", 0);
        if (fail == 1) {
            CHECK(r == CKPT_WRITE_FAILED);
        } else if (fail == 2) {
            CHECK(r == CKPT_VERIFY_FAILED);
        } else if (fail == 3) {
            CHECK(r == CKPT_REPLACE_FAILED);
        } else {
            CHECK(r == CKPT_OK);             /* the fourth call does not exist: nothing failed */
            continue;
        }
        CHECK(i >= 0 && mem.size[i] == old_size && memcmp(mem.data[i], old_bytes, old_size) == 0);
        CHECK(slot("duel.ckpt.tmp", 0) < 0);
    }
    PASS("a_failed_write_read_back_or_replace_leaves_the_previous_checkpoint_and_no_temporary_file");
}

static void test_corrupt_read_back_is_caught(void)
{
    reset_mem();
    CheckpointStore st = mem_store();
    make_core(3u, 0);
    mem.corrupt_read = 1;
    CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, NULL) == CKPT_VERIFY_FAILED);
    CHECK(slot("duel.ckpt", 0) < 0 && slot("duel.ckpt.tmp", 0) < 0);
    PASS("a_checkpoint_that_reads_back_wrong_is_never_published");
}

static void test_not_safe_while_a_transaction_is_open(void)
{
    reset_mem();
    CheckpointStore st = mem_store();
    make_core(2u, 0);
    CHECK(journal_begin(&core.journal) == JOURNAL_OK && journal_append(&core.journal, 1u, 0u, 1u, 1u, NULL) == JOURNAL_OK);
    CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, NULL) == CKPT_NOT_SAFE);
    CHECK(mem.calls == 0 && slot("duel.ckpt", 0) < 0 && slot("duel.ckpt.tmp", 0) < 0);
    CHECK(journal_discard(&core.journal) == JOURNAL_OK);
    CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, NULL) == CKPT_OK);
    PASS("nothing_is_written_while_a_journal_transaction_is_open");
}

static void test_a_full_journal_fits(void)
{
    reset_mem();
    CheckpointStore st = mem_store();
    make_core(JOURNAL_CAPACITY, 1);
    CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, NULL) == CKPT_OK);
    int i = slot("duel.ckpt", 0);
    CHECK(i >= 0 && mem.size[i] < CKPT_ENCODED_MAX && checkpoint_verify(mem.data[i], mem.size[i]));
    static char tiny[200];
    size_t len = 0u;
    CHECK(checkpoint_encode(&core, tiny, sizeof tiny, &len, NULL) == CKPT_ENCODE_FAILED);
    PASS("a_full_journal_fits_the_work_buffer_and_a_small_buffer_is_reported");
}

static void test_the_stdio_store_writes_a_real_file(void)
{
    CheckpointStore st = checkpoint_stdio_store();
    const char *path = "w05e_test.ckpt";
    char tmp[64];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    (void)remove(path);
    (void)remove(tmp);
    make_core(4u, 1);
    CHECK(checkpoint_write(&st, path, &core, work, sizeof work, NULL) == CKPT_OK);
    make_core(7u, 0);
    CHECK(checkpoint_write(&st, path, &core, work, sizeof work, NULL) == CKPT_OK);
    static char back[CKPT_ENCODED_MAX];
    size_t n = 0u;
    CHECK(st.read(NULL, path, back, sizeof back, &n) == 0 && checkpoint_verify(back, n) && strstr(back, "[7,1,0,6") != NULL);
    FILE *f = fopen(tmp, "rb");
    CHECK(f == NULL);
    CHECK(st.read(NULL, "w05e_missing.ckpt", back, sizeof back, &n) != 0);
    CHECK(st.remove(NULL, "w05e_missing.ckpt") == 0);
    CHECK(st.write(NULL, "no_such_dir/x/y.ckpt", "a", 1u) != 0);
    CHECK(checkpoint_write(&st, "no_such_dir/x/y.ckpt", &core, work, sizeof work, NULL) == CKPT_WRITE_FAILED);
    CHECK(st.remove(NULL, path) == 0);
    PASS("the_stdio_store_replaces_a_real_file_and_reports_missing_files_and_directories");
}

static void test_arguments(void)
{
    reset_mem();
    CheckpointStore st = mem_store();
    CheckpointStore broken = st;
    char hex[SHA256_HEX_SIZE];
    static char longpath[CKPT_PATH_MAX + 10u];
    memset(longpath, 'a', sizeof longpath - 1u);
    make_core(1u, 0);
    broken.replace = NULL;
    CHECK(checkpoint_write(NULL, "a", &core, work, sizeof work, hex) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_write(&broken, "a", &core, work, sizeof work, hex) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_write(&st, NULL, &core, work, sizeof work, hex) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_write(&st, "", &core, work, sizeof work, hex) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_write(&st, longpath, &core, work, sizeof work, hex) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_write(&st, "a", NULL, work, sizeof work, hex) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_write(&st, "a", &core, NULL, sizeof work, hex) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_write(&st, "a", &core, work, CKPT_WORK_SIZE - 1u, hex) == CKPT_INVALID_ARGUMENT);
    CHECK(mem.calls == 0);
    size_t len = 0u;
    CHECK(checkpoint_encode(NULL, work, 100u, &len, NULL) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_encode(&core, NULL, 100u, &len, NULL) == CKPT_INVALID_ARGUMENT);
    CHECK(checkpoint_encode(&core, work, 100u, NULL, NULL) == CKPT_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused_before_any_storage_call");
}

int main(void)
{
    test_encode_matches_the_documented_form();
    test_encode_is_deterministic_and_sensitive();
    test_verify_rejects_damaged_data();
    test_write_replaces_the_old_checkpoint();
    test_every_failure_leaves_the_old_checkpoint_untouched();
    test_corrupt_read_back_is_caught();
    test_not_safe_while_a_transaction_is_open();
    test_a_full_journal_fits();
    test_the_stdio_store_writes_a_real_file();
    test_arguments();
    return 0;
}
