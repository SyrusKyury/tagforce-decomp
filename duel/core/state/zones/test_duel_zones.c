#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_zones.h"

static ZoneTable table;

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static InstanceId inst(uint32_t v)
{
    InstanceId i = {v};
    return i;
}

static ZoneId zone(uint8_t player, ZoneKind kind)
{
    ZoneId z = {player, (uint8_t)kind};
    return z;
}

static void fresh(void)
{
    CHECK(zones_init(&table, 2) == ZONES_OK);
}

static uint32_t at(ZoneId z, uint32_t pos)
{
    InstanceId i = {0};
    return zones_at(&table, z, pos, &i) == ZONES_OK ? i.value : 0u;
}

static void test_capacity_and_kinds(void)
{
    CHECK(zones_capacity(ZONE_MONSTER) == 5u && zones_capacity(ZONE_SPELL_TRAP) == 5u && zones_capacity(ZONE_FIELD) == 1u);
    CHECK(zones_capacity(ZONE_DECK) == ZONES_PILE_CAPACITY && zones_capacity(ZONE_GRAVEYARD) == ZONES_PILE_CAPACITY);
    CHECK(zones_capacity(ZONE_KIND_COUNT) == 0u && zones_capacity((ZoneKind)99) == 0u);
    CHECK(zones_is_slot_zone(ZONE_MONSTER) && zones_is_slot_zone(ZONE_FIELD) && !zones_is_slot_zone(ZONE_HAND));
    PASS("capacities_and_slot_kinds");
}

static void test_init(void)
{
    CHECK(zones_init(NULL, 2) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_init(&table, 3) == ZONES_INVALID_ARGUMENT);
    fresh();
    CHECK(zones_invariant_holds(&table));
    CHECK(zones_count(&table, zone(0, ZONE_HAND)) == 0u);
    PASS("init_gives_an_empty_consistent_table");
}

static void test_place_pile_orders_and_inserts(void)
{
    ZoneId hand = zone(0, ZONE_HAND);
    fresh();
    CHECK(zones_place(&table, inst(1), hand, 0) == ZONES_OK);
    CHECK(zones_place(&table, inst(2), hand, 1) == ZONES_OK);
    CHECK(zones_place(&table, inst(3), hand, 1) == ZONES_OK);   /* inserted between */
    CHECK(at(hand, 0) == 1u && at(hand, 1) == 3u && at(hand, 2) == 2u && zones_count(&table, hand) == 3u);
    CHECK(zones_invariant_holds(&table));
    PASS("pile_insert_keeps_order");
}

static void test_place_slot(void)
{
    ZoneId mon = zone(1, ZONE_MONSTER);
    fresh();
    CHECK(zones_place(&table, inst(5), mon, 2) == ZONES_OK);
    CHECK(at(mon, 2) == 5u && at(mon, 0) == 0u && zones_count(&table, mon) == 1u);
    CHECK(zones_place(&table, inst(6), mon, 2) == ZONES_POSITION_INVALID);   /* occupied */
    CHECK(zones_place(&table, inst(6), mon, 5) == ZONES_POSITION_INVALID);   /* beyond the five slots */
    CHECK(zones_place(&table, inst(6), zone(0, ZONE_FIELD), 1) == ZONES_POSITION_INVALID);
    CHECK(zones_invariant_holds(&table));
    PASS("slot_zone_rejects_occupied_and_out_of_range");
}

static void test_place_refusals_change_nothing(void)
{
    ZoneId hand = zone(0, ZONE_HAND);
    ZoneTable before;
    fresh();
    CHECK(zones_place(&table, inst(1), hand, 0) == ZONES_OK);
    before = table;
    CHECK(zones_place(&table, inst(1), zone(0, ZONE_DECK), 0) == ZONES_ALREADY_PLACED);
    CHECK(zones_place(&table, inst(2), hand, 5) == ZONES_POSITION_INVALID);
    CHECK(zones_place(&table, inst(0), hand, 0) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_place(&table, inst(IDS_MAX_INSTANCES + 1u), hand, 0) == ZONES_UNKNOWN_INSTANCE);
    CHECK(zones_place(&table, inst(2), zone(2, ZONE_HAND), 0) == ZONES_INVALID_ARGUMENT);   /* player 2 in a duel of 2 */
    CHECK(zones_place(&table, inst(2), zone(0, ZONE_KIND_COUNT), 0) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_place(NULL, inst(2), hand, 0) == ZONES_INVALID_ARGUMENT);
    CHECK(memcmp(&before, &table, sizeof table) == 0);
    PASS("refused_placements_change_nothing");
}

