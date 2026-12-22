#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_destinations.h"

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
static uint32_t card[16];

static void setup(uint32_t n)
{
    ids_registry_init(&ids);
    CHECK(zones_init(&zones, 2u) == ZONES_OK);
    for (uint32_t i = 0u; i < n; i++) {
        CardRef r;
        CHECK(ids_instance_create(&ids, (DefinitionId){100u + i}, &r) == IDS_OK);
        card[i] = r.instance.value;
        CHECK(zones_place(&zones, r.instance, (ZoneId){0u, (uint8_t)ZONE_MONSTER}, i) == ZONES_OK);
    }
}

static Procedure proc(ProcConsume a, ProcConsume b)
{
    Procedure p;
    memset(&p, 0, sizeof p);
    p.key = 1u;
    p.method = (uint8_t)PROC_FUSION;
    p.origin = (uint8_t)PROC_DIRECT;
    p.slot_count = 2u;
    p.slot[0] = (MaterialSlot){1u, 1u, 0u, (uint8_t)a};
    p.slot[1] = (MaterialSlot){1u, 1u, 0u, (uint8_t)b};
    return p;
}

static ZoneKind kind_of(uint32_t inst)
{
    ZoneId z;
    CHECK(zones_locate(&zones, (InstanceId){inst}, &z) == ZONES_OK);
    return (ZoneKind)z.kind;
}

static void test_each_slot_sends_its_materials_where_the_route_says(void)
{
    Procedure p = proc(PROC_TO_GRAVEYARD, PROC_BANISH);
    uint32_t m[2];
    uint8_t own[2] = {0u, 0u};
    DestPlan plan;
    DestReceipt r;
    setup(2u);
    m[0] = card[0];
    m[1] = card[1];
    memset(&plan, 0, sizeof plan);
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_OK && r.count == 2u && r.moved_count == 2u);
    CHECK(kind_of(card[0]) == ZONE_GRAVEYARD && kind_of(card[1]) == ZONE_BANISHED && zones_invariant_holds(&zones));
    CHECK(r.consume[0] == (uint8_t)PROC_TO_GRAVEYARD && r.consume[1] == (uint8_t)PROC_BANISH);
    PASS("each_slot_sends_its_materials_to_the_zone_the_route_names");
}

static void test_keep_and_return_to_deck(void)
{
    Procedure p = proc(PROC_KEEP, PROC_RETURN_TO_DECK);
    uint32_t m[2];
    uint8_t own[2] = {0u, 1u};
    DestPlan plan;
    DestReceipt r;
    ZoneId deck1 = {1u, (uint8_t)ZONE_DECK};
    InstanceId top;
    setup(2u);
    m[0] = card[0];
    m[1] = card[1];
    memset(&plan, 0, sizeof plan);
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_OK && r.moved[0] == 0u && r.moved[1] == 1u && r.moved_count == 1u);
    CHECK(kind_of(card[0]) == ZONE_MONSTER);
    CHECK(kind_of(card[1]) == ZONE_DECK && zones_count(&zones, deck1) == 1u);                   /* the owner's deck, not the controller's */
    CHECK(zones_at(&zones, deck1, 0u, &top) == ZONES_OK && top.value == card[1]);
    PASS("keep_leaves_the_card_in_place_and_a_returned_card_goes_to_its_owner_deck");
}

static void test_override_only_where_permitted(void)
{
    Procedure p = proc(PROC_TO_GRAVEYARD, PROC_TO_GRAVEYARD);
    uint32_t m[2];
    uint8_t own[2] = {0u, 0u};
    DestPlan plan;
    DestReceipt r;
    ZoneTable before;
    setup(2u);
    m[0] = card[0];
    m[1] = card[1];
    memset(&plan, 0, sizeof plan);
    plan.override_count = 1u;
    plan.override_[0].position = 1u;
    plan.override_[0].consume = (uint8_t)PROC_BANISH;
    before = zones;
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_OVERRIDE_NOT_PERMITTED && memcmp(&zones, &before, sizeof zones) == 0);
    plan.allow_override = 1u;
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_OK);
    CHECK(kind_of(card[0]) == ZONE_GRAVEYARD && kind_of(card[1]) == ZONE_BANISHED);
    PASS("an_override_replaces_the_route_only_when_the_plan_permits_it");
}

