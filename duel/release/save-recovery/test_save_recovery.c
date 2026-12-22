#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "save_recovery.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

/* An in-memory disk with a crash injector. Operation n (1-based) is where the process dies: a write stores only `torn` bytes of
 * its data, every later call fails as if the process were gone. `crash_at` 0 means no crash. */
typedef struct Disk {
    char name[3][64];
    char data[3][CKPT_ENCODED_MAX];
    size_t size[3];
    int used[3];
    int ops;
    int crash_at;
    size_t torn;
    int dead;
} Disk;

static Disk disk;
static char work[CKPT_WORK_SIZE];
static DuelCore old_core, new_core, got;

static int slot(const char *path, int create)
{
    for (int i = 0; i < 3; i++) {
        if (disk.used[i] && strcmp(disk.name[i], path) == 0) {
            return i;
        }
    }
    if (!create) {
        return -1;
    }
    for (int i = 0; i < 3; i++) {
        if (!disk.used[i]) {
            disk.used[i] = 1;
            snprintf(disk.name[i], sizeof disk.name[i], "%s", path);
            disk.size[i] = 0u;
            return i;
        }
    }
    return -1;
}

/* Returns 1 when this operation must not run (already dead) and marks the crash when it is the chosen one. */
static int gate(int *crash_now)
{
    *crash_now = 0;
    if (disk.dead) {
        return 1;
    }
    disk.ops++;
    if (disk.crash_at != 0 && disk.ops == disk.crash_at) {
        disk.dead = 1;
        *crash_now = 1;
    }
    return 0;
}

static int d_write(void *c, const char *path, const void *data, size_t size)
{
    (void)c;
    int crash;
    if (gate(&crash)) {
        return 1;
    }
    int i = slot(path, 1);
    if (i < 0) {
        return 1;
    }
    size_t n = crash ? (disk.torn < size ? disk.torn : size) : size;
    memcpy(disk.data[i], data, n);
    disk.size[i] = n;
    return crash ? 1 : 0;
}

static int d_read(void *c, const char *path, void *buffer, size_t capacity, size_t *size)
{
    (void)c;
    int crash;
    if (gate(&crash) || crash) {
        return 1;
    }
    int i = slot(path, 0);
    if (i < 0 || disk.size[i] > capacity) {
        return 1;
    }
    memcpy(buffer, disk.data[i], disk.size[i]);
    *size = disk.size[i];
    return 0;
}

static int d_replace(void *c, const char *from_path, const char *to_path)
{
    (void)c;
    int crash;
    if (gate(&crash) || crash) {
        return 1;                       /* the rename is atomic: a crash leaves the old state */
    }
    int f = slot(from_path, 0);
    int t = slot(to_path, 1);
    if (f < 0 || t < 0) {
        return 1;
    }
    memcpy(disk.data[t], disk.data[f], disk.size[f]);
    disk.size[t] = disk.size[f];
    disk.used[f] = 0;
    return 0;
}

static int d_remove(void *c, const char *path)
{
    (void)c;
    int crash;
    if (gate(&crash) || crash) {
        return 1;
    }
    int i = slot(path, 0);
    if (i >= 0) {
        disk.used[i] = 0;
    }
    return 0;
}

static CheckpointStore store(void)
{
    CheckpointStore s = {NULL, d_write, d_read, d_replace, d_remove};
    return s;
}

static void make_core(DuelCore *c, uint32_t events, int pending)
{
    core_init(c);
    for (uint32_t i = 0u; i < events; i++) {
        CHECK(journal_begin(&c->journal) == JOURNAL_OK);
        CHECK(journal_append(&c->journal, 1u, 0u, i, i * 3u, NULL) == JOURNAL_OK);
        CHECK(journal_commit(&c->journal) == JOURNAL_OK);
    }
    if (pending) {
        DecisionId d = {4u};
        PlayerId p = {0u};
        CHECK(core_open_decision(c, d, p) == SUBMIT_OK);
    }
}

