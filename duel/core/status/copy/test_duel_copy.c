#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_copy.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static EffectBook bk;

static uint32_t eff(uint32_t card, uint32_t *keys, uint32_t cap)
{
    uint32_t n = 0u;
    CHECK(book_effective(&bk, card, keys, cap, &n) == BOOK_OK);
    return n;
}

static void setup(void)
{
    uint32_t donor[2] = {100u, 101u}, recip[1] = {200u};
    book_init(&bk);
    CHECK(book_set_printed(&bk, 1u, donor, 2u) == BOOK_OK);      /* donor card 1 */
    CHECK(book_set_printed(&bk, 2u, recip, 1u) == BOOK_OK);      /* recipient card 2 */
}

static void test_snapshot_keeps_what_was_captured_and_linked_follows_the_donor(void)
{
    uint32_t k[BOOK_MAX_EFFECTIVE], n;
    uint32_t one[1] = {100u};
    CopyId snap, link;
    setup();
    CHECK(book_copy(&bk, 2u, 1u, COPY_SNAPSHOT, COPY_APPEND, &snap) == BOOK_OK);
    n = eff(2u, k, BOOK_MAX_EFFECTIVE);
    CHECK(n == 3u && k[0] == 200u && k[1] == 100u && k[2] == 101u);
    CHECK(book_set_printed(&bk, 1u, one, 1u) == BOOK_OK);                 /* the donor changes */
    n = eff(2u, k, BOOK_MAX_EFFECTIVE);
    CHECK(n == 3u && k[1] == 100u && k[2] == 101u);                       /* snapshot is unchanged */
    CHECK(book_copy(&bk, 2u, 1u, COPY_LINKED, COPY_APPEND, &link) == BOOK_OK);
    n = eff(2u, k, BOOK_MAX_EFFECTIVE);
    CHECK(n == 4u && k[3] == 100u);                                       /* linked shows the donor as it is now */
    CHECK(book_card_removed(&bk, 1u) == BOOK_OK);
    n = eff(2u, k, BOOK_MAX_EFFECTIVE);
    CHECK(n == 3u && k[0] == 200u && k[1] == 100u && k[2] == 101u);       /* linked gone, snapshot stays */
    PASS("a_snapshot_keeps_what_it_captured_while_a_linked_copy_follows_the_donor_and_dies_with_it");
}

static void test_replace_masks_the_printed_effects_and_expiry_restores_them(void)
{
    uint32_t k[BOOK_MAX_EFFECTIVE], n;
    CopyId id;
    setup();
    CHECK(book_copy(&bk, 2u, 1u, COPY_SNAPSHOT, COPY_REPLACE, &id) == BOOK_OK);
    n = eff(2u, k, BOOK_MAX_EFFECTIVE);
    CHECK(n == 2u && k[0] == 100u && k[1] == 101u);                       /* 200 is masked */
    CHECK(book_copy_expire(&bk, id) == BOOK_OK);
    n = eff(2u, k, BOOK_MAX_EFFECTIVE);
    CHECK(n == 1u && k[0] == 200u);
    CHECK(book_copy_expire(&bk, id) == BOOK_UNKNOWN);                     /* only once */
    PASS("replace_masks_the_recipient_effects_and_expiry_rebuilds_the_set");
}

static void test_t16_copy_grant_remove_source_and_expire_the_copy(void)
{
    uint32_t k[BOOK_MAX_EFFECTIVE], n;
    CopyId snap, link;
    GrantId g;
    setup();
    CHECK(book_copy(&bk, 2u, 1u, COPY_SNAPSHOT, COPY_APPEND, &snap) == BOOK_OK);
    CHECK(book_copy(&bk, 2u, 1u, COPY_LINKED, COPY_APPEND, &link) == BOOK_OK);
    CHECK(book_grant(&bk, 2u, 900u, &g) == BOOK_OK);
    CHECK(eff(2u, k, BOOK_MAX_EFFECTIVE) == 6u);
    CHECK(book_card_removed(&bk, 1u) == BOOK_OK);                          /* the source is removed */
    n = eff(2u, k, BOOK_MAX_EFFECTIVE);
    CHECK(n == 4u && k[0] == 200u && k[1] == 100u && k[2] == 101u && k[3] == 900u);   /* snapshot and unrelated grant survive */
    CHECK(book_copy_expire(&bk, snap) == BOOK_OK);
    n = eff(2u, k, BOOK_MAX_EFFECTIVE);
    CHECK(n == 2u && k[0] == 200u && k[1] == 900u);                        /* the unrelated grant outlives the copy */
    CHECK(book_grant_remove(&bk, g) == BOOK_OK && book_grant_remove(&bk, g) == BOOK_UNKNOWN);
    CHECK(eff(2u, k, BOOK_MAX_EFFECTIVE) == 1u);
    PASS("t16_unrelated_grants_survive_source_removal_and_copy_expiry");
}