static void test_pile_full(void)
{
    ZoneId grave = zone(0, ZONE_GRAVEYARD);
    fresh();
    for (uint32_t i = 1; i <= ZONES_PILE_CAPACITY; i++) {
        CHECK(zones_place(&table, inst(i), grave, i - 1u) == ZONES_OK);
    }
    CHECK(zones_place(&table, inst(ZONES_PILE_CAPACITY + 1u), grave, 0) == ZONES_FULL);
    CHECK(!table.placed[ZONES_PILE_CAPACITY + 1u] && zones_invariant_holds(&table));
    PASS("full_pile_reports_full");
}

static void test_remove(void)
{
    ZoneId hand = zone(0, ZONE_HAND), mon = zone(0, ZONE_MONSTER);
    fresh();
    zones_place(&table, inst(1), hand, 0);
    zones_place(&table, inst(2), hand, 1);
    zones_place(&table, inst(3), hand, 2);
    zones_place(&table, inst(4), mon, 0);
    CHECK(zones_remove(&table, inst(2)) == ZONES_OK);
    CHECK(at(hand, 0) == 1u && at(hand, 1) == 3u && zones_count(&table, hand) == 2u);
    CHECK(zones_remove(&table, inst(4)) == ZONES_OK && at(mon, 0) == 0u && zones_count(&table, mon) == 0u);
    CHECK(zones_remove(&table, inst(2)) == ZONES_NOT_PLACED);
    CHECK(zones_remove(&table, inst(0)) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_remove(&table, inst(IDS_MAX_INSTANCES + 1u)) == ZONES_UNKNOWN_INSTANCE);
    CHECK(zones_remove(NULL, inst(1)) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_invariant_holds(&table));
    PASS("remove_closes_gaps_in_piles_and_frees_slots");
}

static void test_move_is_atomic_and_single_location(void)
{
    ZoneId hand = zone(0, ZONE_HAND), mon = zone(0, ZONE_MONSTER), grave = zone(0, ZONE_GRAVEYARD);
    ZoneId where;
    fresh();
    zones_place(&table, inst(1), hand, 0);
    CHECK(zones_move(&table, inst(1), mon, 0) == ZONES_OK);
    CHECK(zones_locate(&table, inst(1), &where) == ZONES_OK && where.kind == ZONE_MONSTER);
    CHECK(zones_count(&table, hand) == 0u && at(mon, 0) == 1u);
    CHECK(zones_move(&table, inst(1), grave, 0) == ZONES_OK);
    CHECK(at(mon, 0) == 0u && at(grave, 0) == 1u && zones_invariant_holds(&table));
    PASS("move_leaves_exactly_one_location");
}

static void test_failed_move_puts_the_card_back(void)
{
    ZoneId hand = zone(0, ZONE_HAND), mon = zone(0, ZONE_MONSTER);
    ZoneTable before;
    fresh();
    zones_place(&table, inst(1), hand, 0);
    zones_place(&table, inst(2), hand, 1);
    zones_place(&table, inst(3), hand, 2);
    zones_place(&table, inst(9), mon, 4);
    before = table;
    CHECK(zones_move(&table, inst(2), mon, 4) == ZONES_POSITION_INVALID);   /* occupied slot */
    CHECK(memcmp(&before, &table, sizeof table) == 0);                      /* inst 2 is back at hand position 1 */
    CHECK(at(hand, 1) == 2u && zones_invariant_holds(&table));
    CHECK(zones_move(&table, inst(2), zone(7, ZONE_HAND), 0) == ZONES_INVALID_ARGUMENT);
    CHECK(memcmp(&before, &table, sizeof table) == 0);
    PASS("refused_move_restores_the_exact_position");
}

static void test_move_within_one_zone(void)
{
    ZoneId hand = zone(0, ZONE_HAND), mon = zone(0, ZONE_MONSTER);
    fresh();
    zones_place(&table, inst(1), hand, 0);
    zones_place(&table, inst(2), hand, 1);
    zones_place(&table, inst(3), hand, 2);
    CHECK(zones_move(&table, inst(1), hand, 2) == ZONES_OK);   /* to the top: 2 3 1 */
    CHECK(at(hand, 0) == 2u && at(hand, 1) == 3u && at(hand, 2) == 1u);
    zones_place(&table, inst(4), mon, 0);
    CHECK(zones_move(&table, inst(4), mon, 3) == ZONES_OK && at(mon, 3) == 4u && at(mon, 0) == 0u);
    CHECK(zones_move(&table, inst(4), mon, 3) == ZONES_OK);    /* staying in place is allowed */
    CHECK(zones_invariant_holds(&table));
    PASS("move_inside_one_zone");
}

