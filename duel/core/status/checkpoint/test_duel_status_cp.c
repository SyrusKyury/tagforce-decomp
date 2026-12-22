#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_status_cp.h"
#include "../../execution/serialize/duel_serialize.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

typedef struct World {
    StatusStore st;
    Schedule sc;
    EffectBook bk;
    StatusId copy_status;       /* the status standing for the copied effect's contribution */
    StatusId delayed;           /* the delayed operation, expressed as a deadline of its own */
    CopyId copy;
    uint32_t log[16];           /* event sequence: what expired, in order */
    uint32_t log_count;
    uint32_t op_runs;
    uint32_t copy_expiries;
} World;

static uint8_t buf[STCP_MAX_BYTES];

static void build(World *w)
{
    StatusSpec s;
    uint32_t donor[1] = {100u}, recip[1] = {200u};
    memset(w, 0, sizeof *w);
    status_init(&w->st);
    sched_init(&w->sc);
    book_init(&w->bk);
    CHECK(book_set_printed(&w->bk, 1u, donor, 1u) == BOOK_OK && book_set_printed(&w->bk, 2u, recip, 1u) == BOOK_OK);
    CHECK(book_copy(&w->bk, 2u, 1u, COPY_SNAPSHOT, COPY_APPEND, &w->copy) == BOOK_OK);
    memset(&s, 0, sizeof s);
    s.source_effect = 50u;
    s.beneficiary.instance.value = 2u;
    s.beneficiary.incarnation.value = 1u;
    s.kind = STATUS_ATK;
    s.value = 300;
    CHECK(status_apply(&w->st, &s, &w->copy_status) == STATUS_OK);
    s.source_effect = 51u;
    s.value = 0;
    CHECK(status_apply(&w->st, &s, &w->delayed) == STATUS_OK);
    CHECK(status_suspend(&w->st, w->copy_status) == STATUS_OK);                       /* the copy is suspended */
    CHECK(sched_add(&w->sc, w->copy_status, SCHED_TURN_CLOSE, 0u, 0u, 2u, 3u, 0) == TIME_OK);   /* shared deadline: two closures */
    CHECK(sched_add(&w->sc, w->delayed, SCHED_TURN_CLOSE, 0u, 0u, 2u, 3u, 0) == TIME_OK);
}

static void advance(World *w, uint32_t turn)
{
    TimeEvent ev = {TIME_TURN_CLOSE, turn, (uint8_t)(turn % 2u), 0u};
    TimeResult r;
    StatusEntry e;
    CHECK(time_fire(&w->sc, &w->st, &ev, &r) == TIME_OK);
    if (r.expired > 0u) {
        CHECK(status_get(&w->st, w->copy_status, &e) == STATUS_OK);
        if (e.state == STATUS_EXPIRED && book_copy_expire(&w->bk, w->copy) == BOOK_OK) {
            w->copy_expiries++;
            w->log[w->log_count++] = 1000u + turn;
        }
        CHECK(status_get(&w->st, w->delayed, &e) == STATUS_OK);
        if (e.state == STATUS_EXPIRED && w->op_runs == 0u) {
            w->op_runs++;
            w->log[w->log_count++] = 2000u + turn;
        }
    }
}

static size_t save(const World *w)
{
    size_t n = 0u;
    CHECK(stcp_write(&w->st, &w->sc, &w->bk, buf, sizeof buf, &n) == STCP_OK);
    return n;
}

