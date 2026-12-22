#include <stdio.h>
#include <stdlib.h>

#include "duel_ids.h"

static IdsRegistry registry;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                \
            exit(1);                                                             \
        }                                                                        \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static DefinitionId def(uint32_t v)
{
    DefinitionId d = {v};
    return d;
}

static void test_definition_valid(void)
{
    CHECK(ids_definition_valid(def(1)));
    CHECK(ids_definition_valid(def(UINT32_MAX)));
    CHECK(!ids_definition_valid(def(0)));
    PASS("definition_zero_is_invalid");
}

static void test_ref_equal(void)
{
    CardRef a = {{1}, {1}}, b = {{1}, {1}}, other_inc = {{1}, {2}}, other_inst = {{2}, {1}};
    CHECK(ids_ref_equal(a, b));
    CHECK(!ids_ref_equal(a, other_inc));
    CHECK(!ids_ref_equal(a, other_inst));
    PASS("ref_equal_needs_both_parts");
}

static void test_init_and_create(void)
{
    CardRef r = {{99}, {99}};
    ids_registry_init(&registry);
    CHECK(registry.count == 0u);
    CHECK(ids_instance_create(&registry, def(4007), &r) == IDS_OK);
    CHECK(r.instance.value == 1u && r.incarnation.value == 1u);
    ids_registry_init(NULL);
    PASS("init_and_first_instance_is_one");
}

static void test_two_copies_are_distinct(void)
{
    CardRef a, b;
    DefinitionId d;
    ids_registry_init(&registry);
    CHECK(ids_instance_create(&registry, def(4007), &a) == IDS_OK);
    CHECK(ids_instance_create(&registry, def(4007), &b) == IDS_OK);
    CHECK(a.instance.value != b.instance.value);
    CHECK(ids_definition_of(&registry, a.instance, &d) == IDS_OK && d.value == 4007u);
    CHECK(ids_definition_of(&registry, b.instance, &d) == IDS_OK && d.value == 4007u);
    PASS("two_copies_are_distinct_instances");
}

static void test_create_rejects_bad_arguments(void)
{
    CardRef r = {{7}, {7}};
    ids_registry_init(&registry);
    CHECK(ids_instance_create(NULL, def(1), &r) == IDS_INVALID_ARGUMENT);
    CHECK(ids_instance_create(&registry, def(1), NULL) == IDS_INVALID_ARGUMENT);
    CHECK(ids_instance_create(&registry, def(0), &r) == IDS_INVALID_ARGUMENT);
    CHECK(registry.count == 0u && r.instance.value == 7u);
    PASS("create_bad_arguments_change_nothing");
}

static void test_exhaustion_does_not_wrap(void)
{
    CardRef r, last = {{0}, {0}}, extra = {{5}, {5}};
    ids_registry_init(&registry);
    for (uint32_t i = 0; i < IDS_MAX_INSTANCES; i++) {
        CHECK(ids_instance_create(&registry, def(4000u + i), &r) == IDS_OK);
        CHECK(r.instance.value == i + 1u);
        last = r;
    }
    CHECK(ids_instance_create(&registry, def(1), &extra) == IDS_EXHAUSTED);
    CHECK(extra.instance.value == 5u);
    CHECK(registry.count == IDS_MAX_INSTANCES);
    CHECK(ids_ref_check(&registry, last) == IDS_OK);
    PASS("exhaustion_is_reported_never_wrapped");
}

static void test_new_incarnation_makes_old_ref_stale(void)
{
    CardRef first, second;
    ids_registry_init(&registry);
    CHECK(ids_instance_create(&registry, def(4007), &first) == IDS_OK);
    CHECK(ids_ref_check(&registry, first) == IDS_OK);
    CHECK(ids_instance_new_incarnation(&registry, first.instance, &second) == IDS_OK);
    CHECK(second.instance.value == first.instance.value && second.incarnation.value == 2u);
    CHECK(ids_ref_check(&registry, first) == IDS_STALE);
    CHECK(ids_ref_check(&registry, second) == IDS_OK);
    PASS("returned_card_invalidates_old_reference");
}

static void test_other_instances_keep_their_references(void)
{
    CardRef a, b, a2;
    ids_registry_init(&registry);
    CHECK(ids_instance_create(&registry, def(4007), &a) == IDS_OK);
    CHECK(ids_instance_create(&registry, def(4007), &b) == IDS_OK);
    CHECK(ids_instance_new_incarnation(&registry, a.instance, &a2) == IDS_OK);
    CHECK(ids_ref_check(&registry, b) == IDS_OK);
    PASS("new_incarnation_leaves_other_instances_alone");
}

