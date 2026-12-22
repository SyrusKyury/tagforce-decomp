#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_procedure.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ProcedureTable t;

static MaterialSlot flex(uint8_t n) { MaterialSlot s = {n, 1u, 0u, (uint8_t)PROC_TO_GRAVEYARD}; return s; }
static MaterialSlot fixed(uint32_t def) { MaterialSlot s = {1u, 0u, def, (uint8_t)PROC_BANISH}; return s; }

static Procedure base(uint32_t key, ProcMethod m)
{
    Procedure p;
    memset(&p, 0, sizeof p);
    p.key = key;
    p.method = (uint8_t)m;
    p.origin = (uint8_t)PROC_DIRECT;
    p.slot_count = 2u;
    p.slot[0] = flex(1u);
    p.slot[1] = fixed(1234u);
    return p;
}

static void test_define_and_find(void)
{
    Procedure p = base(10u, PROC_FUSION);
    const Procedure *q;
    proc_table_init(&t);
    CHECK(proc_define(&t, &p) == PROC_OK && t.count == 1u);
    q = proc_find(&t, 10u);
    CHECK(q != NULL && q->method == (uint8_t)PROC_FUSION && q->slot_count == 2u && q->slot[1].definition == 1234u && q->slot[1].consume == (uint8_t)PROC_BANISH);
    CHECK(proc_find(&t, 11u) == NULL && proc_find(&t, 0u) == NULL && proc_find(NULL, 10u) == NULL);
    CHECK(proc_material_total(q) == 2u && proc_material_total(NULL) == 0u);
    PASS("a_procedure_is_stored_as_data_and_found_by_key");
}

static void test_material_total_counts_slot_sizes(void)
{
    Procedure p = base(1u, PROC_SPECIAL);
    p.slot[0] = flex(3u);
    proc_table_init(&t);
    CHECK(proc_define(&t, &p) == PROC_OK && proc_material_total(proc_find(&t, 1u)) == 4u);
    PASS("the_material_total_sums_the_slot_counts");
}

static void test_effect_origin_needs_a_responsible_effect(void)
{
    Procedure p = base(1u, PROC_SPECIAL);
    proc_table_init(&t);
    p.origin = (uint8_t)PROC_BY_EFFECT;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p.responsible_effect = 77u;
    CHECK(proc_define(&t, &p) == PROC_OK && proc_find(&t, 1u)->responsible_effect == 77u);
    p = base(2u, PROC_ORDINARY);
    p.responsible_effect = 5u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION && t.count == 1u);
    PASS("an_effect_origin_names_its_effect_and_a_direct_one_does_not");
}

static void test_invalid_definitions_change_nothing(void)
{
    Procedure p;
    ProcedureTable before;
    proc_table_init(&t);
    p = base(1u, PROC_FUSION);
    CHECK(proc_define(&t, &p) == PROC_OK);
    before = t;
    p = base(1u, PROC_FUSION);
    CHECK(proc_define(&t, &p) == PROC_DUPLICATE_KEY);
    p = base(0u, PROC_FUSION);
    CHECK(proc_define(&t, &p) == PROC_INVALID_ARGUMENT);
    p = base(2u, PROC_FUSION);
    p.method = 9u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p = base(2u, PROC_FUSION);
    p.origin = 0u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p = base(2u, PROC_FUSION);
    p.slot_count = 0u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p.slot_count = PROC_MAX_SLOTS + 1u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p = base(2u, PROC_FUSION);
    p.slot[0].count = 0u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p.slot[0].count = PROC_MAX_COUNT + 1u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p = base(2u, PROC_FUSION);
    p.slot[1].definition = 0u;                                  /* constrained without a definition */
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p = base(2u, PROC_FUSION);
    p.slot[0].definition = 5u;                                  /* flexible with a definition */
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p = base(2u, PROC_FUSION);
    p.slot[0].consume = 0u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    p = base(2u, PROC_FUSION);
    p.slot[0].flexible = 2u;
    CHECK(proc_define(&t, &p) == PROC_INVALID_DEFINITION);
    CHECK(proc_define(NULL, &p) == PROC_INVALID_ARGUMENT && proc_define(&t, NULL) == PROC_INVALID_ARGUMENT);
    CHECK(memcmp(&t, &before, sizeof t) == 0);
    proc_table_init(NULL);
    PASS("invalid_definitions_are_refused_each_for_its_own_reason_and_change_nothing");
}

static void test_recipe_reuse_points_only_backwards(void)
{
    Procedure a = base(1u, PROC_FUSION), b;
    const Procedure *q;
    proc_table_init(&t);
    CHECK(proc_define(&t, &a) == PROC_OK);
    memset(&b, 0, sizeof b);
    b.key = 2u;
    b.method = (uint8_t)PROC_SPECIAL;
    b.origin = (uint8_t)PROC_DIRECT;
    b.recipe_of = 1u;
    CHECK(proc_define(&t, &b) == PROC_OK);
    q = proc_find(&t, 2u);
    CHECK(q->slot_count == 2u && q->slot[1].definition == 1234u && proc_material_total(q) == proc_material_total(proc_find(&t, 1u)));
    b.key = 3u;
    b.recipe_of = 9u;                                           /* unknown */
    CHECK(proc_define(&t, &b) == PROC_UNKNOWN_RECIPE);
    b.key = 4u;
    b.recipe_of = 4u;                                           /* itself: not defined yet, so a cycle cannot be built */
    CHECK(proc_define(&t, &b) == PROC_UNKNOWN_RECIPE && t.count == 2u);
    PASS("a_recipe_is_reused_by_reference_and_unknown_or_self_references_are_refused");
}

static void test_table_full(void)
{
    proc_table_init(&t);
    for (uint32_t i = 1u; i <= PROC_MAX_PROCEDURES; i++) {
        Procedure p = base(i, PROC_ORDINARY);
        CHECK(proc_define(&t, &p) == PROC_OK);
    }
    Procedure p = base(1000u, PROC_ORDINARY);
    CHECK(proc_define(&t, &p) == PROC_TABLE_FULL && t.count == PROC_MAX_PROCEDURES);
    PASS("a_full_table_refuses_without_losing_entries");
}

int main(void)
{
    test_define_and_find();
    test_material_total_counts_slot_sizes();
    test_effect_origin_needs_a_responsible_effect();
    test_invalid_definitions_change_nothing();
    test_recipe_reuse_points_only_backwards();
    test_table_full();
    return 0;
}
