#include <stdio.h>
#include <stdlib.h>

#include "duel_teams.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static PlayerId p(uint8_t v)
{
    PlayerId x = {v};
    return x;
}

static TeamId t(uint8_t v)
{
    TeamId x = {v};
    return x;
}

static DecisionRoles roles(uint8_t chooser, uint8_t participant, uint8_t controller, uint8_t aff_p, uint8_t aff_t)
{
    DecisionRoles r = {p(chooser), p(participant), p(controller), p(aff_p), t(aff_t)};
    return r;
}

static void test_layout_init(void)
{
    TeamLayout one = {9, {9, 9, 9, 9}}, bad = {9, {9, 9, 9, 9}}, solo, tag;
    CHECK(teams_layout_init(&solo, 2) == TEAMS_OK && solo.player_count == 2);
    CHECK(solo.team_of_player[0] == 0 && solo.team_of_player[1] == 1);
    CHECK(teams_layout_init(&tag, 4) == TEAMS_OK && tag.player_count == 4);
    CHECK(tag.team_of_player[0] == 0 && tag.team_of_player[2] == 0 && tag.team_of_player[1] == 1 && tag.team_of_player[3] == 1);
    for (uint8_t n = 0; n < 8; n++) {
        if (n != 2 && n != 4) {
            CHECK(teams_layout_init(&bad, n) == TEAMS_INVALID_ARGUMENT && bad.player_count == 9);
        }
    }
    CHECK(teams_layout_init(NULL, 2) == TEAMS_INVALID_ARGUMENT);
    (void)one;
    PASS("layouts_for_one_on_one_and_tag");
}

static void test_team_of(void)
{
    TeamLayout tag;
    TeamId out = t(7);
    teams_layout_init(&tag, 4);
    CHECK(teams_team_of(&tag, p(2), &out) == TEAMS_OK && out.value == 0);
    CHECK(teams_team_of(&tag, p(3), &out) == TEAMS_OK && out.value == 1);
    out = t(7);
    CHECK(teams_team_of(&tag, p(4), &out) == TEAMS_UNKNOWN_PLAYER && out.value == 7);
    CHECK(teams_team_of(&tag, p(TEAMS_NONE), &out) == TEAMS_UNKNOWN_PLAYER);
    CHECK(teams_team_of(NULL, p(0), &out) == TEAMS_INVALID_ARGUMENT);
    CHECK(teams_team_of(&tag, p(0), NULL) == TEAMS_INVALID_ARGUMENT);
    PASS("team_of_known_and_unknown_players");
}

static void test_same_team(void)
{
    TeamLayout tag, solo;
    teams_layout_init(&tag, 4);
    teams_layout_init(&solo, 2);
    CHECK(teams_same_team(&tag, p(0), p(2)));
    CHECK(teams_same_team(&tag, p(1), p(3)));
    CHECK(!teams_same_team(&tag, p(0), p(1)));
    CHECK(!teams_same_team(&solo, p(0), p(1)));
    CHECK(teams_same_team(&solo, p(1), p(1)));
    CHECK(!teams_same_team(&solo, p(2), p(2)));
    CHECK(!teams_same_team(NULL, p(0), p(0)));
    PASS("same_team_partners_only");
}

static void test_opposing_team(void)
{
    TeamLayout solo;
    TeamId out = t(7);
    teams_layout_init(&solo, 2);
    CHECK(teams_opposing_team(&solo, t(0), &out) == TEAMS_OK && out.value == 1);
    CHECK(teams_opposing_team(&solo, t(1), &out) == TEAMS_OK && out.value == 0);
    out = t(7);
    CHECK(teams_opposing_team(&solo, t(2), &out) == TEAMS_UNKNOWN_TEAM && out.value == 7);
    CHECK(teams_opposing_team(&solo, t(TEAMS_NONE), &out) == TEAMS_UNKNOWN_TEAM);
    CHECK(teams_opposing_team(NULL, t(0), &out) == TEAMS_INVALID_ARGUMENT);
    CHECK(teams_opposing_team(&solo, t(0), NULL) == TEAMS_INVALID_ARGUMENT);
    PASS("opposing_team_swaps_and_rejects_unknown");
}