static int same(const DuelCore *a, const DuelCore *b)
{
    if (a->revision != b->revision || a->pending.active != b->pending.active || a->pending.id.value != b->pending.id.value ||
        a->journal.committed != b->journal.committed) {
        return 0;
    }
    for (uint32_t i = 0u; i < a->journal.committed; i++) {
        if (a->journal.events[i].value[0] != b->journal.events[i].value[0] || a->journal.events[i].id.value != b->journal.events[i].id.value) {
            return 0;
        }
    }
    return 1;
}

static void fresh_disk_with_old_save(void)
{
    CheckpointStore s = store();
    memset(&disk, 0, sizeof disk);
    CHECK(checkpoint_write(&s, "duel.ckpt", &old_core, work, sizeof work, NULL) == CKPT_OK);
    disk.ops = 0;
}

static void test_a_crash_at_any_step_leaves_the_old_or_the_new_save(void)
{
    CheckpointStore s = store();
    make_core(&old_core, 3u, 0);
    make_core(&new_core, 7u, 1);
    /* count the operations of an uninterrupted save */
    fresh_disk_with_old_save();
    CHECK(checkpoint_write(&s, "duel.ckpt", &new_core, work, sizeof work, NULL) == CKPT_OK);
    int total_ops = disk.ops;
    CHECK(total_ops == 3);
    int old_seen = 0, new_seen = 0;
    size_t torn_sizes[] = {0u, 1u, 40u, 200u, 100000u};
    for (int crash_at = 1; crash_at <= total_ops; crash_at++) {
        for (size_t t = 0u; t < sizeof torn_sizes / sizeof torn_sizes[0]; t++) {
            fresh_disk_with_old_save();
            disk.crash_at = crash_at;
            disk.torn = torn_sizes[t];
            CkptStatus w = checkpoint_write(&s, "duel.ckpt", &new_core, work, sizeof work, NULL);
            CHECK(w != CKPT_OK);
            disk.dead = 0;              /* reboot */
            disk.crash_at = 0;
            core_init(&got);
            CHECK(save_recover(&s, "duel.ckpt", work, sizeof work, &got) == SAVE_RESTORED);
            CHECK(same(&got, &old_core) || same(&got, &new_core));
            old_seen += same(&got, &old_core);
            new_seen += same(&got, &new_core);
            CHECK(slot("duel.ckpt.tmp", 0) < 0);        /* the stale temporary file is gone after recovery */
        }
    }
    CHECK(old_seen == total_ops * 5 && new_seen == 0);      /* every crash before the replace keeps the old save */
    fresh_disk_with_old_save();
    CHECK(checkpoint_write(&s, "duel.ckpt", &new_core, work, sizeof work, NULL) == CKPT_OK);
    core_init(&got);
    CHECK(save_recover(&s, "duel.ckpt", work, sizeof work, &got) == SAVE_RESTORED && same(&got, &new_core));
    PASS("a_crash_at_every_storage_step_and_every_torn_length_leaves_the_old_save_and_a_finished_save_the_new_one");
}

static void test_a_crash_right_after_the_replace_keeps_the_new_save(void)
{
    CheckpointStore s = store();
    make_core(&old_core, 3u, 0);
    make_core(&new_core, 7u, 1);
    fresh_disk_with_old_save();
    CHECK(checkpoint_write(&s, "duel.ckpt", &new_core, work, sizeof work, NULL) == CKPT_OK);
    /* the process dies here, after the last storage call: nothing more is written, so recovery sees the finished save */
    core_init(&got);
    CHECK(save_recover(&s, "duel.ckpt", work, sizeof work, &got) == SAVE_RESTORED && same(&got, &new_core));
    PASS("a_crash_after_the_replace_keeps_the_new_save");
}

