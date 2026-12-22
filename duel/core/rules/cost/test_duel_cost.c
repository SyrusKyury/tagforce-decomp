#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_cost.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static const ChainLinkId L1 = {1u};
static const ChainLinkId L2 = {2u};
static const PlayerId P0 = {0u};
static const PlayerId P1 = {1u};

static void test_payment_is_recorded_and_subtracted(void)
{
    CostLedger l;
    CostPool p = {{8000, 8000}, {5u, 5u}};
    cost_ledger_init(&l);
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 1000u) == COST_OK && p.lp[0] == 7000 && p.lp[1] == 8000);
    CHECK(cost_pay(&l, &p, L1, P0, COST_DISCARD, 2u) == COST_OK && p.hand[0] == 3u && p.hand[1] == 5u);
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 500u) == COST_OK);
    CHECK(cost_paid(&l, L1, COST_LP) == 1500u && cost_paid(&l, L1, COST_DISCARD) == 2u && cost_paid(&l, L2, COST_LP) == 0u);
    PASS("a_payment_is_subtracted_and_recorded_against_its_link");
}

static void test_unaffordable_changes_nothing(void)
{
    CostLedger l;
    CostPool p = {{1000, 8000}, {1u, 0u}}, before;
    cost_ledger_init(&l);
    before = p;
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 1001u) == COST_UNAFFORDABLE);
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 1000u) == COST_UNAFFORDABLE);             /* exactly all life points */
    CHECK(cost_pay(&l, &p, L1, P0, COST_DISCARD, 2u) == COST_UNAFFORDABLE);
    CHECK(cost_pay(&l, &p, L1, P1, COST_DISCARD, 1u) == COST_UNAFFORDABLE);
    CHECK(memcmp(&p, &before, sizeof p) == 0 && l.count == 0u);
    CHECK(cost_pay(&l, &p, L1, P0, COST_DISCARD, 1u) == COST_OK && p.hand[0] == 0u);       /* the last card may be discarded */
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 999u) == COST_OK && p.lp[0] == 1);
    PASS("an_unaffordable_cost_changes_nothing_and_the_last_life_point_cannot_be_paid");
}

static void test_a_negated_activation_keeps_the_cost(void)
{
    CostLedger l;
    CostPool p = {{8000, 8000}, {5u, 5u}};
    cost_ledger_init(&l);
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 800u) == COST_OK);
    CHECK(cost_kept_after(&l, L1, LINK_NEGATED) == 800u && p.lp[0] == 7200);
    CHECK(cost_kept_after(&l, L1, LINK_RESOLVED) == 800u && cost_kept_after(&l, L1, LINK_FAULT) == 800u);
    CHECK(cost_kept_after(&l, L2, LINK_NEGATED) == 0u);
    PASS("a_negated_resolved_or_faulted_link_keeps_what_was_paid");
}

static void test_cost_with_the_chain_run(void)
{
    Chain c;
    CostLedger l;
    CostPool p = {{8000, 8000}, {5u, 5u}};
    ChainLinkId a, b;
    cost_ledger_init(&l);
    chain_init(&c);
    CHECK(chain_add_link(&c, 1u, P0, 2u, 0u, &a) == CHAIN_OK && cost_pay(&l, &p, a, P0, COST_LP, 1000u) == COST_OK);
    CHECK(chain_add_link(&c, 2u, P1, 2u, 0u, &b) == CHAIN_OK && cost_pay(&l, &p, b, P1, COST_LP, 2000u) == COST_OK);
    /* link b is negated at resolution; both costs stay */
    CHECK(chain_begin_resolution(&c) == CHAIN_OK);
    ChainLink t;
    CHECK(chain_resolve_next(&c, &t) == CHAIN_OK && t.id.value == b.value);
    CHECK(cost_kept_after(&l, t.id, LINK_NEGATED) == 2000u);
    CHECK(chain_resolve_next(&c, &t) == CHAIN_OK && t.id.value == a.value);
    CHECK(p.lp[0] == 7000 && p.lp[1] == 6000);
    PASS("costs_paid_while_building_the_chain_survive_resolution");
}

static void test_invalid_arguments_and_full_ledger(void)
{
    CostLedger l;
    CostPool p = {{8000, 8000}, {5u, 5u}};
    ChainLinkId zero = {0u};
    PlayerId bad = {2u};
    cost_ledger_init(&l);
    CHECK(cost_pay(NULL, &p, L1, P0, COST_LP, 1u) == COST_INVALID_ARGUMENT);
    CHECK(cost_pay(&l, NULL, L1, P0, COST_LP, 1u) == COST_INVALID_ARGUMENT);
    CHECK(cost_pay(&l, &p, zero, P0, COST_LP, 1u) == COST_INVALID_ARGUMENT);
    CHECK(cost_pay(&l, &p, L1, bad, COST_LP, 1u) == COST_INVALID_ARGUMENT);
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 0u) == COST_INVALID_ARGUMENT);
    CHECK(cost_pay(&l, &p, L1, P0, (CostKind)9, 1u) == COST_INVALID_ARGUMENT);
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 0x80000000u) == COST_UNAFFORDABLE);
    CHECK(p.lp[0] == 8000 && l.count == 0u);
    for (uint32_t i = 0u; i < COST_MAX_ENTRIES; i++) {
        CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 1u) == COST_OK);
    }
    CHECK(cost_pay(&l, &p, L1, P0, COST_LP, 1u) == COST_LEDGER_FULL && p.lp[0] == 8000 - (int32_t)COST_MAX_ENTRIES);
    CHECK(cost_paid(NULL, L1, COST_LP) == 0u);
    cost_ledger_init(NULL);
    PASS("bad_arguments_are_refused_and_a_full_ledger_changes_nothing");
}

int main(void)
{
    test_payment_is_recorded_and_subtracted();
    test_unaffordable_changes_nothing();
    test_a_negated_activation_keeps_the_cost();
    test_cost_with_the_chain_run();
    test_invalid_arguments_and_full_ledger();
    return 0;
}