static void test_roles_may_differ(void)
{
    /* A partner chooses (player 2) for a card the other partner controls (player 0) in player 1's turn slot. */
    TeamLayout tag;
    teams_layout_init(&tag, 4);
    DecisionRoles r = roles(2, 1, 0, 3, 1);
    CHECK(teams_roles_validate(&tag, &r) == TEAMS_OK);
    CHECK(r.chooser.value != r.controller.value && r.current_participant.value != r.chooser.value);
    PASS("chooser_participant_controller_are_independent");
}

static void test_optional_roles(void)
{
    TeamLayout solo;
    teams_layout_init(&solo, 2);
    DecisionRoles none = roles(0, 0, 0, TEAMS_NONE, TEAMS_NONE);
    DecisionRoles only_team = roles(0, 0, 0, TEAMS_NONE, 1);
    DecisionRoles only_player = roles(0, 0, 0, 1, TEAMS_NONE);
    CHECK(teams_roles_validate(&solo, &none) == TEAMS_OK);
    CHECK(teams_roles_validate(&solo, &only_team) == TEAMS_OK);
    CHECK(teams_roles_validate(&solo, &only_player) == TEAMS_OK);
    PASS("affected_roles_are_optional");
}

static void test_roles_rejected(void)
{
    TeamLayout tag;
    teams_layout_init(&tag, 4);
    DecisionRoles bad_chooser = roles(4, 0, 0, TEAMS_NONE, TEAMS_NONE);
    DecisionRoles bad_participant = roles(0, TEAMS_NONE, 0, TEAMS_NONE, TEAMS_NONE);
    DecisionRoles bad_controller = roles(0, 0, 9, TEAMS_NONE, TEAMS_NONE);
    DecisionRoles bad_affected = roles(0, 0, 0, 4, TEAMS_NONE);
    DecisionRoles bad_team = roles(0, 0, 0, TEAMS_NONE, 2);
    DecisionRoles mismatch = roles(0, 0, 0, 1, 0);
    CHECK(teams_roles_validate(&tag, &bad_chooser) == TEAMS_UNKNOWN_PLAYER);
    CHECK(teams_roles_validate(&tag, &bad_participant) == TEAMS_UNKNOWN_PLAYER);
    CHECK(teams_roles_validate(&tag, &bad_controller) == TEAMS_UNKNOWN_PLAYER);
    CHECK(teams_roles_validate(&tag, &bad_affected) == TEAMS_UNKNOWN_PLAYER);
    CHECK(teams_roles_validate(&tag, &bad_team) == TEAMS_UNKNOWN_TEAM);
    CHECK(teams_roles_validate(&tag, &mismatch) == TEAMS_INCONSISTENT);
    CHECK(teams_roles_validate(NULL, &mismatch) == TEAMS_INVALID_ARGUMENT);
    CHECK(teams_roles_validate(&tag, NULL) == TEAMS_INVALID_ARGUMENT);
    PASS("roles_naming_nobody_or_contradicting_are_rejected");
}

static void test_uninitialised_layout_has_no_teams(void)
{
    TeamLayout empty = {0, {0, 0, 0, 0}};
    TeamId out;
    CHECK(teams_opposing_team(&empty, t(0), &out) == TEAMS_UNKNOWN_TEAM);
    CHECK(!teams_same_team(&empty, p(0), p(0)));
    PASS("empty_layout_knows_no_player_or_team");
}

int main(void)
{
    test_layout_init();
    test_team_of();
    test_same_team();
    test_opposing_team();
    test_roles_may_differ();
    test_optional_roles();
    test_roles_rejected();
    test_uninitialised_layout_has_no_teams();
    return 0;
}