static void test_t26_restore_then_advance_equals_the_uninterrupted_run(void)
{
    World a, b;
    uint8_t final_a[STCP_MAX_BYTES], final_b[STCP_MAX_BYTES];
    size_t la, lb, n;
    build(&a);
    advance(&a, 4u);                                  /* turn 3 is the creation turn; closure 4 is the first counted */
    n = save(&a);                                     /* checkpoint just before the shared deadline */
    advance(&a, 5u);                                  /* the second counted closure: deadline */
    advance(&a, 6u);                                  /* a further one: must change nothing */
    la = save(&a);
    memcpy(final_a, buf, la);
    CHECK(a.copy_expiries == 1u && a.op_runs == 1u);
    /* restart from the checkpoint in a fresh world */
    memset(&b, 0, sizeof b);
    CHECK(stcp_restore(&b.st, &b.sc, &b.bk, buf, 0u) == STCP_TRUNCATED);
    build(&a);
    advance(&a, 4u);
    n = save(&a);
    memcpy(final_b, buf, n);
    memset(&b, 0, sizeof b);
    CHECK(stcp_restore(&b.st, &b.sc, &b.bk, final_b, n) == STCP_OK);
    b.copy_status = a.copy_status;
    b.delayed = a.delayed;
    b.copy = a.copy;
    advance(&b, 5u);
    advance(&b, 6u);
    lb = save(&b);
    CHECK(la == lb && memcmp(final_a, buf, lb) == 0);          /* same final state, byte for byte */
    CHECK(b.copy_expiries == 1u && b.op_runs == 1u && b.log_count == 2u && b.log[0] == 1005u && b.log[1] == 2005u);
    PASS("t26_restore_at_the_deadline_then_advancing_twice_matches_the_uninterrupted_run");
}

static void test_writing_is_deterministic_and_a_restored_state_rewrites_the_same_bytes(void)
{
    World a;
    StatusStore st;
    Schedule sc;
    EffectBook bk;
    uint8_t first[STCP_MAX_BYTES];
    size_t n1, n2;
    build(&a);
    n1 = save(&a);
    memcpy(first, buf, n1);
    n2 = save(&a);
    CHECK(n1 == n2 && memcmp(first, buf, n1) == 0);
    CHECK(stcp_restore(&st, &sc, &bk, first, n1) == STCP_OK);
    CHECK(stcp_write(&st, &sc, &bk, buf, sizeof buf, &n2) == STCP_OK && n1 == n2 && memcmp(first, buf, n1) == 0);
    PASS("the_same_state_writes_the_same_bytes_and_restore_then_write_is_a_fixed_point");
}

static void test_a_fired_deadline_can_be_restored(void)
{
    World a, b;
    size_t n;
    build(&a);
    advance(&a, 4u);
    advance(&a, 5u);                                  /* both deadlines fired: remaining 0, no longer live */
    n = save(&a);
    memset(&b, 0, sizeof b);
    CHECK(stcp_restore(&b.st, &b.sc, &b.bk, buf, n) == STCP_OK && b.sc.count == 2u && sched_pending(&b.sc) == 0u);
    a.sc.entry[0].live = 1u;                          /* a live deadline with nothing left is still impossible */
    n = save(&a);
    CHECK(stcp_restore(&b.st, &b.sc, &b.bk, buf, n) == STCP_INVALID_CONTENT);
    PASS("a_checkpoint_after_a_deadline_fired_can_be_restored");
}

static void test_damage_is_refused_and_nothing_changes(void)
{
    World a;
    StatusStore st;
    Schedule sc;
    EffectBook bk;
    StatusStore st0;
    Schedule sc0;
    EffectBook bk0;
    uint8_t good[STCP_MAX_BYTES], bad[STCP_MAX_BYTES];
    size_t n;
    build(&a);
    n = save(&a);
    memcpy(good, buf, n);
    status_init(&st);
    sched_init(&sc);
    book_init(&bk);
    st0 = st;
    sc0 = sc;
    bk0 = bk;
    memcpy(bad, good, n);
    bad[0] = 'X';
    CHECK(stcp_restore(&st, &sc, &bk, bad, n) == STCP_BAD_MAGIC);
    memcpy(bad, good, n);
    bad[4] = 2u;
    CHECK(stcp_restore(&st, &sc, &bk, bad, n) == STCP_BAD_VERSION);
    memcpy(bad, good, n);
    bad[20] ^= 0x01u;
    CHECK(stcp_restore(&st, &sc, &bk, bad, n) == STCP_BAD_HASH);
    CHECK(stcp_restore(&st, &sc, &bk, good, n - 1u) == STCP_BAD_HASH);
    CHECK(stcp_restore(&st, &sc, &bk, good, 10u) == STCP_TRUNCATED);
    CHECK(memcmp(&st, &st0, sizeof st) == 0 && memcmp(&sc, &sc0, sizeof sc) == 0 && memcmp(&bk, &bk0, sizeof bk) == 0);
    PASS("a_damaged_checkpoint_is_refused_by_magic_version_hash_or_length_and_changes_nothing");
}

