/* Ownership, control and possession of card instances: three separate facts.
 *
 *   owner       who the card belongs to by deck and registration. Never changes during a duel. A card that leaves the
 *               field, or is discarded, is sent to its owner's zones.
 *   controller  who may activate it and who its effects count as coming from. Changes by effects (taking control) and
 *               returns to the owner when the effect ends or the card leaves the field.
 *   holder      whose area currently holds the card (hand, field side, graveyard, deck of that player). A card controlled
 *               by an opponent still sits on the field side of its holder; the three can all differ.
 *
 * Keeping them apart removes a whole class of bugs where "my card" means three different things. Every query and
 * every change checks the player against the team layout.
 *
 * Instances are registered in id order (1, 2, 3, ...) so the table is dense and indexed directly by instance id; a
 * registration out of order is rejected, which keeps replays identical.
 *
 * Failure effects: a non-OK status never changes the table or the output. Threading: one duel, not thread safe.
 */
#ifndef DUEL_CONTROL_H
#define DUEL_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#include "../ids/duel_ids.h"
#include "../teams/duel_teams.h"

typedef enum ControlStatus {
    CONTROL_OK = 0,
    CONTROL_INVALID_ARGUMENT,   /* null pointer or a zero instance id */
    CONTROL_UNKNOWN_PLAYER,     /* a player outside the layout */
    CONTROL_UNKNOWN_INSTANCE,   /* never registered */
    CONTROL_OUT_OF_ORDER,       /* registration must use the next instance id */
    CONTROL_FULL                /* no room for another instance */
} ControlStatus;

typedef struct ControlEntry {
    PlayerId owner;
    PlayerId controller;
    PlayerId holder;
} ControlEntry;

typedef struct ControlTable {
    TeamLayout layout;
    uint32_t count;
    ControlEntry entry[IDS_MAX_INSTANCES];
} ControlTable;

/* Starts an empty table for a layout of 2 or 4 players. */
ControlStatus control_init(ControlTable *table, uint8_t player_count);

/* Registers instance number count+1 with all three facts equal to `owner`. */
ControlStatus control_register(ControlTable *table, InstanceId instance, PlayerId owner);

/* Reads the three facts. */
ControlStatus control_get(const ControlTable *table, InstanceId instance, ControlEntry *out);

/* A control effect: the controller changes; owner and holder do not. */
ControlStatus control_set_controller(ControlTable *table, InstanceId instance, PlayerId controller);

/* The card moves into another player's area; owner and controller do not change here. */
ControlStatus control_set_holder(ControlTable *table, InstanceId instance, PlayerId holder);

/* The card leaves the field or play: controller and holder go back to the owner. */
ControlStatus control_return_to_owner(ControlTable *table, InstanceId instance);

/* True when both players are on the same team (using the table's layout); false for unknown players. */
bool control_same_team(const ControlTable *table, PlayerId a, PlayerId b);

#endif
