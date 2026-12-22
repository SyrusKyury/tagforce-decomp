#include "duel_teams.h"

#include <stddef.h>
#include <string.h>

static bool player_exists(const TeamLayout *layout, PlayerId player)
{
    return layout != NULL && player.value < layout->player_count;
}

static bool team_exists(const TeamLayout *layout, TeamId team)
{
    return layout != NULL && layout->player_count != 0u && team.value < TEAMS_COUNT;
}

TeamsStatus teams_layout_init(TeamLayout *layout, uint8_t player_count)
{
    if (layout == NULL || (player_count != 2u && player_count != 4u)) {
        return TEAMS_INVALID_ARGUMENT;
    }
    memset(layout, 0, sizeof *layout);
    layout->player_count = player_count;
    if (player_count == 2u) {
        layout->team_of_player[1] = 1u;
    } else {
        layout->team_of_player[1] = 1u;
        layout->team_of_player[2] = 0u;
        layout->team_of_player[3] = 1u;
    }
    return TEAMS_OK;
}

TeamsStatus teams_team_of(const TeamLayout *layout, PlayerId player, TeamId *out)
{
    if (layout == NULL || out == NULL) {
        return TEAMS_INVALID_ARGUMENT;
    }
    if (!player_exists(layout, player)) {
        return TEAMS_UNKNOWN_PLAYER;
    }
    out->value = layout->team_of_player[player.value];
    return TEAMS_OK;
}

bool teams_same_team(const TeamLayout *layout, PlayerId a, PlayerId b)
{
    if (!player_exists(layout, a) || !player_exists(layout, b)) {
        return false;
    }
    return layout->team_of_player[a.value] == layout->team_of_player[b.value];
}

TeamsStatus teams_opposing_team(const TeamLayout *layout, TeamId team, TeamId *out)
{
    if (layout == NULL || out == NULL) {
        return TEAMS_INVALID_ARGUMENT;
    }
    if (!team_exists(layout, team)) {
        return TEAMS_UNKNOWN_TEAM;
    }
    out->value = (uint8_t)(1u - team.value);
    return TEAMS_OK;
}

TeamsStatus teams_roles_validate(const TeamLayout *layout, const DecisionRoles *roles)
{
    if (layout == NULL || roles == NULL) {
        return TEAMS_INVALID_ARGUMENT;
    }
    if (!player_exists(layout, roles->chooser) || !player_exists(layout, roles->current_participant) ||
        !player_exists(layout, roles->controller)) {
        return TEAMS_UNKNOWN_PLAYER;
    }
    bool has_player = roles->affected_player.value != TEAMS_NONE;
    bool has_team = roles->affected_team.value != TEAMS_NONE;
    if (has_player && !player_exists(layout, roles->affected_player)) {
        return TEAMS_UNKNOWN_PLAYER;
    }
    if (has_team && !team_exists(layout, roles->affected_team)) {
        return TEAMS_UNKNOWN_TEAM;
    }
    if (has_player && has_team && layout->team_of_player[roles->affected_player.value] != roles->affected_team.value) {
        return TEAMS_INCONSISTENT;
    }
    return TEAMS_OK;
}
