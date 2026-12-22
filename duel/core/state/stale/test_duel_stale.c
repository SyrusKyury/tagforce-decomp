#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_stale.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static IdsRegistry ids;
static ZoneTable zones;
static const ZoneId MON0 = {0u, (uint8_t)ZONE_MONSTER};
static const ZoneId GY0 = {0u, (uint8_t)ZONE_GRAVEYARD};

static CardRef setup_card_in_slot(uint32_t slot)
{
    CardRef r;
    ids_registry_init(&ids);
    CHECK(zones_init(&zones, 2u) == ZONES_OK);
    CHECK(ids_instance_create(&ids, (DefinitionId){4007u}, &r) == IDS_OK);
    CHECK(zones_place(&zones, r.instance, MON0, slot) == ZONES_OK);
    return r;
}

static void test_a_current_reference_resolves(void)
{
    CardRef r = setup_card_in_slot(2u);
    InstanceId out = {0u};
    CHECK(stale_resolve(&ids, &zones, MON0, 2u, r, &out) == STALE_OK && out.value == r.instance.value);
    PASS("a_current_reference_at_its_slot_resolves");
}

static void test_leaving_and_returning_to_the_same_slot_makes_the_old_reference_stale(void)
{
    CardRef old = setup_card_in_slot(2u), fresh;
    InstanceId out = {0u};
    CHECK(stale_leave_and_return(&ids, &zones, old.instance, MON0, 2u, &fresh) == STALE_OK);
    CHECK(fresh.instance.value == old.instance.value && fresh.incarnation.value != old.incarnation.value);
    CHECK(stale_resolve(&ids, &zones, MON0, 2u, old, &out) == STALE_REFERENCE_OLD);
    CHECK(stale_resolve(&ids, &zones, MON0, 2u, fresh, &out) == STALE_OK && out.value == old.instance.value);
    CHECK(zones_invariant_holds(&zones));
    PASS("the_same_card_in_the_same_slot_is_refused_for_an_old_reference");
}

static void test_other_failures_are_told_apart(void)
{
    CardRef r = setup_card_in_slot(1u);
    InstanceId out = {0u};
    CHECK(stale_resolve(&ids, &zones, MON0, 3u, r, &out) == STALE_NOT_THERE);
    CHECK(stale_resolve(&ids, &zones, GY0, 1u, r, &out) == STALE_NOT_THERE);
    CardRef ghost = {{99u}, {1u}};
    CHECK(stale_resolve(&ids, &zones, MON0, 1u, ghost, &out) == STALE_UNKNOWN_INSTANCE);
    CardRef zero = {{0u}, {0u}};
    CHECK(stale_resolve(&ids, &zones, MON0, 1u, zero, &out) == STALE_INVALID_ARGUMENT);
    CHECK(stale_resolve(NULL, &zones, MON0, 1u, r, &out) == STALE_INVALID_ARGUMENT);
    CHECK(stale_resolve(&ids, NULL, MON0, 1u, r, &out) == STALE_INVALID_ARGUMENT);
    CHECK(stale_resolve(&ids, &zones, MON0, 1u, r, NULL) == STALE_INVALID_ARGUMENT);
    PASS("wrong_slot_unknown_instance_and_bad_input_have_their_own_statuses");
}

static void test_returning_to_another_zone_also_stales_the_reference(void)
{
    CardRef old = setup_card_in_slot(0u), fresh;
    InstanceId out = {0u};
    CHECK(stale_leave_and_return(&ids, &zones, old.instance, GY0, 0u, &fresh) == STALE_OK);
    CHECK(stale_resolve(&ids, &zones, GY0, 0u, old, &out) == STALE_REFERENCE_OLD);
    CHECK(stale_resolve(&ids, &zones, GY0, 0u, fresh, &out) == STALE_OK);
    CHECK(zones_count(&zones, MON0) == 0u && zones_count(&zones, GY0) == 1u);
    PASS("moving_to_another_zone_creates_a_new_incarnation_too");
}

static void test_a_card_not_in_play_can_enter(void)
{
    CardRef r, fresh;
    ids_registry_init(&ids);
    zones_init(&zones, 2u);
    ids_instance_create(&ids, (DefinitionId){1u}, &r);
    CHECK(stale_leave_and_return(&ids, &zones, r.instance, MON0, 0u, &fresh) == STALE_OK);
    CHECK(zones_count(&zones, MON0) == 1u);
    PASS("an_unplaced_card_enters_as_a_new_incarnation");
}

static void test_failure_restores_everything(void)
{
    CardRef a = setup_card_in_slot(2u), b, fresh;
    IdsRegistry ids0;
    ZoneTable z0;
    ids_instance_create(&ids, (DefinitionId){4008u}, &b);
    zones_place(&zones, b.instance, MON0, 3u);
    memcpy(&ids0, &ids, sizeof ids);
    memcpy(&z0, &zones, sizeof zones);
    CHECK(stale_leave_and_return(&ids, &zones, a.instance, MON0, 3u, &fresh) == STALE_ZONES_ERROR);      /* slot 3 is taken */
    CHECK(memcmp(&ids0, &ids, sizeof ids) == 0 && memcmp(&z0, &zones, sizeof zones) == 0);
    CardRef ghost = {{77u}, {1u}};
    CHECK(stale_leave_and_return(&ids, &zones, ghost.instance, MON0, 5u, &fresh) != STALE_OK);
    CHECK(memcmp(&ids0, &ids, sizeof ids) == 0 && memcmp(&z0, &zones, sizeof zones) == 0);
    PASS("a_refused_return_restores_registry_and_zones_exactly");
}

static void test_invalid_arguments_to_leave_and_return(void)
{
    CardRef r = setup_card_in_slot(0u), fresh;
    CHECK(stale_leave_and_return(NULL, &zones, r.instance, MON0, 1u, &fresh) == STALE_INVALID_ARGUMENT);
    CHECK(stale_leave_and_return(&ids, NULL, r.instance, MON0, 1u, &fresh) == STALE_INVALID_ARGUMENT);
    CHECK(stale_leave_and_return(&ids, &zones, r.instance, MON0, 1u, NULL) == STALE_INVALID_ARGUMENT);
    CHECK(stale_leave_and_return(&ids, &zones, (InstanceId){0u}, MON0, 1u, &fresh) == STALE_INVALID_ARGUMENT);
    PASS("null_pointers_and_a_zero_instance_are_invalid");
}

int main(void)
{
    test_a_current_reference_resolves();
    test_leaving_and_returning_to_the_same_slot_makes_the_old_reference_stale();
    test_other_failures_are_told_apart();
    test_returning_to_another_zone_also_stales_the_reference();
    test_a_card_not_in_play_can_enter();
    test_failure_restores_everything();
    test_invalid_arguments_to_leave_and_return();
    return 0;
}
