#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_targets.h"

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
static const ZoneId MON1 = {1u, (uint8_t)ZONE_MONSTER};
static const ZoneId GY1 = {1u, (uint8_t)ZONE_GRAVEYARD};
static CardRef a, b;

static void setup(void)
{
    ids_registry_init(&ids);
    CHECK(zones_init(&zones, 2u) == ZONES_OK);
    CHECK(ids_instance_create(&ids, (DefinitionId){100u}, &a) == IDS_OK);
    CHECK(ids_instance_create(&ids, (DefinitionId){200u}, &b) == IDS_OK);
    CHECK(zones_place(&zones, a.instance, MON1, 0u) == ZONES_OK);
    CHECK(zones_place(&zones, b.instance, MON1, 1u) == ZONES_OK);
}

static TargetSet two(TargetPolicy p)
{
    TargetSet s;
    targets_init(&s, p);
    CHECK(targets_declare(&s, a, MON1, 0u) == TARGETS_OK && targets_declare(&s, b, MON1, 1u) == TARGETS_OK);
    return s;
}

static void test_all_present_resolves(void)
{
    TargetCheck c;
    TargetSet s;
    setup();
    s = two(TARGET_POLICY_ALL);
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.resolves == 1 && c.valid_count == 2u);
    CHECK(c.survivor[0].value == a.instance.value && c.survivor[1].value == b.instance.value);
    PASS("when_every_target_is_still_there_the_effect_resolves_for_all");
}

static void test_removed_target_all_policy_fizzles(void)
{
    TargetCheck c;
    TargetSet s;
    setup();
    s = two(TARGET_POLICY_ALL);
    CHECK(zones_move(&zones, b.instance, GY1, 0u) == ZONES_OK);
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.resolves == 0 && c.valid_count == 1u && c.valid[0] == 1u && c.valid[1] == 0u);
    PASS("under_the_all_policy_one_missing_target_stops_the_effect");
}

static void test_removed_target_survivors_policy_goes_on(void)
{
    TargetCheck c;
    TargetSet s;
    setup();
    s = two(TARGET_POLICY_SURVIVORS);
    CHECK(zones_move(&zones, a.instance, GY1, 0u) == ZONES_OK);
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.resolves == 1 && c.valid_count == 1u && c.survivor[0].value == b.instance.value);
    CHECK(zones_move(&zones, b.instance, GY1, 1u) == ZONES_OK);
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.resolves == 0 && c.valid_count == 0u);
    PASS("under_the_survivors_policy_the_effect_goes_on_until_none_is_left");
}

static void test_new_occupant_is_never_the_target(void)
{
    TargetCheck c;
    TargetSet s;
    CardRef other, fresh;
    setup();
    s = two(TARGET_POLICY_SURVIVORS);
    CHECK(zones_remove(&zones, a.instance) == ZONES_OK);
    CHECK(ids_instance_create(&ids, (DefinitionId){300u}, &other) == IDS_OK && zones_place(&zones, other.instance, MON1, 0u) == ZONES_OK);
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.valid[0] == 0u && c.valid_count == 1u && c.survivor[0].value == b.instance.value);
    /* the same card coming back to the same slot is a new incarnation and also not the target */
    CHECK(zones_remove(&zones, other.instance) == ZONES_OK);
    CHECK(stale_leave_and_return(&ids, &zones, a.instance, MON1, 0u, &fresh) == STALE_OK);
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.valid[0] == 0u && c.valid_count == 1u);
    PASS("a_new_card_or_a_new_incarnation_in_the_slot_is_never_taken_for_the_target");
}

static void test_a_target_in_a_pile_is_found_by_identity(void)
{
    static const ZoneId GONE = {1u, (uint8_t)ZONE_BANISHED};
    TargetCheck c;
    TargetSet s;
    CardRef fresh;
    setup();
    CHECK(zones_move(&zones, a.instance, GY1, 0u) == ZONES_OK && zones_move(&zones, b.instance, GY1, 1u) == ZONES_OK);
    targets_init(&s, TARGET_POLICY_ALL);
    CHECK(targets_declare(&s, b, GY1, 1u) == TARGETS_OK);
    CHECK(zones_move(&zones, a.instance, GONE, 0u) == ZONES_OK);              /* b shifts from position 1 to 0 */
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.resolves == 1 && c.survivor[0].value == b.instance.value);
    CHECK(zones_move(&zones, b.instance, GONE, 1u) == ZONES_OK);              /* another pile: no longer the target */
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.resolves == 0);
    CHECK(stale_leave_and_return(&ids, &zones, b.instance, GY1, 0u, &fresh) == STALE_OK);     /* back as a new incarnation */
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.resolves == 0);
    PASS("a_target_in_a_pile_survives_a_shift_but_not_a_move_or_a_new_incarnation");
}

static void test_declare_limits_and_arguments(void)
{
    TargetCheck c;
    TargetSet s;
    CardRef zero = {{0u}, {0u}};
    setup();
    targets_init(&s, TARGET_POLICY_ALL);
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_OK && c.resolves == 0);              /* no targets: nothing to resolve for */
    CHECK(targets_declare(&s, zero, MON1, 0u) == TARGETS_INVALID_ARGUMENT && s.count == 0u);
    CHECK(targets_declare(NULL, a, MON1, 0u) == TARGETS_INVALID_ARGUMENT);
    CHECK(TARGETS_MAX == 31u);      /* the widest selection of duel_0884C718: kinds 7 to 0x25 ask for 1 to 31 cards */
    for (uint32_t i = 0u; i < TARGETS_MAX; i++) {
        CHECK(targets_declare(&s, a, MON1, 0u) == TARGETS_OK);
    }
    CHECK(targets_declare(&s, a, MON1, 0u) == TARGETS_FULL && s.count == TARGETS_MAX);
    CHECK(targets_recheck(NULL, &ids, &zones, &c) == TARGETS_INVALID_ARGUMENT && c.resolves == 0 && c.valid_count == 0u);
    CHECK(targets_recheck(&s, &ids, &zones, NULL) == TARGETS_INVALID_ARGUMENT);
    s.policy = (TargetPolicy)7;
    CHECK(targets_recheck(&s, &ids, &zones, &c) == TARGETS_INVALID_ARGUMENT);
    targets_init(NULL, TARGET_POLICY_ALL);
    PASS("declaring_is_bounded_and_bad_arguments_or_policy_are_refused");
}

int main(void)
{
    test_all_present_resolves();
    test_removed_target_all_policy_fizzles();
    test_removed_target_survivors_policy_goes_on();
    test_new_occupant_is_never_the_target();
    test_a_target_in_a_pile_is_found_by_identity();
    test_declare_limits_and_arguments();
    return 0;
}
