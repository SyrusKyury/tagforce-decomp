#include "duel_control.h"

#include <stddef.h>

static bool player_ok(const ControlTable *table, PlayerId p)
{
    return p.value < table->layout.player_count;
}

/* Index of a registered instance, or a status. */
static ControlStatus slot_of(const ControlTable *table, InstanceId instance, uint32_t *slot)
{
    if (instance.value == 0u) {
        return CONTROL_INVALID_ARGUMENT;
    }
    if (instance.value > table->count) {
        return CONTROL_UNKNOWN_INSTANCE;
    }
    *slot = instance.value - 1u;
    return CONTROL_OK;
}

ControlStatus control_init(ControlTable *table, uint8_t player_count)
{
    if (table == NULL) {
        return CONTROL_INVALID_ARGUMENT;
    }
    TeamLayout layout;
    if (teams_layout_init(&layout, player_count) != TEAMS_OK) {
        return CONTROL_INVALID_ARGUMENT;
    }
    table->layout = layout;
    table->count = 0u;
    return CONTROL_OK;
}

ControlStatus control_register(ControlTable *table, InstanceId instance, PlayerId owner)
{
    if (table == NULL || instance.value == 0u) {
        return CONTROL_INVALID_ARGUMENT;
    }
    if (!player_ok(table, owner)) {
        return CONTROL_UNKNOWN_PLAYER;
    }
    if (table->count >= IDS_MAX_INSTANCES) {
        return CONTROL_FULL;
    }
    if (instance.value != table->count + 1u) {
        return CONTROL_OUT_OF_ORDER;
    }
    table->entry[table->count].owner = owner;
    table->entry[table->count].controller = owner;
    table->entry[table->count].holder = owner;
    table->count += 1u;
    return CONTROL_OK;
}

ControlStatus control_get(const ControlTable *table, InstanceId instance, ControlEntry *out)
{
    uint32_t slot = 0u;
    if (table == NULL || out == NULL) {
        return CONTROL_INVALID_ARGUMENT;
    }
    ControlStatus s = slot_of(table, instance, &slot);
    if (s != CONTROL_OK) {
        return s;
    }
    *out = table->entry[slot];
    return CONTROL_OK;
}

ControlStatus control_set_controller(ControlTable *table, InstanceId instance, PlayerId controller)
{
    uint32_t slot = 0u;
    if (table == NULL) {
        return CONTROL_INVALID_ARGUMENT;
    }
    ControlStatus s = slot_of(table, instance, &slot);
    if (s != CONTROL_OK) {
        return s;
    }
    if (!player_ok(table, controller)) {
        return CONTROL_UNKNOWN_PLAYER;
    }
    table->entry[slot].controller = controller;
    return CONTROL_OK;
}

ControlStatus control_set_holder(ControlTable *table, InstanceId instance, PlayerId holder)
{
    uint32_t slot = 0u;
    if (table == NULL) {
        return CONTROL_INVALID_ARGUMENT;
    }
    ControlStatus s = slot_of(table, instance, &slot);
    if (s != CONTROL_OK) {
        return s;
    }
    if (!player_ok(table, holder)) {
        return CONTROL_UNKNOWN_PLAYER;
    }
    table->entry[slot].holder = holder;
    return CONTROL_OK;
}

ControlStatus control_return_to_owner(ControlTable *table, InstanceId instance)
{
    uint32_t slot = 0u;
    if (table == NULL) {
        return CONTROL_INVALID_ARGUMENT;
    }
    ControlStatus s = slot_of(table, instance, &slot);
    if (s != CONTROL_OK) {
        return s;
    }
    table->entry[slot].controller = table->entry[slot].owner;
    table->entry[slot].holder = table->entry[slot].owner;
    return CONTROL_OK;
}

bool control_same_team(const ControlTable *table, PlayerId a, PlayerId b)
{
    if (table == NULL || !player_ok(table, a) || !player_ok(table, b)) {
        return false;
    }
    return teams_same_team(&table->layout, a, b);
}
