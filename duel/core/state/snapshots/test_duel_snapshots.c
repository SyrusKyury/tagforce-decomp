#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_snapshots.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ZoneTable zt;
static TeamLayout lay;
static LkiStore lki;

static CardRef ref(uint32_t inst, uint32_t inc)
{
    CardRef r;
    r.instance.value = inst;
    r.incarnation.value = inc;
    return r;
}

static ZoneId zid(uint8_t player, ZoneKind kind)
{
    ZoneId z;
    z.player = player;
    z.kind = (uint8_t)kind;
    return z;
}

static void setup(void)
{
    CHECK(zones_init(&zt, 2u) == ZONES_OK);
    CHECK(teams_layout_init(&lay, 2u) == TEAMS_OK);
    lki_init(&lki);
}

static const CardData PRINTED = {1800, 1500, 4u, 3u, 2u};
static const CardData EFFECTIVE = {2300, 1500, 4u, 3u, 2u};

static void test_printed_and_effective_data_stay_apart_for_a_face_up_monster(void)
{
    CardSnapshot s;
    InstanceId i;
    i.value = 1u;
    setup();
    CHECK(zones_place(&zt, i, zid(0u, ZONE_MONSTER), 2u) == ZONES_OK);
    CHECK(snap_take(&zt, &lay, 1u, ref(1u, 1u), true, &PRINTED, &EFFECTIVE, &s) == SNAP_OK);
    CHECK(s.visible == 1u && s.instance == 1u && s.position == 2u && s.player == 0u && s.kind == ZONE_MONSTER);
    CHECK(s.printed.atk == 1800 && s.effective.atk == 2300);
    PASS("printed_and_effective_data_stay_apart_for_a_face_up_monster");
}

static void test_a_face_down_card_is_hidden_from_the_opponent_but_not_the_owner(void)
{
    CardSnapshot s;
    InstanceId i;
    i.value = 1u;
    setup();
    CHECK(zones_place(&zt, i, zid(0u, ZONE_MONSTER), 0u) == ZONES_OK);
    CHECK(snap_take(&zt, &lay, 1u, ref(1u, 1u), false, &PRINTED, &EFFECTIVE, &s) == SNAP_OK);
    CHECK(s.visible == 0u && s.instance == 0u && s.incarnation == 0u);
    CHECK(s.printed.atk == 0 && s.effective.atk == 0 && s.printed.level == 0u);
    CHECK(s.player == 0u && s.kind == ZONE_MONSTER && s.position == 0u);   /* the place stays public */
    CHECK(snap_take(&zt, &lay, VIEW_PUBLIC, ref(1u, 1u), false, &PRINTED, &EFFECTIVE, &s) == SNAP_OK && s.visible == 0u);
    CHECK(snap_take(&zt, &lay, 0u, ref(1u, 1u), false, &PRINTED, &EFFECTIVE, &s) == SNAP_OK);
    CHECK(s.visible == 1u && s.face_up == 0u && s.effective.atk == 2300);
    PASS("a_face_down_card_is_hidden_from_the_opponent_but_not_the_owner");
}

static void test_hand_and_deck_cards_are_hidden_from_the_opponent_and_the_deck_from_everybody(void)
{
    CardSnapshot s;
    InstanceId a, b;
    a.value = 1u;
    b.value = 2u;
    setup();
    CHECK(zones_place(&zt, a, zid(0u, ZONE_HAND), 0u) == ZONES_OK);
    CHECK(zones_place(&zt, b, zid(0u, ZONE_DECK), 0u) == ZONES_OK);
    CHECK(snap_take(&zt, &lay, 1u, ref(1u, 1u), true, &PRINTED, &EFFECTIVE, &s) == SNAP_OK && s.visible == 0u);
    CHECK(snap_take(&zt, &lay, 0u, ref(1u, 1u), true, &PRINTED, &EFFECTIVE, &s) == SNAP_OK && s.visible == 1u);
    CHECK(snap_take(&zt, &lay, 0u, ref(2u, 1u), true, &PRINTED, &EFFECTIVE, &s) == SNAP_OK && s.visible == 0u);
    PASS("hand_and_deck_cards_are_hidden_from_the_opponent_and_the_deck_from_everybody");
}

static void test_lki_keeps_the_data_as_it_was_when_the_card_left(void)
{
    CardSnapshot s;
    CardData changed = {100, 100, 1u, 1u, 1u};
    setup();
    CHECK(lki_record(&lki, ref(1u, 1u), zid(0u, ZONE_MONSTER), 1u, true, &PRINTED, &EFFECTIVE) == SNAP_OK);
    CHECK(lki_get(&lki, &lay, 1u, ref(1u, 1u), &s) == SNAP_OK);
    CHECK(s.visible == 1u && s.effective.atk == 2300 && s.printed.atk == 1800 && s.position == 1u);
    CHECK(changed.atk == 100);          /* later data given elsewhere does not touch the record */
    CHECK(lki_get(&lki, &lay, 1u, ref(1u, 1u), &s) == SNAP_OK && s.effective.atk == 2300);
    PASS("lki_keeps_the_data_as_it_was_when_the_card_left");
}

