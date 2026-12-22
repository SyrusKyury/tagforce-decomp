#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_restore.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static char file[CKPT_ENCODED_MAX];
static char work[CKPT_WORK_SIZE];
static DuelCore source, target, before;

/* "<text>\n<hash>\n" for any text: the same sealing as the writer, so the parser and the checks behind the hash get exercised. */
static size_t seal(const char *text)
{
    static const char TAG[] = "tf1-state-hash-v1\n";
    size_t n = strlen(text);
    Sha256 ctx;
    uint8_t digest[SHA256_DIGEST_SIZE];
    sha256_init(&ctx);
    sha256_update(&ctx, TAG, sizeof TAG - 1u);
    sha256_update(&ctx, text, n);
    sha256_final(&ctx, digest);
    memcpy(file, text, n);
    file[n] = '\n';
    sha256_to_hex(digest, file + n + 1u);
    file[n + 1u + 64u] = '\n';
    return n + 66u;
}

static void make_core(DuelCore *c, uint32_t events, int pending)
{
    core_init(c);
    /* Exercise full legacy checkpoints by opening before the final journal slots fill. */
    if (pending) {
        DecisionId d = {7u};
        PlayerId p = {1u};
        CHECK(core_open_decision(c, d, p) == SUBMIT_OK);
    }
    for (uint32_t i = 0u; i < events; i++) {
        CHECK(journal_begin(&c->journal) == JOURNAL_OK);
        CHECK(journal_append(&c->journal, 1u, (uint8_t)(i % 2u), i, 4000000000u + i, NULL) == JOURNAL_OK);
        CHECK(journal_commit(&c->journal) == JOURNAL_OK);
    }
}

static int same_core(const DuelCore *a, const DuelCore *b)
{
    if (a->revision != b->revision || a->pending.active != b->pending.active || a->pending.id.value != b->pending.id.value ||
        a->pending.actor.value != b->pending.actor.value || a->pending.revision != b->pending.revision ||
        a->journal.committed != b->journal.committed || a->journal.staged != b->journal.staged || a->journal.open != b->journal.open ||
        a->journal.ids.last != b->journal.ids.last) {
        return 0;
    }
    for (uint32_t i = 0u; i < a->journal.committed; i++) {
        const JournalEvent *x = &a->journal.events[i];
        const JournalEvent *y = &b->journal.events[i];
        if (x->id.value != y->id.value || x->kind != y->kind || x->actor != y->actor || x->value[0] != y->value[0] || x->value[1] != y->value[1]) {
            return 0;
        }
    }
    return 1;
}

static void test_round_trip_with_a_pending_decision(void)
{
    size_t len = 0u;
    make_core(&source, 5u, 1);
    CHECK(checkpoint_encode(&source, file, sizeof file, &len, NULL) == CKPT_OK);
    core_init(&target);
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_OK);
    CHECK(same_core(&source, &target));
    static char again[CKPT_ENCODED_MAX];
    size_t len2 = 0u;
    CHECK(checkpoint_encode(&target, again, sizeof again, &len2, NULL) == CKPT_OK && len2 == len && memcmp(again, file, len) == 0);
    /* the restored duel works: the pending decision is answerable and the next event gets the next id */
    SubmittedDecision who = {{7u}, 1u, {1u}};
    Action act = {2u, {0u, 0u}};
    CHECK(duel_submit(&target, &who, &act, NULL) == SUBMIT_OK && journal_count(&target.journal) == 6u);
    JournalEvent e;
    CHECK(journal_get(&target.journal, 5u, &e) == JOURNAL_OK && e.id.value == 6u);
    PASS("a_restored_duel_equals_the_saved_one_re_encodes_identically_and_keeps_playing");
}

static void test_empty_and_full_journals(void)
{
    size_t len = 0u;
    make_core(&source, 0u, 0);
    CHECK(checkpoint_encode(&source, file, sizeof file, &len, NULL) == CKPT_OK);
    make_core(&target, 3u, 1);
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_OK && same_core(&source, &target) && journal_count(&target.journal) == 0u);
    make_core(&source, JOURNAL_CAPACITY, 1);
    CHECK(checkpoint_encode(&source, file, sizeof file, &len, NULL) == CKPT_OK);
    core_init(&target);
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_OK && same_core(&source, &target));
    PASS("an_empty_journal_and_a_full_one_both_restore");
}