static void test_all_or_nothing_when_a_zone_is_full_or_a_card_is_not_placed(void)
{
    Procedure p = proc(PROC_BANISH, PROC_TO_GRAVEYARD);
    uint32_t m[2];
    uint8_t own[2] = {0u, 0u};
    DestPlan plan;
    DestReceipt r;
    ZoneTable before;
    setup(2u);
    m[0] = card[0];
    m[1] = card[1];
    memset(&plan, 0, sizeof plan);
    for (uint32_t i = 0u; i < ZONES_PILE_CAPACITY; i++) {                       /* fill player 0's graveyard */
        CardRef f;
        CHECK(ids_instance_create(&ids, (DefinitionId){900u}, &f) == IDS_OK);
        CHECK(zones_place(&zones, f.instance, (ZoneId){0u, (uint8_t)ZONE_GRAVEYARD}, i) == ZONES_OK);
    }
    before = zones;
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_ZONE_ERROR && r.moved_count == 0u);
    CHECK(memcmp(&zones, &before, sizeof zones) == 0 && kind_of(card[0]) == ZONE_MONSTER);       /* the first card did not move either */
    setup(2u);
    m[0] = card[0];
    m[1] = 999u;                                                                 /* not placed */
    before = zones;
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_NOT_PLACED && memcmp(&zones, &before, sizeof zones) == 0);
    PASS("a_full_zone_or_an_unplaced_card_leaves_every_material_where_it_was");
}

static void test_arguments(void)
{
    Procedure p = proc(PROC_TO_GRAVEYARD, PROC_TO_GRAVEYARD);
    uint32_t m[2], dup[2];
    uint8_t own[2] = {0u, 0u}, badown[2] = {0u, 3u};
    DestPlan plan;
    DestReceipt r;
    setup(2u);
    m[0] = card[0];
    m[1] = card[1];
    dup[0] = card[0];
    dup[1] = card[0];
    memset(&plan, 0, sizeof plan);
    CHECK(destinations_apply(NULL, &p, m, own, 2u, &plan, &r) == DEST_INVALID_ARGUMENT && destinations_apply(&zones, NULL, m, own, 2u, &plan, &r) == DEST_INVALID_ARGUMENT);
    CHECK(destinations_apply(&zones, &p, NULL, own, 2u, &plan, &r) == DEST_INVALID_ARGUMENT && destinations_apply(&zones, &p, m, NULL, 2u, &plan, &r) == DEST_INVALID_ARGUMENT);
    CHECK(destinations_apply(&zones, &p, m, own, 2u, NULL, &r) == DEST_INVALID_ARGUMENT && destinations_apply(&zones, &p, m, own, 2u, &plan, NULL) == DEST_INVALID_ARGUMENT);
    CHECK(destinations_apply(&zones, &p, m, own, 1u, &plan, &r) == DEST_INVALID_ARGUMENT);              /* wrong number of materials */
    CHECK(destinations_apply(&zones, &p, dup, own, 2u, &plan, &r) == DEST_INVALID_ARGUMENT);            /* same card twice */
    CHECK(destinations_apply(&zones, &p, m, badown, 2u, &plan, &r) == DEST_INVALID_ARGUMENT);
    m[1] = 0u;
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_INVALID_ARGUMENT);
    m[1] = card[1];
    plan.allow_override = 1u;
    plan.override_count = 1u;
    plan.override_[0].position = 5u;
    plan.override_[0].consume = (uint8_t)PROC_BANISH;
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_INVALID_ARGUMENT);
    plan.override_[0].position = 0u;
    plan.override_[0].consume = 9u;
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_INVALID_ARGUMENT);
    plan.override_count = DEST_MAX_POSITIONS + 1u;
    CHECK(destinations_apply(&zones, &p, m, own, 2u, &plan, &r) == DEST_INVALID_ARGUMENT);
    CHECK(kind_of(card[0]) == ZONE_MONSTER && kind_of(card[1]) == ZONE_MONSTER);
    PASS("bad_arguments_duplicates_and_bad_overrides_are_refused_and_nothing_moves");
}

int main(void)
{
    test_each_slot_sends_its_materials_where_the_route_says();
    test_keep_and_return_to_deck();
    test_override_only_where_permitted();
    test_all_or_nothing_when_a_zone_is_full_or_a_card_is_not_placed();
    test_arguments();
    return 0;
}
