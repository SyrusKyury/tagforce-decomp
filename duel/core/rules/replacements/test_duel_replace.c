#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_replace.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ReplTable t;
static MoveRequest to_gy(uint32_t causes)
{
    MoveRequest m = {10u, 0u, DEST_GRAVEYARD, causes};
    return m;
}

static void def(uint32_t key, uint8_t owner, uint8_t when, uint8_t to, uint32_t causes)
{
    Replacement r = {key, owner, when, to, causes};
    CHECK(repl_define(&t, &r) == REPL_OK);
}

static void test_t11_a_graveyard_move_is_redirected(void)
{
    ReplResult r;
    MoveRequest m = to_gy(2u | 16u);
    repl_init(&t);
    def(1u, 0u, DEST_GRAVEYARD, DEST_BANISHED, 0u);
    CHECK(repl_resolve(&t, &m, NULL, 0u, &r) == REPL_OK && r.dest == DEST_BANISHED && r.redirected == 1u && r.applied_count == 1u && r.applied[0] == 1u);
    m.dest = DEST_HAND;
    CHECK(repl_resolve(&t, &m, NULL, 0u, &r) == REPL_OK && r.dest == DEST_HAND && r.redirected == 0u);          /* other destination untouched */
    m = to_gy(2u);
    m.owner = 1u;
    CHECK(repl_resolve(&t, &m, NULL, 0u, &r) == REPL_OK && r.dest == DEST_GRAVEYARD && r.redirected == 0u);     /* other owner's card */
    PASS("a_movement_to_the_graveyard_is_redirected_only_for_the_owner_and_destination_it_names");
}

static void test_causes_filter_the_replacement(void)
{
    ReplResult r;
    repl_init(&t);
    def(1u, 0u, DEST_GRAVEYARD, DEST_BANISHED, 4u);                                    /* only when sent by battle */
    CHECK(repl_resolve(&t, &(MoveRequest){10u, 0u, DEST_GRAVEYARD, 4u}, NULL, 0u, &r) == REPL_OK && r.dest == DEST_BANISHED);
    CHECK(repl_resolve(&t, &(MoveRequest){10u, 0u, DEST_GRAVEYARD, 2u | 1u}, NULL, 0u, &r) == REPL_OK && r.dest == DEST_GRAVEYARD);
    CHECK(repl_resolve(&t, &(MoveRequest){10u, 0u, DEST_GRAVEYARD, 2u | 4u}, NULL, 0u, &r) == REPL_OK && r.dest == DEST_BANISHED);   /* any of the listed causes */
    PASS("a_replacement_limited_to_some_causes_ignores_the_others");
}

static void test_a_replacement_applies_once_and_chains_continue(void)
{
    ReplResult r;
    MoveRequest m = to_gy(2u);
    repl_init(&t);
    def(1u, 0u, DEST_GRAVEYARD, DEST_BANISHED, 0u);
    def(2u, 0u, DEST_BANISHED, DEST_DECK, 0u);
    CHECK(repl_resolve(&t, &m, NULL, 0u, &r) == REPL_OK && r.dest == DEST_DECK && r.applied_count == 2u && r.applied[0] == 1u && r.applied[1] == 2u);
    repl_init(&t);
    def(1u, 0u, DEST_GRAVEYARD, DEST_BANISHED, 0u);
    def(2u, 0u, DEST_BANISHED, DEST_GRAVEYARD, 0u);                                   /* would loop forever */
    CHECK(repl_resolve(&t, &m, NULL, 0u, &r) == REPL_OK && r.dest == DEST_GRAVEYARD && r.applied_count == 2u);    /* each fires once and it stops */
    PASS("each_replacement_fires_once_per_movement_so_a_cycle_cannot_loop");
}

static void test_several_applicable_replacements_need_the_owner_choice(void)
{
    ReplResult r;
    MoveRequest m = to_gy(2u);
    uint8_t first[1] = {0u}, second[1] = {1u}, bad[1] = {5u};
    repl_init(&t);
    def(1u, 0u, DEST_GRAVEYARD, DEST_BANISHED, 0u);
    def(2u, 0u, DEST_GRAVEYARD, DEST_DECK, 0u);
    CHECK(repl_resolve(&t, &m, NULL, 0u, &r) == REPL_NEEDS_CHOICE && r.candidate_count == 2u && r.candidate[0] == 1u && r.candidate[1] == 2u && r.dest == DEST_GRAVEYARD);
    CHECK(repl_resolve(&t, &m, first, 1u, &r) == REPL_OK && r.dest == DEST_BANISHED);
    CHECK(repl_resolve(&t, &m, second, 1u, &r) == REPL_OK && r.dest == DEST_DECK && r.applied[0] == 2u);
    CHECK(repl_resolve(&t, &m, bad, 1u, &r) == REPL_BAD_PICK);
    PASS("when_several_replacements_apply_the_owner_chooses_and_nothing_is_picked_by_key");
}