static void test_a_damaged_file_is_refused_and_the_target_is_untouched(void)
{
    size_t len = 0u;
    make_core(&source, 4u, 1);
    CHECK(checkpoint_encode(&source, file, sizeof file, &len, NULL) == CKPT_OK);
    make_core(&target, 2u, 0);
    before = target;
    file[12] ^= 1;
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_BAD_HASH && same_core(&before, &target));
    file[12] ^= 1;
    CHECK(checkpoint_restore(file, len - 1u, &target) == CKPT_RESTORE_BAD_HASH && same_core(&before, &target));
    CHECK(checkpoint_restore(file, 10u, &target) == CKPT_RESTORE_BAD_HASH && same_core(&before, &target));
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_OK);
    PASS("a_changed_or_truncated_file_fails_the_hash_check_and_changes_nothing");
}

static void test_another_schema_major_is_refused_before_anything_else(void)
{
    make_core(&target, 2u, 0);
    before = target;
    size_t len = seal("{\"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":2}");
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_INCOMPATIBLE && same_core(&before, &target));
    len = seal("{\"future\":[1,2,3],\"version\":3}");        /* a newer layout is never parsed */
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_INCOMPATIBLE && same_core(&before, &target));
    len = seal("{\"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":0}");
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_INCOMPATIBLE);
    len = seal("{\"events\":[]}");
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_BAD_FORMAT);        /* no version at all */
    len = seal("{\"version\":x}");
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_BAD_FORMAT);
    PASS("a_schema_major_other_than_one_is_refused_without_reading_the_rest");
}

static void test_only_the_exact_format_parses(void)
{
    static const char *const bad[] = {
        "{\"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1} ",
        "{ \"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"events\":[],\"revision\":0,\"version\":1}",
        "{\"events\":[],\"pending\":{\"actor\":0,\"active\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[[01,1,0,0,0]],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[[1,1,0,0,4294967296]],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[[1,1,0,0]],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[[1,65536,0,0,0]],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":1,\"version\":1}",
        "{\"events\":[[1,1,256,0,0]],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":1,\"version\":1}",
        "{\"events\":[[-1,1,0,0,0]],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":2,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":,\"version\":1}",
        "{\"events\":[,],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}}",
        "[]version\":1",
        "\"version\":1"};
    make_core(&target, 2u, 0);
    before = target;
    for (size_t i = 0u; i < sizeof bad / sizeof bad[0]; i++) {
        size_t len = seal(bad[i]);
        CkptRestoreStatus st = checkpoint_restore(file, len, &target);
        if (st != CKPT_RESTORE_BAD_FORMAT) {
            printf("case %zu gave %d\n", i, (int)st);
        }
        CHECK(st == CKPT_RESTORE_BAD_FORMAT && same_core(&before, &target));
    }
    size_t len = seal("{\"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}");
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_OK);
    PASS("only_the_exact_documented_structure_parses");
}

static void test_too_many_events_is_a_format_error(void)
{
    static char big[CKPT_ENCODED_MAX];
    size_t at = 0u;
    at += (size_t)snprintf(big + at, sizeof big - at, "{\"events\":[");
    for (uint32_t i = 1u; i <= JOURNAL_CAPACITY + 1u; i++) {
        at += (size_t)snprintf(big + at, sizeof big - at, "%s[%u,1,0,0,0]", i == 1u ? "" : ",", i);
    }
    snprintf(big + at, sizeof big - at, "],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}");
    size_t len = seal(big);
    make_core(&target, 1u, 0);
    before = target;
    CHECK(checkpoint_restore(file, len, &target) == CKPT_RESTORE_BAD_FORMAT && same_core(&before, &target));
    PASS("more_events_than_the_journal_holds_is_refused");
}

static void test_invariants_are_checked(void)
{
    static const char *const bad[] = {
        "{\"events\":[[2,1,0,0,0]],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[[1,1,0,0,0],[1,1,0,0,0]],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":1,\"actor\":0,\"id\":0,\"revision\":1},\"revision\":1,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":1,\"actor\":0,\"id\":5,\"revision\":3},\"revision\":2,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":1,\"actor\":9,\"id\":5,\"revision\":1},\"revision\":1,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":1,\"actor\":0,\"id\":5,\"revision\":0},\"revision\":1,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":0,\"actor\":1,\"id\":0,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":4,\"revision\":0},\"revision\":0,\"version\":1}",
        "{\"events\":[],\"pending\":{\"active\":0,\"actor\":0,\"id\":0,\"revision\":2},\"revision\":2,\"version\":1}"};
    make_core(&target, 2u, 1);
    before = target;
    for (size_t i = 0u; i < sizeof bad / sizeof bad[0]; i++) {
        size_t len = seal(bad[i]);
        CkptRestoreStatus st = checkpoint_restore(file, len, &target);
        if (st != CKPT_RESTORE_INCONSISTENT) {
            printf("case %zu gave %d\n", i, (int)st);
        }
        CHECK(st == CKPT_RESTORE_INCONSISTENT && same_core(&before, &target));
    }
    PASS("event_ids_and_pending_decision_fields_must_be_consistent");
}