static void test_removed_recipient_loses_copies_and_grants(void)
{
    uint32_t k[BOOK_MAX_EFFECTIVE];
    setup();
    CHECK(book_copy(&bk, 2u, 1u, COPY_SNAPSHOT, COPY_APPEND, NULL) == BOOK_OK && book_grant(&bk, 2u, 900u, NULL) == BOOK_OK);
    CHECK(book_card_removed(&bk, 2u) == BOOK_OK);
    CHECK(eff(2u, k, BOOK_MAX_EFFECTIVE) == 0u && eff(1u, k, BOOK_MAX_EFFECTIVE) == 2u);
    PASS("a_card_that_goes_away_loses_what_it_had_received_and_the_donor_is_unaffected");
}

static void test_limits_and_arguments(void)
{
    uint32_t k[2], n, many[BOOK_MAX_PRINTED] = {1u, 2u, 3u, 4u}, zero[1] = {0u};
    CopyId id = {0u};
    GrantId gid;
    setup();
    CHECK(book_effective(&bk, 2u, k, 1u, &n) == BOOK_OK && n == 1u);
    CHECK(book_set_printed(&bk, 3u, many, 4u) == BOOK_OK);
    CHECK(book_effective(&bk, 3u, k, 2u, &n) == BOOK_OK && n == 4u && k[0] == 1u && k[1] == 2u);            /* total reported beyond cap */
    CHECK(book_copy(&bk, 2u, 3u, COPY_SNAPSHOT, COPY_APPEND, &id) == BOOK_OK && id.value == 1u);
    CHECK(book_copy(&bk, 2u, 2u, COPY_SNAPSHOT, COPY_APPEND, NULL) == BOOK_INVALID_ARGUMENT);
    CHECK(book_copy(&bk, 0u, 1u, COPY_SNAPSHOT, COPY_APPEND, NULL) == BOOK_INVALID_ARGUMENT);
    CHECK(book_copy(&bk, 2u, 1u, (CopyKind)7, COPY_APPEND, NULL) == BOOK_INVALID_ARGUMENT);
    CHECK(book_copy(&bk, 2u, 1u, COPY_LINKED, (CopyMode)7, NULL) == BOOK_INVALID_ARGUMENT);
    CHECK(book_copy_expire(&bk, (CopyId){99u}) == BOOK_UNKNOWN && book_copy_expire(&bk, (CopyId){0u}) == BOOK_UNKNOWN);
    CHECK(book_set_printed(&bk, 4u, zero, 1u) == BOOK_INVALID_ARGUMENT && book_set_printed(&bk, 4u, NULL, 1u) == BOOK_INVALID_ARGUMENT);
    CHECK(book_set_printed(&bk, 4u, many, 5u) == BOOK_INVALID_ARGUMENT && book_set_printed(NULL, 4u, many, 1u) == BOOK_INVALID_ARGUMENT);
    CHECK(book_grant(&bk, 2u, 0u, &gid) == BOOK_INVALID_ARGUMENT && book_grant(NULL, 2u, 1u, &gid) == BOOK_INVALID_ARGUMENT);
    CHECK(book_grant_remove(&bk, (GrantId){3u}) == BOOK_UNKNOWN && book_card_removed(&bk, 0u) == BOOK_INVALID_ARGUMENT);
    CHECK(book_effective(&bk, 2u, NULL, 2u, &n) == BOOK_INVALID_ARGUMENT && book_effective(&bk, 2u, k, 2u, NULL) == BOOK_INVALID_ARGUMENT);
    book_init(NULL);
    PASS("limits_and_bad_arguments_are_refused_and_the_total_is_reported_beyond_the_buffer");
}

static void test_capacity_full(void)
{
    uint32_t p[1] = {7u};
    setup();
    for (uint32_t c = 10u; c < 10u + BOOK_MAX_CARDS - 2u; c++) {
        CHECK(book_set_printed(&bk, c, p, 1u) == BOOK_OK);
    }
    CHECK(book_set_printed(&bk, 999u, p, 1u) == BOOK_FULL);
    for (uint32_t i = 0u; i < BOOK_MAX_COPIES; i++) {
        CHECK(book_copy(&bk, 2u, 1u, COPY_LINKED, COPY_APPEND, NULL) == BOOK_OK);
    }
    CHECK(book_copy(&bk, 2u, 1u, COPY_LINKED, COPY_APPEND, NULL) == BOOK_FULL);
    for (uint32_t i = 0u; i < BOOK_MAX_GRANTS; i++) {
        CHECK(book_grant(&bk, 2u, 5u, NULL) == BOOK_OK);
    }
    CHECK(book_grant(&bk, 2u, 5u, NULL) == BOOK_FULL);
    PASS("full_tables_refuse_without_losing_entries");
}

int main(void)
{
    test_snapshot_keeps_what_was_captured_and_linked_follows_the_donor();
    test_replace_masks_the_printed_effects_and_expiry_restores_them();
    test_t16_copy_grant_remove_source_and_expire_the_copy();
    test_removed_recipient_loses_copies_and_grants();
    test_limits_and_arguments();
    test_capacity_full();
    return 0;
}