static void test_a_payment_requiring_the_graveyard_is_rejected_when_no_order_reaches_it(void)
{
    MoveRequest m = to_gy(1u | 16u);
    repl_init(&t);
    CHECK(repl_payment_possible(&t, &m, DEST_GRAVEYARD) == 1);                          /* nothing redirects */
    def(1u, 0u, DEST_GRAVEYARD, DEST_BANISHED, 0u);
    CHECK(repl_payment_possible(&t, &m, DEST_GRAVEYARD) == 0);                          /* always banished instead: impossible */
    CHECK(repl_payment_possible(&t, &m, DEST_BANISHED) == 1);
    def(3u, 0u, DEST_BANISHED, DEST_GRAVEYARD, 0u);                                     /* banished goes back to the graveyard: round trip, each fires once */
    CHECK(repl_payment_possible(&t, &m, DEST_GRAVEYARD) == 1);
    CHECK(repl_payment_possible(NULL, &m, DEST_GRAVEYARD) == 0 && repl_payment_possible(&t, NULL, DEST_GRAVEYARD) == 0 && repl_payment_possible(&t, &m, 9u) == 0);
    PASS("a_payment_that_requires_arrival_at_a_destination_is_rejected_when_no_legal_sequence_reaches_it");
}

static void test_definitions_and_arguments(void)
{
    ReplResult r;
    Replacement ok = {1u, 0u, DEST_GRAVEYARD, DEST_BANISHED, 0u}, bad;
    MoveRequest m = to_gy(2u);
    repl_init(&t);
    CHECK(repl_define(&t, &ok) == REPL_OK && repl_define(&t, &ok) == REPL_DUPLICATE);
    bad = ok; bad.key = 0u;
    CHECK(repl_define(&t, &bad) == REPL_INVALID_ARGUMENT);
    bad = ok; bad.key = 2u; bad.owner = 2u;
    CHECK(repl_define(&t, &bad) == REPL_INVALID_ARGUMENT);
    bad = ok; bad.key = 2u; bad.to_dest = 9u;
    CHECK(repl_define(&t, &bad) == REPL_INVALID_ARGUMENT);
    bad = ok; bad.key = 2u; bad.to_dest = bad.when_dest;
    CHECK(repl_define(&t, &bad) == REPL_INVALID_ARGUMENT);
    bad = ok; bad.key = 2u; bad.cause_any = 64u;
    CHECK(repl_define(&t, &bad) == REPL_INVALID_ARGUMENT);
    CHECK(repl_define(NULL, &ok) == REPL_INVALID_ARGUMENT && repl_define(&t, NULL) == REPL_INVALID_ARGUMENT);
    CHECK(repl_resolve(NULL, &m, NULL, 0u, &r) == REPL_INVALID_ARGUMENT && repl_resolve(&t, NULL, NULL, 0u, &r) == REPL_INVALID_ARGUMENT);
    CHECK(repl_resolve(&t, &m, NULL, 0u, NULL) == REPL_INVALID_ARGUMENT && repl_resolve(&t, &m, NULL, 1u, &r) == REPL_INVALID_ARGUMENT);
    m.instance = 0u;
    CHECK(repl_resolve(&t, &m, NULL, 0u, &r) == REPL_INVALID_ARGUMENT && r.dest == 0u);
    m = to_gy(0u);
    CHECK(repl_resolve(&t, &m, NULL, 0u, &r) == REPL_INVALID_ARGUMENT);
    repl_init(&t);
    for (uint32_t i = 1u; i <= REPL_MAX; i++) {
        ok.key = i;
        ok.cause_any = 0u;
        CHECK(repl_define(&t, &ok) == REPL_OK);
    }
    ok.key = 999u;
    CHECK(repl_define(&t, &ok) == REPL_FULL);
    repl_init(NULL);
    PASS("bad_definitions_and_requests_are_refused_and_the_table_is_bounded");
}

int main(void)
{
    test_t11_a_graveyard_move_is_redirected();
    test_causes_filter_the_replacement();
    test_a_replacement_applies_once_and_chains_continue();
    test_several_applicable_replacements_need_the_owner_choice();
    test_a_payment_requiring_the_graveyard_is_rejected_when_no_order_reaches_it();
    test_definitions_and_arguments();
    return 0;
}