static void test_read_through_a_store(void)
{
    CheckpointStore st = checkpoint_stdio_store();
    const char *path = "w05f_test.ckpt";
    char tmp[64];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    (void)remove(path);
    (void)remove(tmp);
    make_core(&source, 9u, 1);
    CHECK(checkpoint_write(&st, path, &source, work, sizeof work, NULL) == CKPT_OK);
    core_init(&target);
    CHECK(checkpoint_read(&st, path, work, sizeof work, &target) == CKPT_RESTORE_OK && same_core(&source, &target));
    make_core(&target, 1u, 0);
    before = target;
    CHECK(checkpoint_read(&st, "w05f_missing.ckpt", work, sizeof work, &target) == CKPT_RESTORE_READ_FAILED && same_core(&before, &target));
    CHECK(st.remove(NULL, path) == 0);
    PASS("a_checkpoint_written_to_a_file_is_read_back_and_a_missing_file_is_reported");
}

static void test_arguments(void)
{
    CheckpointStore st = checkpoint_stdio_store();
    CheckpointStore broken = st;
    size_t len = 0u;
    make_core(&source, 1u, 0);
    CHECK(checkpoint_encode(&source, file, sizeof file, &len, NULL) == CKPT_OK);
    broken.read = NULL;
    CHECK(checkpoint_restore(NULL, len, &target) == CKPT_RESTORE_INVALID_ARGUMENT);
    CHECK(checkpoint_restore(file, len, NULL) == CKPT_RESTORE_INVALID_ARGUMENT);
    CHECK(checkpoint_read(NULL, "a", work, sizeof work, &target) == CKPT_RESTORE_INVALID_ARGUMENT);
    CHECK(checkpoint_read(&broken, "a", work, sizeof work, &target) == CKPT_RESTORE_INVALID_ARGUMENT);
    CHECK(checkpoint_read(&st, NULL, work, sizeof work, &target) == CKPT_RESTORE_INVALID_ARGUMENT);
    CHECK(checkpoint_read(&st, "a", NULL, sizeof work, &target) == CKPT_RESTORE_INVALID_ARGUMENT);
    CHECK(checkpoint_read(&st, "a", work, CKPT_ENCODED_MAX - 1u, &target) == CKPT_RESTORE_INVALID_ARGUMENT);
    CHECK(checkpoint_read(&st, "a", work, sizeof work, NULL) == CKPT_RESTORE_INVALID_ARGUMENT);
    PASS("null_and_undersized_arguments_are_refused");
}

static void test_round_trip_right_after_an_answer(void)
{
    size_t n = 0u;
    core_init(&source);
    core_init(&target);
    CHECK(core_open_decision(&source, (DecisionId){7u}, (PlayerId){1u}) == SUBMIT_OK);
    SubmittedDecision who = {{7u}, source.pending.revision, {1u}};
    Action action = {2u, {0u, 0u}};
    CHECK(duel_submit(&source, &who, &action, NULL) == SUBMIT_OK && !source.pending.active);
    CHECK(checkpoint_encode(&source, file, sizeof file, &n, NULL) == CKPT_OK);
    CHECK(checkpoint_restore(file, n, &target) == CKPT_RESTORE_OK && target.revision == source.revision && journal_count(&target.journal) == 1u);
    PASS("a_duel_saved_right_after_an_answer_can_be_restored");
}

int main(void)
{
    test_round_trip_with_a_pending_decision();
    test_empty_and_full_journals();
    test_a_damaged_file_is_refused_and_the_target_is_untouched();
    test_another_schema_major_is_refused_before_anything_else();
    test_only_the_exact_format_parses();
    test_too_many_events_is_a_format_error();
    test_invariants_are_checked();
    test_read_through_a_store();
    test_arguments();
    test_round_trip_right_after_an_answer();
    return 0;
}
