#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_tag.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static TagDuel da;
static TagDuel db;
static TagResult ra;
static TagResult rb;

static TagConfig cfg(uint64_t seed)
{
    TagConfig c;
    uint32_t p;
    memset(&c, 0, sizeof c);
    c.seed = seed;
    for (p = 0u; p < TAG_PLAYERS; p++) {
        c.ai_seed[p] = seed * 7u + p * 13u + 1u;
    }
    c.max_turns = 80u;
    return c;
}

static int same_journal(const TagDuel *a, const TagDuel *b)
{
    uint32_t i;
    if (a->core.journal.committed != b->core.journal.committed) {
        return 0;
    }
    for (i = 0u; i < a->core.journal.committed; i++) {
        const JournalEvent *x = &a->core.journal.events[i];
        const JournalEvent *y = &b->core.journal.events[i];
        if (x->id.value != y->id.value || x->kind != y->kind || x->actor != y->actor || x->value[0] != y->value[0] || x->value[1] != y->value[1]) {
            return 0;
        }
    }
    return 1;
}

static uint32_t count_kind(const TagDuel *d, uint16_t kind)
{
    uint32_t i;
    uint32_t n = 0u;
    for (i = 0u; i < d->core.journal.committed; i++) {
        n += (d->core.journal.events[i].kind == kind) ? 1u : 0u;
    }
    return n;
}

static void test_the_participant_alternates_inside_each_team(void)
{
    CHECK(tag_participant(1u) == 0u && tag_participant(2u) == 1u);
    CHECK(tag_participant(3u) == 2u && tag_participant(4u) == 3u);
    CHECK(tag_participant(5u) == 0u && tag_participant(6u) == 1u);
    CHECK(tag_participant(7u) == 2u && tag_participant(8u) == 3u);
    CHECK(tag_owner(1u) == 0u && tag_owner(20u) == 0u && tag_owner(21u) == 1u && tag_owner(80u) == 3u);
    PASS("the_participant_alternates_inside_each_team");
}

static void test_the_same_seed_replays_to_the_same_events_legal_actions_cursor_and_result(void)
{
    uint64_t seed;
    for (seed = 1u; seed <= 6u; seed++) {
        TagConfig c = cfg(seed);
        CHECK(tag_play(&da, &c, &ra) == TAG_OK);
        CHECK(tag_play(&db, &c, &rb) == TAG_OK);
        CHECK(ra.digest == rb.digest && ra.legal_digest == rb.legal_digest && ra.rng_cursor == rb.rng_cursor);
        CHECK(ra.winner == rb.winner && ra.reason == rb.reason && ra.turns == rb.turns && ra.decisions == rb.decisions);
        CHECK(ra.team_lp[0] == rb.team_lp[0] && ra.team_lp[1] == rb.team_lp[1] && same_journal(&da, &db));
    }
    PASS("the_same_seed_replays_to_the_same_events_legal_actions_cursor_and_result");
}

static void test_a_tag_duel_finishes_with_a_partner_rotation_and_a_team_result(void)
{
    uint64_t seed;
    uint32_t rotations = 0u;
    uint32_t partner = 0u;
    uint32_t life_wins = 0u;
    for (seed = 1u; seed <= 20u; seed++) {
        TagConfig c = cfg(seed);
        CHECK(tag_play(&da, &c, &ra) == TAG_OK);
        CHECK(ra.winner <= 2u && ra.reason >= TAG_REASON_LIFE_POINTS && ra.reason <= TAG_REASON_TURN_LIMIT);
        CHECK(ra.turns >= 3u && ra.decisions >= 4u);
        CHECK(ra.rotations == (ra.turns > 2u ? ra.turns - 2u : 0u));
        CHECK(count_kind(&da, TAG_EV_ROTATE) == ra.rotations);
        CHECK(count_kind(&da, TAG_EV_RESULT) == 1u && count_kind(&da, TAG_EV_TURN) == ra.turns);
        CHECK(ra.team_lp[0] >= 0 && ra.team_lp[1] >= 0 && ra.team_lp[0] <= TAG_START_LP && ra.team_lp[1] <= TAG_START_LP);
        if (ra.reason == TAG_REASON_LIFE_POINTS) {
            CHECK((ra.winner == 0u && ra.team_lp[1] == 0) || (ra.winner == 1u && ra.team_lp[0] == 0));
            life_wins++;
        }
        rotations += ra.rotations;
        partner += ra.partner_attacks;
        CHECK(zones_invariant_holds(&da.zones));
    }
    CHECK(rotations >= 20u);
    CHECK(partner >= 1u);          /* a monster of the partner attacked in at least one duel: the field is used by the team */
    CHECK(life_wins >= 1u);
    PASS("a_tag_duel_finishes_with_a_partner_rotation_and_a_team_result");
}

static void test_the_rotation_event_names_the_new_and_the_previous_participant(void)
{
    TagConfig c = cfg(4u);
    uint32_t i;
    CHECK(tag_play(&da, &c, &ra) == TAG_OK && ra.turns >= 5u);
    for (i = 0u; i < da.core.journal.committed; i++) {
        const JournalEvent *e = &da.core.journal.events[i];
        if (e->kind == TAG_EV_ROTATE) {
            CHECK(e->actor == tag_participant(e->value[0]));
            CHECK(e->value[1] == tag_participant(e->value[0] - 2u));
            CHECK(e->actor != e->value[1] && (e->actor % 2u) == (e->value[1] % 2u));      /* same team, the other partner */
        }
    }
    PASS("the_rotation_event_names_the_new_and_the_previous_participant");
}

