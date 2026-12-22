#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_views.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ZoneTable table;
static TeamLayout layout;
static ViewEntry buf[256];

static InstanceId inst(uint32_t v)
{
    InstanceId i = {v};
    return i;
}

static void put(uint32_t id, uint8_t player, ZoneKind kind, uint32_t pos)
{
    ZoneId z = {player, (uint8_t)kind};
    CHECK(zones_place(&table, inst(id), z, pos) == ZONES_OK);
}

/* Two players. P0: deck 1,2,3  hand 4,5  monster slot0 = 6  graveyard 7  extra 8.  P1: deck 11,12  hand 13  monster slot1 = 14. */
static void setup2(void)
{
    CHECK(zones_init(&table, 2u) == ZONES_OK && teams_layout_init(&layout, 2u) == TEAMS_OK);
    put(1u, 0u, ZONE_DECK, 0u); put(2u, 0u, ZONE_DECK, 1u); put(3u, 0u, ZONE_DECK, 2u);
    put(4u, 0u, ZONE_HAND, 0u); put(5u, 0u, ZONE_HAND, 1u);
    put(6u, 0u, ZONE_MONSTER, 0u); put(7u, 0u, ZONE_GRAVEYARD, 0u); put(8u, 0u, ZONE_EXTRA, 0u);
    put(11u, 1u, ZONE_DECK, 0u); put(12u, 1u, ZONE_DECK, 1u);
    put(13u, 1u, ZONE_HAND, 0u); put(14u, 1u, ZONE_MONSTER, 1u);
}

static size_t visible_count(const ViewEntry *v, size_t n)
{
    size_t c = 0u;
    for (size_t i = 0u; i < n; i++) {
        c += v[i].instance != 0u;
    }
    return c;
}

static int has_instance(const ViewEntry *v, size_t n, uint32_t id)
{
    for (size_t i = 0u; i < n; i++) {
        if (v[i].instance == id) {
            return 1;
        }
    }
    return 0;
}

static void test_visibility_rules(void)
{
    CHECK(view_can_see(0u, 0u, ZONE_HAND) && !view_can_see(1u, 0u, ZONE_HAND) && !view_can_see(VIEW_PUBLIC, 0u, ZONE_HAND));
    CHECK(view_can_see(0u, 0u, ZONE_EXTRA) && !view_can_see(1u, 0u, ZONE_EXTRA));
    CHECK(!view_can_see(0u, 0u, ZONE_DECK) && !view_can_see(1u, 0u, ZONE_DECK));
    CHECK(view_can_see(1u, 0u, ZONE_MONSTER) && view_can_see(VIEW_PUBLIC, 0u, ZONE_GRAVEYARD));
    CHECK(view_can_see(1u, 0u, ZONE_SPELL_TRAP) && view_can_see(1u, 0u, ZONE_FIELD) && view_can_see(1u, 0u, ZONE_BANISHED));
    CHECK(!view_can_see(0u, 0u, ZONE_KIND_COUNT));
    PASS("who_sees_which_zone_follows_the_table");
}

static void test_each_viewer_sees_only_what_it_may(void)
{
    size_t need = 0u;
    setup2();
    CHECK(view_build(&table, &layout, 0u, buf, 256u, &need) == VIEW_OK && need == 12u && need == view_entry_count(&table));
    CHECK(has_instance(buf, need, 4u) && has_instance(buf, need, 8u) && has_instance(buf, need, 6u) && has_instance(buf, need, 14u));
    CHECK(!has_instance(buf, need, 1u) && !has_instance(buf, need, 13u) && !has_instance(buf, need, 11u));
    CHECK(visible_count(buf, need) == 6u);      /* hand 2, extra 1, both monsters, graveyard 1 */
    PASS("the_owner_sees_hand_and_extra_but_not_the_deck");
}

static void test_the_opponent_and_the_spectator(void)
{
    size_t need = 0u;
    setup2();
    CHECK(view_build(&table, &layout, 1u, buf, 256u, &need) == VIEW_OK && need == 12u);
    CHECK(has_instance(buf, need, 13u) && has_instance(buf, need, 6u) && has_instance(buf, need, 7u));
    CHECK(!has_instance(buf, need, 4u) && !has_instance(buf, need, 5u) && !has_instance(buf, need, 8u) && !has_instance(buf, need, 2u));
    CHECK(view_build(&table, &layout, VIEW_PUBLIC, buf, 256u, &need) == VIEW_OK && need == 12u);
    CHECK(has_instance(buf, need, 6u) && has_instance(buf, need, 14u) && has_instance(buf, need, 7u));
    CHECK(visible_count(buf, need) == 3u);
    PASS("the_opponent_and_a_spectator_see_only_public_zones_and_their_own_cards");
}

static void test_partner_hands_stay_private(void)
{
    CHECK(zones_init(&table, 4u) == ZONES_OK && teams_layout_init(&layout, 4u) == TEAMS_OK);
    put(1u, 0u, ZONE_HAND, 0u);
    put(2u, 2u, ZONE_HAND, 0u);       /* player 2 is player 0's partner */
    put(3u, 0u, ZONE_MONSTER, 0u);
    size_t need = 0u;
    CHECK(view_build(&table, &layout, 0u, buf, 256u, &need) == VIEW_OK && need == 3u);
    CHECK(has_instance(buf, need, 1u) && !has_instance(buf, need, 2u) && has_instance(buf, need, 3u));
    CHECK(view_build(&table, &layout, 2u, buf, 256u, &need) == VIEW_OK);
    CHECK(has_instance(buf, need, 2u) && !has_instance(buf, need, 1u) && has_instance(buf, need, 3u));
    CHECK(view_build(&table, &layout, 3u, buf, 256u, &need) == VIEW_OK);
    CHECK(!has_instance(buf, need, 1u) && !has_instance(buf, need, 2u) && has_instance(buf, need, 3u));
    PASS("a_tag_partner_does_not_see_the_other_partners_hand");
}

