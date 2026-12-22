#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sky_slice.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define DEF_SKY 10u
#define DEF_DRAGON 11u
#define DEF_OTHER 12u

static IdsRegistry ids;
static ZoneTable zones;
static StatusStore st;
static RaceTable races;
static SkyAura aura;
static CardRef sky;
static const ZoneId MON0 = {0u, (uint8_t)ZONE_MONSTER};
static const ZoneId GY0 = {0u, (uint8_t)ZONE_GRAVEYARD};
static const ZoneId GY1 = {1u, (uint8_t)ZONE_GRAVEYARD};

static CardRef make(uint32_t def)
{
    CardRef r;
    CHECK(ids_instance_create(&ids, (DefinitionId){def}, &r) == IDS_OK);
    return r;
}

static void setup(void)
{
    ids_registry_init(&ids);
    CHECK(zones_init(&zones, 2u) == ZONES_OK);
    status_init(&st);
    race_table_init(&races);
    CHECK(race_table_set(&races, DEF_SKY, RACE_DRAGON) == SKY_OK && race_table_set(&races, DEF_DRAGON, RACE_DRAGON) == SKY_OK);
    CHECK(race_table_set(&races, DEF_OTHER, RACE_OTHER) == SKY_OK);
    sky = make(DEF_SKY);
    CHECK(zones_place(&zones, sky.instance, MON0, 0u) == ZONES_OK);
    sky_init(&aura, sky, 0u);
}

static int32_t read_atk(void)
{
    int32_t v = 0;
    int ch;
    CHECK(sky_reevaluate(&aura, &st, &ids, &zones, &races, &ch) == SKY_OK);
    CHECK(sky_atk(&aura, &st, &v) == SKY_OK);
    return v;
}

static void to_gy(CardRef c, ZoneId gy, uint32_t pos)
{
    CHECK(zones_place(&zones, c.instance, gy, pos) == ZONES_OK);
}

static void test_the_worked_acceptance_example(void)
{
    CardRef d1, d2;
    int ch;
    setup();
    CHECK(read_atk() == 1800);                                   /* zero Dragons */
    d1 = make(DEF_DRAGON);
    to_gy(d1, GY0, 0u);
    CHECK(read_atk() == 2100);                                   /* one */
    d2 = make(DEF_DRAGON);
    to_gy(d2, GY0, 1u);
    CHECK(read_atk() == 2400);                                   /* two */
    CHECK(read_atk() == 2400 && read_atk() == 2400);             /* repeated reads */
    CHECK(status_count_in(&st, STATUS_ACTIVE) == 1u);            /* never duplicated */
    CHECK(sky_reevaluate(&aura, &st, &ids, &zones, &races, &ch) == SKY_OK && ch == 0);
    CHECK(zones_remove(&zones, d2.instance) == ZONES_OK);
    CHECK(read_atk() == 2100);                                   /* removing one */
    PASS("sky_dragon_reads_1800_2100_2400_repeats_stable_and_removing_one_returns_2100");
}

static void test_other_graveyards_and_other_races_do_not_count(void)
{
    CardRef opp, other;
    setup();
    opp = make(DEF_DRAGON);
    to_gy(opp, GY1, 0u);                                         /* opponent's Graveyard */
    CHECK(read_atk() == 1800);
    other = make(DEF_OTHER);
    to_gy(other, GY0, 0u);
    CHECK(read_atk() == 1800);
    CHECK(status_count_in(&st, STATUS_ACTIVE) == 0u);
    PASS("a_dragon_in_the_opponent_graveyard_and_a_non_dragon_have_no_effect");
}

static void test_removing_the_aura_removes_the_contribution_exactly_once(void)
{
    CardRef d1;
    int32_t v;
    setup();
    d1 = make(DEF_DRAGON);
    to_gy(d1, GY0, 0u);
    CHECK(read_atk() == 2100);
    CHECK(sky_remove(&aura, &st) == SKY_OK);
    CHECK(sky_atk(&aura, &st, &v) == SKY_OK && v == 1800);
    CHECK(status_count_in(&st, STATUS_EXPIRED) == 1u && status_count_in(&st, STATUS_ACTIVE) == 0u);
    CHECK(sky_remove(&aura, &st) == SKY_OK && status_count_in(&st, STATUS_EXPIRED) == 1u);   /* a second removal changes nothing */
    PASS("removing_the_aura_expires_its_contribution_exactly_once");
}

static void test_a_new_incarnation_does_not_inherit_the_bonus(void)
{
    CardRef d1, again;
    SkyAura a2;
    int32_t v;
    setup();
    d1 = make(DEF_DRAGON);
    to_gy(d1, GY0, 0u);
    CHECK(read_atk() == 2100);
    CHECK(sky_remove(&aura, &st) == SKY_OK);
    CHECK(ids_instance_new_incarnation(&ids, sky.instance, &again) == IDS_OK);
    sky_init(&a2, again, 0u);
    CHECK(sky_atk(&a2, &st, &v) == SKY_OK && v == 1800);
    PASS("a_new_incarnation_of_the_card_starts_from_the_base_value");
}

static void test_arguments(void)
{
    int32_t v;
    int ch;
    SkyAura zero;
    CardRef none = {{0u}, {0u}};
    setup();
    CHECK(race_table_set(NULL, 1u, RACE_DRAGON) == SKY_INVALID_ARGUMENT && race_table_set(&races, 0u, RACE_DRAGON) == SKY_INVALID_ARGUMENT);
    CHECK(race_table_set(&races, 5u, (Race)7) == SKY_INVALID_ARGUMENT);
    CHECK(race_table_set(&races, DEF_DRAGON, RACE_OTHER) == SKY_OK && race_table_set(&races, DEF_DRAGON, RACE_DRAGON) == SKY_OK);
    sky_init(&zero, none, 0u);
    CHECK(sky_reevaluate(&zero, &st, &ids, &zones, &races, &ch) == SKY_INVALID_ARGUMENT);
    CHECK(sky_reevaluate(&aura, NULL, &ids, &zones, &races, &ch) == SKY_INVALID_ARGUMENT && sky_reevaluate(NULL, &st, &ids, &zones, &races, &ch) == SKY_INVALID_ARGUMENT);
    CHECK(sky_atk(&aura, &st, NULL) == SKY_INVALID_ARGUMENT && sky_remove(NULL, &st) == SKY_INVALID_ARGUMENT);
    CHECK(sky_atk(&aura, &st, &v) == SKY_OK && v == 1800);
    sky_init(NULL, sky, 0u);
    race_table_init(NULL);
    for (uint32_t d = 100u; d < 100u + RACE_TABLE_MAX; d++) {
        SkyStatus s = race_table_set(&races, d, RACE_DRAGON);
        if (s != SKY_OK) {
            break;
        }
    }
    CHECK(race_table_set(&races, 9999u, RACE_DRAGON) == SKY_INVALID_ARGUMENT);          /* table full */
    PASS("bad_arguments_are_refused_and_a_full_race_table_is_reported");
}

int main(void)
{
    test_the_worked_acceptance_example();
    test_other_graveyards_and_other_races_do_not_count();
    test_removing_the_aura_removes_the_contribution_exactly_once();
    test_a_new_incarnation_does_not_inherit_the_bonus();
    test_arguments();
    return 0;
}