static size_t rehash(uint8_t *img, size_t n)
{
    Sha256 h;
    sha256_init(&h);
    sha256_update(&h, img + 8u, n - 8u - SHA256_DIGEST_SIZE);
    sha256_final(&h, img + n - SHA256_DIGEST_SIZE);
    return n;
}

static void test_valid_hash_with_invalid_content_is_refused(void)
{
    World a;
    StatusStore st;
    Schedule sc;
    EffectBook bk;
    StatusStore st0;
    uint8_t good[STCP_MAX_BYTES], bad[STCP_MAX_BYTES];
    size_t n;
    build(&a);
    n = save(&a);
    memcpy(good, buf, n);
    status_init(&st);
    sched_init(&sc);
    book_init(&bk);
    st0 = st;
    /* body layout: count@8, next_sequence@12, entry0: id@16 ... state@16+44 */
    memcpy(bad, good, n);
    bad[8] = 200u;                                       /* count beyond STATUS_MAX */
    rehash(bad, n);
    CHECK(stcp_restore(&st, &sc, &bk, bad, n) == STCP_INVALID_CONTENT);
    memcpy(bad, good, n);
    bad[16] = 9u;                                        /* id not consecutive */
    rehash(bad, n);
    CHECK(stcp_restore(&st, &sc, &bk, bad, n) == STCP_INVALID_CONTENT);
    memcpy(bad, good, n);
    bad[16 + 44] = 7u;                                   /* unknown state */
    rehash(bad, n);
    CHECK(stcp_restore(&st, &sc, &bk, bad, n) == STCP_INVALID_CONTENT);
    memcpy(bad, good, n);
    bad[n - SHA256_DIGEST_SIZE - 1u] = 9u;               /* a grant/copy field out of range or trailing damage */
    rehash(bad, n);
    CHECK(stcp_restore(&st, &sc, &bk, bad, n) != STCP_OK);
    CHECK(memcmp(&st, &st0, sizeof st) == 0);
    PASS("a_checkpoint_with_a_correct_hash_but_impossible_values_is_refused_all_or_nothing");
}

static void test_write_limits_and_arguments(void)
{
    World a;
    StatusStore st;
    Schedule sc;
    EffectBook bk;
    size_t n = 0u, need;
    build(&a);
    CHECK(stcp_write(&a.st, &a.sc, &a.bk, buf, 4u, &need) == STCP_BUFFER_TOO_SMALL && need > 40u);
    CHECK(stcp_write(&a.st, &a.sc, &a.bk, buf, need, &n) == STCP_OK && n == need);
    CHECK(stcp_write(NULL, &a.sc, &a.bk, buf, sizeof buf, &n) == STCP_INVALID_ARGUMENT && n == 0u);
    CHECK(stcp_write(&a.st, &a.sc, &a.bk, NULL, 10u, &n) == STCP_INVALID_ARGUMENT);
    CHECK(stcp_write(&a.st, &a.sc, &a.bk, buf, sizeof buf, NULL) == STCP_INVALID_ARGUMENT);
    a.st.count = STATUS_MAX + 1u;
    CHECK(stcp_write(&a.st, &a.sc, &a.bk, buf, sizeof buf, &n) == STCP_INVALID_ARGUMENT);
    CHECK(stcp_restore(NULL, &sc, &bk, buf, 100u) == STCP_INVALID_ARGUMENT && stcp_restore(&st, &sc, &bk, NULL, 100u) == STCP_INVALID_ARGUMENT);
    PASS("write_reports_the_size_needed_and_bad_arguments_are_refused");
}

int main(void)
{
    test_t26_restore_then_advance_equals_the_uninterrupted_run();
    test_writing_is_deterministic_and_a_restored_state_rewrites_the_same_bytes();
    test_a_fired_deadline_can_be_restored();
    test_damage_is_refused_and_nothing_changes();
    test_valid_hash_with_invalid_content_is_refused();
    test_write_limits_and_arguments();
    return 0;
}