static void test_first_save_interrupted_gives_no_save_not_garbage(void)
{
    CheckpointStore s = store();
    make_core(&new_core, 4u, 0);
    for (int crash_at = 1; crash_at <= 3; crash_at++) {
        memset(&disk, 0, sizeof disk);
        disk.crash_at = crash_at;
        disk.torn = 50u;
        CHECK(checkpoint_write(&s, "duel.ckpt", &new_core, work, sizeof work, NULL) != CKPT_OK);
        disk.dead = 0;
        disk.crash_at = 0;
        make_core(&got, 1u, 0);
        DuelCore keep = got;
        CHECK(save_recover(&s, "duel.ckpt", work, sizeof work, &got) == SAVE_NONE && same(&got, &keep));
        CHECK(slot("duel.ckpt.tmp", 0) < 0);
    }
    PASS("an_interrupted_first_save_is_reported_as_no_save_and_the_target_is_untouched");
}

static void test_a_corrupt_main_file_is_reported_not_loaded(void)
{
    CheckpointStore s = store();
    make_core(&old_core, 3u, 0);
    fresh_disk_with_old_save();
    int i = slot("duel.ckpt", 0);
    CHECK(i >= 0);
    disk.data[i][20] ^= 1;
    make_core(&got, 2u, 1);
    DuelCore keep = got;
    CHECK(save_recover(&s, "duel.ckpt", work, sizeof work, &got) == SAVE_CORRUPT && same(&got, &keep));
    disk.size[i] = disk.size[i] / 2u;
    CHECK(save_recover(&s, "duel.ckpt", work, sizeof work, &got) == SAVE_CORRUPT && same(&got, &keep));
    disk.size[i] = 0u;
    CHECK(save_recover(&s, "duel.ckpt", work, sizeof work, &got) == SAVE_CORRUPT && same(&got, &keep));
    PASS("a_damaged_save_file_is_reported_as_corrupt_and_never_half_loaded");
}

static void test_cleanup_failure_and_arguments(void)
{
    CheckpointStore s = store();
    CheckpointStore broken = s;
    static char longpath[CKPT_PATH_MAX + 10u];
    memset(longpath, 'a', sizeof longpath - 1u);
    make_core(&old_core, 2u, 0);
    fresh_disk_with_old_save();
    snprintf(disk.name[1], sizeof disk.name[1], "duel.ckpt.tmp");
    disk.used[1] = 1;
    disk.size[1] = 3u;
    disk.dead = 1;                       /* the disk refuses everything, so the stale file cannot be removed */
    make_core(&got, 1u, 0);
    DuelCore keep = got;
    CHECK(save_recover(&s, "duel.ckpt", work, sizeof work, &got) == SAVE_CLEANUP_FAILED && same(&got, &keep));
    disk.dead = 0;
    broken.remove = NULL;
    CHECK(save_recover(NULL, "a", work, sizeof work, &got) == SAVE_INVALID_ARGUMENT);
    CHECK(save_recover(&broken, "a", work, sizeof work, &got) == SAVE_INVALID_ARGUMENT);
    CHECK(save_recover(&s, NULL, work, sizeof work, &got) == SAVE_INVALID_ARGUMENT);
    CHECK(save_recover(&s, "", work, sizeof work, &got) == SAVE_INVALID_ARGUMENT);
    CHECK(save_recover(&s, longpath, work, sizeof work, &got) == SAVE_INVALID_ARGUMENT);
    CHECK(save_recover(&s, "a", NULL, sizeof work, &got) == SAVE_INVALID_ARGUMENT);
    CHECK(save_recover(&s, "a", work, CKPT_ENCODED_MAX - 1u, &got) == SAVE_INVALID_ARGUMENT);
    CHECK(save_recover(&s, "a", work, sizeof work, NULL) == SAVE_INVALID_ARGUMENT);
    PASS("a_stale_file_that_cannot_be_removed_and_bad_arguments_are_reported");
}

int main(void)
{
    test_a_crash_at_any_step_leaves_the_old_or_the_new_save();
    test_a_crash_right_after_the_replace_keeps_the_new_save();
    test_first_save_interrupted_gives_no_save_not_garbage();
    test_a_corrupt_main_file_is_reported_not_loaded();
    test_cleanup_failure_and_arguments();
    return 0;
}
