/* Players, teams and the roles one decision involves.
 *
 * A duel has two teams. A one-on-one duel has two players, a tag duel has four with two players per team. Five different
 * facts about a decision are kept in five fields and never in one "player" value: who chooses, which participant is
 * acting now, who controls the card, which player is affected and which team is affected. The legacy engine tests
 * "the view player" for all of them; here a partner can choose for a card that the other partner controls.
 *
 * Threading: all functions are pure on their arguments. No memory is allocated.
 */
#ifndef DUEL_TEAMS_H
#define DUEL_TEAMS_H

#include <stdbool.h>
#include <stdint.h>

#define TEAMS_MAX_PLAYERS 4u
#define TEAMS_COUNT 2u
#define TEAMS_NONE 0xFFu /* "no player" or "no team" in an optional role field */

typedef struct PlayerId { uint8_t value; } PlayerId;
typedef struct TeamId { uint8_t value; } TeamId;

typedef enum TeamsStatus {
    TEAMS_OK = 0,
    TEAMS_INVALID_ARGUMENT, /* null pointer or an unsupported player count */
    TEAMS_UNKNOWN_PLAYER,   /* a player id outside the layout */
    TEAMS_UNKNOWN_TEAM,     /* a team id outside the layout */
    TEAMS_INCONSISTENT      /* two roles contradict each other */
} TeamsStatus;

typedef struct TeamLayout {
    uint8_t player_count;                  /* 2 (one on one) or 4 (tag) */
    uint8_t team_of_player[TEAMS_MAX_PLAYERS];
} TeamLayout;

/* The five roles of one decision. `affected_player` and `affected_team` may be TEAMS_NONE for effects with no target
 * player or no target team; the other three are always required. */
typedef struct DecisionRoles {
    PlayerId chooser;              /* who makes the choice */
    PlayerId current_participant;  /* whose turn slot the decision happens in */
    PlayerId controller;           /* who controls the source of the effect */
    PlayerId affected_player;      /* who is affected, or TEAMS_NONE */
    TeamId affected_team;          /* which team is affected, or TEAMS_NONE */
} DecisionRoles;

/* One on one: players 0 and 1 are on teams 0 and 1. Tag: players 0 and 2 are team 0, players 1 and 3 are team 1
 * (the seat order of the legacy duel manager). `player_count` must be 2 or 4; on failure the layout is unchanged. */
TeamsStatus teams_layout_init(TeamLayout *layout, uint8_t player_count);

/* Writes the team of `player` to `out`. */
TeamsStatus teams_team_of(const TeamLayout *layout, PlayerId player, TeamId *out);

/* True when both players exist and are on the same team; false for an unknown player. */
bool teams_same_team(const TeamLayout *layout, PlayerId a, PlayerId b);

/* The team that is not `team`. */
TeamsStatus teams_opposing_team(const TeamLayout *layout, TeamId team, TeamId *out);

/* Checks that every role names an existing player or team and that `affected_player` lies in `affected_team` when
 * both are given. It does not require chooser, participant and controller to be equal. */
TeamsStatus teams_roles_validate(const TeamLayout *layout, const DecisionRoles *roles);

#endif
