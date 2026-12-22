#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_grants.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static EffectBook bk;
static GrantLedger gl;

static uint32_t eff(uint32_t card, uint32_t *k)
{
    uint32_t n = 0u;
    CHECK(book_effective(&bk, card, k, BOOK_MAX_EFFECTIVE, &n) == BOOK_OK);
    return n;
}

static void setup(void)
{
    uint32_t donor[1] = {100u}, recip[1] = {200u};
    book_init(&bk);
    grants_init(&gl);
    CHECK(book_set_printed(&bk, 1u, donor, 1u) == BOOK_OK);
    CHECK(book_set_printed(&bk, 2u, recip, 1u) == BOOK_OK);
}

static void test_a_linked_grant_goes_with_its_source_and_an_independent_one_stays(void)
{
    uint32_t k[BOOK_MAX_EFFECTIVE], ended;
    setup();
    CHECK(grants_give(&bk, &gl, 2u, 900u, 7u, NULL) == GRANTS_OK);           /* linked to card 7 */
    CHECK(grants_give(&bk, &gl, 2u, 901u, 0u, NULL) == GRANTS_OK);           /* independent */
    CHECK(grants_give(&bk, &gl, 2u, 902u, 8u, NULL) == GRANTS_OK);           /* linked to another source */
    CHECK(eff(2u, k) == 4u && grants_alive(&gl) == 3u);
    CHECK(grants_source_gone(&bk, &gl, 7u, &ended) == GRANTS_OK && ended == 1u);
    CHECK(eff(2u, k) == 3u && k[0] == 200u && k[1] == 901u && k[2] == 902u && grants_alive(&gl) == 2u);
    CHECK(grants_source_gone(&bk, &gl, 7u, &ended) == GRANTS_OK && ended == 0u);   /* only once */
    PASS("removing_a_source_ends_only_the_grants_linked_to_it");
}

static void test_t16_grants_survive_copy_expiry_and_an_unrelated_source(void)
{
    uint32_t k[BOOK_MAX_EFFECTIVE], ended;
    CopyId snap;
    setup();
    CHECK(book_copy(&bk, 2u, 1u, COPY_SNAPSHOT, COPY_APPEND, &snap) == BOOK_OK);
    CHECK(grants_give(&bk, &gl, 2u, 900u, 0u, NULL) == GRANTS_OK);
    CHECK(eff(2u, k) == 3u);
    CHECK(book_card_removed(&bk, 1u) == BOOK_OK);                               /* the copy source is removed */
    CHECK(grants_source_gone(&bk, &gl, 1u, &ended) == GRANTS_OK && ended == 0u);  /* it granted nothing */
    CHECK(book_copy_expire(&bk, snap) == BOOK_OK);                              /* the copy expires */
    CHECK(eff(2u, k) == 2u && k[0] == 200u && k[1] == 900u);
    PASS("t16_an_unrelated_grant_survives_the_removal_of_the_copy_source_and_the_copy_expiry");
}

static void test_arguments_and_limits(void)
{
    uint32_t ended = 5u;
    setup();
    CHECK(grants_give(NULL, &gl, 2u, 9u, 0u, NULL) == GRANTS_INVALID_ARGUMENT && grants_give(&bk, NULL, 2u, 9u, 0u, NULL) == GRANTS_INVALID_ARGUMENT);
    CHECK(grants_give(&bk, &gl, 0u, 9u, 0u, NULL) == GRANTS_INVALID_ARGUMENT && grants_give(&bk, &gl, 2u, 0u, 0u, NULL) == GRANTS_INVALID_ARGUMENT);
    CHECK(grants_give(&bk, &gl, 2u, 9u, 2u, NULL) == GRANTS_INVALID_ARGUMENT);   /* a card cannot be its own source */
    CHECK(gl.count == 0u && grants_alive(NULL) == 0u);
    CHECK(grants_source_gone(&bk, &gl, 0u, &ended) == GRANTS_INVALID_ARGUMENT && ended == 0u);
    CHECK(grants_source_gone(&bk, &gl, 7u, NULL) == GRANTS_INVALID_ARGUMENT && grants_source_gone(NULL, &gl, 7u, &ended) == GRANTS_INVALID_ARGUMENT);
    grants_init(NULL);
    for (uint32_t i = 0u; i < GRANTS_MAX; i++) {
        CHECK(grants_give(&bk, &gl, 2u, 9u, 0u, NULL) == GRANTS_OK);
    }
    CHECK(grants_give(&bk, &gl, 2u, 9u, 0u, NULL) == GRANTS_FULL && gl.count == GRANTS_MAX);
    PASS("bad_arguments_and_a_full_ledger_are_refused_without_changes");
}

int main(void)
{
    test_a_linked_grant_goes_with_its_source_and_an_independent_one_stays();
    test_t16_grants_survive_copy_expiry_and_an_unrelated_source();
    test_arguments_and_limits();
    return 0;
}