static void test_private_hands_and_roles_hold_in_every_decision(void)
{
    uint64_t seed;
    for (seed = 1u; seed <= 20u; seed++) {
        TagConfig c = cfg(seed);
        CHECK(tag_play(&da, &c, &ra) == TAG_OK);
        CHECK(ra.foreign_hand_choices == 0u);
        CHECK(ra.role_errors == 0u);
    }
    PASS("private_hands_and_roles_hold_in_every_decision");
}

static void test_the_chooser_of_every_decision_event_is_the_participant_of_its_turn(void)
{
    TagConfig c = cfg(6u);
    uint32_t i;
    uint32_t turn = 0u;
    CHECK(tag_play(&da, &c, &ra) == TAG_OK);
    for (i = 0u; i < da.core.journal.committed; i++) {
        const JournalEvent *e = &da.core.journal.events[i];
        if (e->kind == TAG_EV_TURN) {
            turn = e->value[0];
            CHECK(e->actor == tag_participant(turn) && e->value[1] == (turn - 1u) % 2u);
        } else if (e->kind == ACTION_EVENT_KIND && turn > 0u) {
            CHECK(e->actor == tag_participant(turn));
        }
    }
    PASS("the_chooser_of_every_decision_event_is_the_participant_of_its_turn");
}

static void test_the_ai_never_touches_the_duel_generator(void)
{
    TagConfig c = cfg(8u);
    TagConfig d = cfg(8u);
    uint32_t p;
    for (p = 0u; p < TAG_PLAYERS; p++) {
        d.ai_seed[p] = 1000u + p;
    }
    CHECK(tag_play(&da, &c, &ra) == TAG_OK && tag_play(&db, &d, &rb) == TAG_OK);
    CHECK(ra.rng_cursor == TAG_PLAYERS * (TAG_DECK_SIZE - 1u) && rb.rng_cursor == ra.rng_cursor);
    CHECK(rngrec_count(&da.core.journal) == ra.rng_cursor);
    PASS("the_ai_never_touches_the_duel_generator");
}

static void test_the_turn_limit_is_decided_by_team_life_points(void)
{
    TagConfig c = cfg(2u);
    c.max_turns = 4u;
    CHECK(tag_play(&da, &c, &ra) == TAG_OK);
    CHECK(ra.reason == TAG_REASON_TURN_LIMIT && ra.turns == 4u);
    CHECK((ra.winner == 0u && ra.team_lp[0] > ra.team_lp[1]) || (ra.winner == 1u && ra.team_lp[1] > ra.team_lp[0]) ||
          (ra.winner == 2u && ra.team_lp[0] == ra.team_lp[1]));
    PASS("the_turn_limit_is_decided_by_team_life_points");
}

static void test_no_card_is_in_two_places_and_all_eighty_exist(void)
{
    TagConfig c = cfg(9u);
    uint32_t total = 0u;
    uint32_t p;
    uint32_t k;
    CHECK(tag_play(&da, &c, &ra) == TAG_OK);
    for (p = 0u; p < TAG_PLAYERS; p++) {
        for (k = 0u; k < ZONE_KIND_COUNT; k++) {
            ZoneId z;
            z.player = (uint8_t)p;
            z.kind = (uint8_t)k;
            total += zones_count(&da.zones, z);
        }
    }
    CHECK(total == TAG_INSTANCES);
    PASS("no_card_is_in_two_places_and_all_eighty_exist");
}

static void test_bad_arguments_are_refused(void)
{
    TagConfig c = cfg(1u);
    CHECK(tag_play(NULL, &c, &ra) == TAG_INVALID_ARGUMENT);
    CHECK(tag_play(&da, NULL, &ra) == TAG_INVALID_ARGUMENT);
    CHECK(tag_play(&da, &c, NULL) == TAG_INVALID_ARGUMENT);
    c.max_turns = 0u;
    CHECK(tag_play(&da, &c, &ra) == TAG_INVALID_ARGUMENT);
    c.max_turns = TAG_MAX_TURNS_LIMIT + 1u;
    CHECK(tag_play(&da, &c, &ra) == TAG_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused");
}

int main(void)
{
    test_the_participant_alternates_inside_each_team();
    test_the_same_seed_replays_to_the_same_events_legal_actions_cursor_and_result();
    test_a_tag_duel_finishes_with_a_partner_rotation_and_a_team_result();
    test_the_rotation_event_names_the_new_and_the_previous_participant();
    test_private_hands_and_roles_hold_in_every_decision();
    test_the_chooser_of_every_decision_event_is_the_participant_of_its_turn();
    test_the_ai_never_touches_the_duel_generator();
    test_the_turn_limit_is_decided_by_team_life_points();
    test_no_card_is_in_two_places_and_all_eighty_exist();
    test_bad_arguments_are_refused();
    return 0;
}