static void test_incarnation_errors(void)
{
    CardRef r = {{3}, {3}}, unused;
    InstanceId unknown = {5}, zero = {0};
    ids_registry_init(&registry);
    CHECK(ids_instance_create(&registry, def(1), &unused) == IDS_OK);
    CHECK(ids_instance_new_incarnation(&registry, unknown, &r) == IDS_UNKNOWN_INSTANCE);
    CHECK(ids_instance_new_incarnation(&registry, zero, &r) == IDS_INVALID_ARGUMENT);
    CHECK(ids_instance_new_incarnation(NULL, unused.instance, &r) == IDS_INVALID_ARGUMENT);
    CHECK(ids_instance_new_incarnation(&registry, unused.instance, NULL) == IDS_INVALID_ARGUMENT);
    CHECK(r.instance.value == 3u && registry.incarnation[0].value == 1u);
    PASS("incarnation_errors_change_nothing");
}

static void test_incarnation_overflow(void)
{
    CardRef r, out = {{0}, {0}};
    ids_registry_init(&registry);
    CHECK(ids_instance_create(&registry, def(1), &r) == IDS_OK);
    registry.incarnation[0].value = UINT32_MAX;
    CHECK(ids_instance_new_incarnation(&registry, r.instance, &out) == IDS_EXHAUSTED);
    CHECK(registry.incarnation[0].value == UINT32_MAX && out.instance.value == 0u);
    PASS("incarnation_counter_does_not_wrap");
}

static void test_ref_check_errors(void)
{
    CardRef r, unknown = {{9}, {1}}, zero_inst = {{0}, {1}}, zero_inc = {{1}, {0}};
    ids_registry_init(&registry);
    CHECK(ids_instance_create(&registry, def(1), &r) == IDS_OK);
    CHECK(ids_ref_check(&registry, unknown) == IDS_UNKNOWN_INSTANCE);
    CHECK(ids_ref_check(&registry, zero_inst) == IDS_INVALID_ARGUMENT);
    CHECK(ids_ref_check(&registry, zero_inc) == IDS_INVALID_ARGUMENT);
    CHECK(ids_ref_check(NULL, r) == IDS_INVALID_ARGUMENT);
    PASS("ref_check_rejects_unknown_and_zero");
}

static void test_definition_of_errors(void)
{
    CardRef r;
    DefinitionId d = {77};
    InstanceId zero = {0}, unknown = {4};
    ids_registry_init(&registry);
    CHECK(ids_instance_create(&registry, def(5), &r) == IDS_OK);
    CHECK(ids_definition_of(&registry, zero, &d) == IDS_INVALID_ARGUMENT);
    CHECK(ids_definition_of(&registry, unknown, &d) == IDS_UNKNOWN_INSTANCE);
    CHECK(ids_definition_of(&registry, r.instance, NULL) == IDS_INVALID_ARGUMENT);
    CHECK(ids_definition_of(NULL, r.instance, &d) == IDS_INVALID_ARGUMENT);
    CHECK(d.value == 77u);
    PASS("definition_of_rejects_bad_input");
}

static void test_same_slot_reuse_is_detected(void)
{
    /* The scenario of W01-C: a card is removed and a card returns to the same place. */
    CardRef held, returned;
    ids_registry_init(&registry);
    CHECK(ids_instance_create(&registry, def(4007), &held) == IDS_OK);
    CHECK(ids_instance_new_incarnation(&registry, held.instance, &returned) == IDS_OK);
    CHECK(!ids_ref_equal(held, returned));
    CHECK(ids_ref_check(&registry, held) == IDS_STALE);
    PASS("removed_and_returned_card_is_not_the_old_reference");
}

int main(void)
{
    test_definition_valid();
    test_ref_equal();
    test_init_and_create();
    test_two_copies_are_distinct();
    test_create_rejects_bad_arguments();
    test_exhaustion_does_not_wrap();
    test_new_incarnation_makes_old_ref_stale();
    test_other_instances_keep_their_references();
    test_incarnation_errors();
    test_incarnation_overflow();
    test_ref_check_errors();
    test_definition_of_errors();
    test_same_slot_reuse_is_detected();
    return 0;
}