static void test_move_errors(void)
{
    ZoneId hand = zone(0, ZONE_HAND);
    fresh();
    CHECK(zones_move(&table, inst(1), hand, 0) == ZONES_NOT_PLACED);
    CHECK(zones_move(&table, inst(0), hand, 0) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_move(&table, inst(IDS_MAX_INSTANCES + 1u), hand, 0) == ZONES_UNKNOWN_INSTANCE);
    CHECK(zones_move(NULL, inst(1), hand, 0) == ZONES_INVALID_ARGUMENT);
    PASS("move_of_unplaced_or_bad_instances_is_rejected");
}

static void test_locate_and_at_errors(void)
{
    ZoneId hand = zone(0, ZONE_HAND), mon = zone(0, ZONE_MONSTER), w;
    InstanceId i;
    fresh();
    zones_place(&table, inst(1), hand, 0);
    CHECK(zones_locate(&table, inst(2), &w) == ZONES_NOT_PLACED);
    CHECK(zones_locate(&table, inst(0), &w) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_locate(&table, inst(IDS_MAX_INSTANCES + 1u), &w) == ZONES_UNKNOWN_INSTANCE);
    CHECK(zones_locate(&table, inst(1), NULL) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_locate(NULL, inst(1), &w) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_at(&table, hand, 1, &i) == ZONES_POSITION_INVALID);
    CHECK(zones_at(&table, mon, 0, &i) == ZONES_NOT_PLACED);
    CHECK(zones_at(&table, mon, 5, &i) == ZONES_POSITION_INVALID);
    CHECK(zones_at(&table, zone(3, ZONE_HAND), 0, &i) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_at(&table, hand, 0, NULL) == ZONES_INVALID_ARGUMENT);
    CHECK(zones_count(&table, zone(9, ZONE_HAND)) == 0u && zones_count(NULL, hand) == 0u);
    PASS("queries_report_why_they_have_no_answer");
}

static void test_invariant_detects_corruption(void)
{
    ZoneId hand = zone(0, ZONE_HAND), deck = zone(0, ZONE_DECK);
    fresh();
    zones_place(&table, inst(1), hand, 0);
    zones_place(&table, inst(2), hand, 1);
    CHECK(zones_invariant_holds(&table));
    ZoneTable bad = table;
    bad.item[0][ZONE_DECK][0] = 1u; bad.count[0][ZONE_DECK] = 1u;           /* the same card in two zones */
    CHECK(!zones_invariant_holds(&bad));
    bad = table; bad.item[0][ZONE_HAND][1] = 0u;                            /* gap in a pile */
    CHECK(!zones_invariant_holds(&bad));
    bad = table; bad.count[0][ZONE_HAND] = 3u;                              /* count too large */
    CHECK(!zones_invariant_holds(&bad));
    bad = table; bad.placed[7] = true;                                      /* marked placed, in no zone */
    CHECK(!zones_invariant_holds(&bad));
    bad = table; bad.where[1] = deck;                                       /* record names another zone */
    CHECK(!zones_invariant_holds(&bad));
    bad = table; bad.item[0][ZONE_HAND][5] = 2u;                            /* item beyond the used part */
    CHECK(!zones_invariant_holds(&bad));
    bad = table; bad.item[0][ZONE_HAND][0] = IDS_MAX_INSTANCES + 5u;        /* id out of range */
    CHECK(!zones_invariant_holds(&bad));
    CHECK(!zones_invariant_holds(NULL));
    bad = table; bad.player_count = 3;
    CHECK(!zones_invariant_holds(&bad));
    PASS("audit_detects_duplicates_gaps_and_stale_records");
}

static void test_random_walk_keeps_the_invariant(void)
{
    uint32_t seed = 12345u;
    fresh();
    for (int step = 0; step < 5000; step++) {
        seed = seed * 1103515245u + 12345u;
        uint32_t instv = 1u + (seed >> 8) % 40u;
        uint32_t kind = (seed >> 16) % ZONE_KIND_COUNT;
        ZoneId z = zone((uint8_t)((seed >> 4) & 1u), (ZoneKind)kind);
        uint32_t pos = (seed >> 20) % 6u;
        switch ((seed >> 3) % 3u) {
        case 0: (void)zones_place(&table, inst(instv), z, pos); break;
        case 1: (void)zones_remove(&table, inst(instv)); break;
        default: (void)zones_move(&table, inst(instv), z, pos); break;
        }
        CHECK(zones_invariant_holds(&table));
    }
    PASS("random_operations_never_break_the_invariant");
}

int main(void)
{
    test_capacity_and_kinds();
    test_init();
    test_place_pile_orders_and_inserts();
    test_place_slot();
    test_place_refusals_change_nothing();
    test_pile_full();
    test_remove();
    test_move_is_atomic_and_single_location();
    test_failed_move_puts_the_card_back();
    test_move_within_one_zone();
    test_move_errors();
    test_locate_and_at_errors();
    test_invariant_detects_corruption();
    test_random_walk_keeps_the_invariant();
    return 0;
}