static void test_hidden_cards_keep_place_but_lose_identity(void)
{
    size_t need = 0u;
    setup2();
    CHECK(view_build(&table, &layout, 1u, buf, 256u, &need) == VIEW_OK);
    size_t hidden = 0u;
    for (size_t i = 0u; i < need; i++) {
        if (buf[i].instance == 0u) {
            hidden++;
            CHECK(buf[i].player < 2u && buf[i].kind < ZONE_KIND_COUNT);
        }
    }
    CHECK(hidden == 8u);
    CHECK(buf[0].player == 0u && buf[0].kind == ZONE_DECK && buf[0].position == 0u && buf[0].instance == 0u);
    PASS("hidden_cards_keep_their_place_in_the_list_with_instance_zero");
}

static void test_a_shuffle_of_a_hidden_zone_is_invisible(void)
{
    static ViewEntry before[256], after[256];
    size_t n1 = 0u, n2 = 0u;
    setup2();
    CHECK(view_build(&table, &layout, 1u, before, 256u, &n1) == VIEW_OK);
    /* reverse player 0's deck by remove and re-place */
    CHECK(zones_remove(&table, inst(1u)) == ZONES_OK && zones_place(&table, inst(1u), (ZoneId){0u, ZONE_DECK}, 2u) == ZONES_OK);
    CHECK(zones_remove(&table, inst(3u)) == ZONES_OK && zones_place(&table, inst(3u), (ZoneId){0u, ZONE_DECK}, 0u) == ZONES_OK);
    CHECK(view_build(&table, &layout, 1u, after, 256u, &n2) == VIEW_OK);
    CHECK(n1 == n2 && memcmp(before, after, n1 * sizeof before[0]) == 0);
    CHECK(view_build(&table, &layout, 0u, after, 256u, &n2) == VIEW_OK);        /* the owner sees no deck identities either */
    CHECK(!has_instance(after, n2, 1u) && !has_instance(after, n2, 2u) && !has_instance(after, n2, 3u));
    PASS("shuffling_a_deck_does_not_change_the_opponents_view");
}

static void test_a_view_does_not_change_the_table_and_short_buffers_write_nothing(void)
{
    static ZoneTable copy;
    size_t need = 0u;
    setup2();
    copy = table;
    CHECK(view_build(&table, &layout, 0u, buf, 256u, &need) == VIEW_OK);
    CHECK(memcmp(&copy, &table, sizeof table) == 0);
    memset(buf, 0xAB, sizeof buf);
    CHECK(view_build(&table, &layout, 0u, buf, 5u, &need) == VIEW_BUFFER_TOO_SMALL && need == 12u);
    CHECK(((unsigned char *)buf)[0] == 0xABu && ((unsigned char *)&buf[4])[sizeof buf[4] - 1u] == 0xABu);
    need = 77u;
    CHECK(view_build(&table, &layout, 0u, NULL, 0u, &need) == VIEW_BUFFER_TOO_SMALL && need == 12u);
    CHECK(view_build(&table, &layout, 0u, buf, 12u, NULL) == VIEW_OK);
    PASS("building_a_view_changes_nothing_and_a_short_buffer_gets_the_required_size_only");
}

static void test_arguments(void)
{
    size_t need = 5u;
    setup2();
    TeamLayout four;
    CHECK(teams_layout_init(&four, 4u) == TEAMS_OK);
    CHECK(view_build(NULL, &layout, 0u, buf, 256u, &need) == VIEW_INVALID_ARGUMENT);
    CHECK(view_build(&table, NULL, 0u, buf, 256u, &need) == VIEW_INVALID_ARGUMENT);
    CHECK(view_build(&table, &four, 0u, buf, 256u, &need) == VIEW_INVALID_ARGUMENT);
    CHECK(view_build(&table, &layout, 2u, buf, 256u, &need) == VIEW_UNKNOWN_VIEWER);
    CHECK(view_build(&table, &layout, 9u, buf, 256u, &need) == VIEW_UNKNOWN_VIEWER && need == 5u);
    CHECK(view_entry_count(NULL) == 0u);
    CHECK(zones_init(&table, 2u) == ZONES_OK && view_build(&table, &layout, 0u, NULL, 0u, &need) == VIEW_OK && need == 0u);
    PASS("bad_arguments_and_unknown_viewers_are_refused");
}

int main(void)
{
    test_visibility_rules();
    test_each_viewer_sees_only_what_it_may();
    test_the_opponent_and_the_spectator();
    test_partner_hands_stay_private();
    test_hidden_cards_keep_place_but_lose_identity();
    test_a_shuffle_of_a_hidden_zone_is_invisible();
    test_a_view_does_not_change_the_table_and_short_buffers_write_nothing();
    test_arguments();
    return 0;
}