static void test_a_card_that_left_face_down_stays_hidden_to_the_opponent_in_lki(void)
{
    CardSnapshot s;
    setup();
    CHECK(lki_record(&lki, ref(1u, 1u), zid(0u, ZONE_MONSTER), 0u, false, &PRINTED, &EFFECTIVE) == SNAP_OK);
    CHECK(lki_get(&lki, &lay, 1u, ref(1u, 1u), &s) == SNAP_OK);
    CHECK(s.visible == 0u && s.instance == 0u && s.effective.atk == 0);
    CHECK(lki_get(&lki, &lay, 0u, ref(1u, 1u), &s) == SNAP_OK && s.visible == 1u && s.effective.atk == 2300);
    PASS("a_card_that_left_face_down_stays_hidden_to_the_opponent_in_lki");
}

static void test_lki_answers_only_for_the_exact_incarnation_and_the_newest_record(void)
{
    CardSnapshot s;
    CardData later = {900, 900, 2u, 1u, 1u};
    setup();
    CHECK(lki_record(&lki, ref(1u, 1u), zid(0u, ZONE_MONSTER), 0u, true, &PRINTED, &EFFECTIVE) == SNAP_OK);
    CHECK(lki_get(&lki, &lay, 0u, ref(1u, 2u), &s) == SNAP_NOT_FOUND);
    CHECK(lki_get(&lki, &lay, 0u, ref(2u, 1u), &s) == SNAP_NOT_FOUND);
    CHECK(lki_record(&lki, ref(1u, 1u), zid(0u, ZONE_MONSTER), 3u, true, &PRINTED, &later) == SNAP_OK);
    CHECK(lki_get(&lki, &lay, 0u, ref(1u, 1u), &s) == SNAP_OK && s.effective.atk == 900 && s.position == 3u);
    PASS("lki_answers_only_for_the_exact_incarnation_and_the_newest_record");
}

static void test_the_store_replaces_the_oldest_record_when_full(void)
{
    CardSnapshot s;
    uint32_t i;
    setup();
    for (i = 1u; i <= LKI_MAX + 1u; i++) {
        CHECK(lki_record(&lki, ref(i, 1u), zid(0u, ZONE_GRAVEYARD), 0u, true, &PRINTED, &EFFECTIVE) == SNAP_OK);
    }
    CHECK(lki_get(&lki, &lay, 0u, ref(1u, 1u), &s) == SNAP_NOT_FOUND);
    CHECK(lki_get(&lki, &lay, 0u, ref(2u, 1u), &s) == SNAP_OK);
    CHECK(lki_get(&lki, &lay, 0u, ref(LKI_MAX + 1u, 1u), &s) == SNAP_OK);
    PASS("the_store_replaces_the_oldest_record_when_full");
}

static void test_bad_arguments_unknown_viewers_and_unplaced_cards_are_refused(void)
{
    CardSnapshot s;
    InstanceId i;
    i.value = 1u;
    setup();
    CHECK(snap_take(NULL, &lay, 0u, ref(1u, 1u), true, &PRINTED, &EFFECTIVE, &s) == SNAP_INVALID_ARGUMENT);
    CHECK(snap_take(&zt, &lay, 0u, ref(0u, 1u), true, &PRINTED, &EFFECTIVE, &s) == SNAP_INVALID_ARGUMENT);
    CHECK(snap_take(&zt, &lay, 0u, ref(1u, 1u), true, &PRINTED, &EFFECTIVE, &s) == SNAP_NOT_PLACED);
    CHECK(zones_place(&zt, i, zid(0u, ZONE_MONSTER), 0u) == ZONES_OK);
    CHECK(snap_take(&zt, &lay, 7u, ref(1u, 1u), true, &PRINTED, &EFFECTIVE, &s) == SNAP_UNKNOWN_VIEWER);
    CHECK(lki_record(NULL, ref(1u, 1u), zid(0u, ZONE_MONSTER), 0u, true, &PRINTED, &EFFECTIVE) == SNAP_INVALID_ARGUMENT);
    CHECK(lki_record(&lki, ref(1u, 1u), zid(0u, ZONE_KIND_COUNT), 0u, true, &PRINTED, &EFFECTIVE) == SNAP_INVALID_ARGUMENT);
    CHECK(lki_record(&lki, ref(1u, 0u), zid(0u, ZONE_MONSTER), 0u, true, &PRINTED, &EFFECTIVE) == SNAP_INVALID_ARGUMENT);
    CHECK(lki_get(&lki, &lay, 7u, ref(1u, 1u), &s) == SNAP_UNKNOWN_VIEWER);
    CHECK(lki_get(NULL, &lay, 0u, ref(1u, 1u), &s) == SNAP_INVALID_ARGUMENT);
    lki_init(NULL);
    PASS("bad_arguments_unknown_viewers_and_unplaced_cards_are_refused");
}

int main(void)
{
    test_printed_and_effective_data_stay_apart_for_a_face_up_monster();
    test_a_face_down_card_is_hidden_from_the_opponent_but_not_the_owner();
    test_hand_and_deck_cards_are_hidden_from_the_opponent_and_the_deck_from_everybody();
    test_lki_keeps_the_data_as_it_was_when_the_card_left();
    test_a_card_that_left_face_down_stays_hidden_to_the_opponent_in_lki();
    test_lki_answers_only_for_the_exact_incarnation_and_the_newest_record();
    test_the_store_replaces_the_oldest_record_when_full();
    test_bad_arguments_unknown_viewers_and_unplaced_cards_are_refused();
    return 0;
}
