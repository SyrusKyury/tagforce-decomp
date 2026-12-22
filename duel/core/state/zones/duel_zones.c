#include "duel_zones.h"

#include <stddef.h>
#include <string.h>

static bool zone_valid(const ZoneTable *table, ZoneId zone)
{
    return table != NULL && table->player_count != 0u && zone.player < table->player_count && zone.kind < ZONE_KIND_COUNT;
}

static bool instance_in_range(InstanceId instance)
{
    return instance.value >= 1u && instance.value <= IDS_MAX_INSTANCES;
}

uint32_t zones_capacity(ZoneKind kind)
{
    switch (kind) {
    case ZONE_MONSTER:
    case ZONE_SPELL_TRAP:
        return 5u;
    case ZONE_FIELD:
        return 1u;
    case ZONE_DECK:
    case ZONE_HAND:
    case ZONE_GRAVEYARD:
    case ZONE_BANISHED:
    case ZONE_EXTRA:
        return ZONES_PILE_CAPACITY;
    case ZONE_KIND_COUNT:
    default:
        return 0u;
    }
}

bool zones_is_slot_zone(ZoneKind kind)
{
    return kind == ZONE_MONSTER || kind == ZONE_SPELL_TRAP || kind == ZONE_FIELD;
}

ZonesStatus zones_init(ZoneTable *table, uint8_t player_count)
{
    if (table == NULL || (player_count != 2u && player_count != 4u)) {
        return ZONES_INVALID_ARGUMENT;
    }
    memset(table, 0, sizeof *table);
    table->player_count = player_count;
    return ZONES_OK;
}

/* Checks everything a placement needs without touching the table, so a refusal changes nothing. */
static ZonesStatus check_destination(const ZoneTable *table, ZoneId zone, uint32_t position)
{
    if (!zone_valid(table, zone)) {
        return ZONES_INVALID_ARGUMENT;
    }
    ZoneKind kind = (ZoneKind)zone.kind;
    if (zones_is_slot_zone(kind)) {
        if (position >= zones_capacity(kind) || table->item[zone.player][zone.kind][position] != 0u) {
            return ZONES_POSITION_INVALID;
        }
        return ZONES_OK;
    }
    uint32_t n = table->count[zone.player][zone.kind];
    if (n >= zones_capacity(kind)) {
        return ZONES_FULL;
    }
    return position > n ? ZONES_POSITION_INVALID : ZONES_OK;
}

/* Writes a placement that check_destination already accepted. */
static void write_placement(ZoneTable *table, InstanceId instance, ZoneId zone, uint32_t position)
{
    uint32_t *items = table->item[zone.player][zone.kind];
    if (zones_is_slot_zone((ZoneKind)zone.kind)) {
        items[position] = instance.value;
    } else {
        uint32_t n = table->count[zone.player][zone.kind];
        for (uint32_t i = n; i > position; i--) {
            items[i] = items[i - 1u];
        }
        items[position] = instance.value;
    }
    table->count[zone.player][zone.kind] = (uint16_t)(table->count[zone.player][zone.kind] + 1u);
    table->where[instance.value] = zone;
    table->placed[instance.value] = true;
}

/* Index of an instance inside the zone that holds it. The table must be consistent, so the search always succeeds. */
static uint32_t index_in_zone(const ZoneTable *table, InstanceId instance)
{
    ZoneId zone = table->where[instance.value];
    const uint32_t *items = table->item[zone.player][zone.kind];
    uint32_t limit = zones_is_slot_zone((ZoneKind)zone.kind) ? zones_capacity((ZoneKind)zone.kind) : table->count[zone.player][zone.kind];
    for (uint32_t i = 0; i < limit; i++) {
        if (items[i] == instance.value) {
            return i;
        }
    }
    return limit;
}

static void erase_placement(ZoneTable *table, InstanceId instance)
{
    ZoneId zone = table->where[instance.value];
    uint32_t *items = table->item[zone.player][zone.kind];
    uint32_t at = index_in_zone(table, instance);
    if (zones_is_slot_zone((ZoneKind)zone.kind)) {
        items[at] = 0u;
    } else {
        uint32_t n = table->count[zone.player][zone.kind];
        for (uint32_t i = at; i + 1u < n; i++) {
            items[i] = items[i + 1u];
        }
        items[n - 1u] = 0u;
    }
    table->count[zone.player][zone.kind] = (uint16_t)(table->count[zone.player][zone.kind] - 1u);
    table->placed[instance.value] = false;
    memset(&table->where[instance.value], 0, sizeof table->where[instance.value]);
}

ZonesStatus zones_place(ZoneTable *table, InstanceId instance, ZoneId zone, uint32_t position)
{
    if (table == NULL || instance.value == 0u) {
        return ZONES_INVALID_ARGUMENT;
    }
    if (!instance_in_range(instance)) {
        return ZONES_UNKNOWN_INSTANCE;
    }
    if (table->placed[instance.value]) {
        return ZONES_ALREADY_PLACED;
    }
    ZonesStatus status = check_destination(table, zone, position);
    if (status != ZONES_OK) {
        return status;
    }
    write_placement(table, instance, zone, position);
    return ZONES_OK;
}

ZonesStatus zones_remove(ZoneTable *table, InstanceId instance)
{
    if (table == NULL || instance.value == 0u) {
        return ZONES_INVALID_ARGUMENT;
    }
    if (!instance_in_range(instance)) {
        return ZONES_UNKNOWN_INSTANCE;
    }
    if (!table->placed[instance.value]) {
        return ZONES_NOT_PLACED;
    }
    erase_placement(table, instance);
    return ZONES_OK;
}

ZonesStatus zones_move(ZoneTable *table, InstanceId instance, ZoneId zone, uint32_t position)
{
    if (table == NULL || instance.value == 0u) {
        return ZONES_INVALID_ARGUMENT;
    }
    if (!instance_in_range(instance)) {
        return ZONES_UNKNOWN_INSTANCE;
    }
    if (!table->placed[instance.value]) {
        return ZONES_NOT_PLACED;
    }
    ZoneId from = table->where[instance.value];
    uint32_t from_position = index_in_zone(table, instance);
    /* Take the card out first so that a move inside one pile or into its own slot is judged on the table without it. */
    erase_placement(table, instance);
    ZonesStatus status = check_destination(table, zone, position);
    if (status != ZONES_OK) {
        write_placement(table, instance, from, from_position);   /* put it back exactly where it was */
        return status;
    }
    write_placement(table, instance, zone, position);
    return ZONES_OK;
}

ZonesStatus zones_locate(const ZoneTable *table, InstanceId instance, ZoneId *out)
{
    if (table == NULL || out == NULL || instance.value == 0u) {
        return ZONES_INVALID_ARGUMENT;
    }
    if (!instance_in_range(instance)) {
        return ZONES_UNKNOWN_INSTANCE;
    }
    if (!table->placed[instance.value]) {
        return ZONES_NOT_PLACED;
    }
    *out = table->where[instance.value];
    return ZONES_OK;
}

ZonesStatus zones_at(const ZoneTable *table, ZoneId zone, uint32_t position, InstanceId *out)
{
    if (out == NULL || !zone_valid(table, zone)) {
        return ZONES_INVALID_ARGUMENT;
    }
    ZoneKind kind = (ZoneKind)zone.kind;
    uint32_t limit = zones_is_slot_zone(kind) ? zones_capacity(kind) : table->count[zone.player][zone.kind];
    if (position >= limit) {
        return ZONES_POSITION_INVALID;
    }
    uint32_t v = table->item[zone.player][zone.kind][position];
    if (v == 0u) {
        return ZONES_NOT_PLACED;
    }
    out->value = v;
    return ZONES_OK;
}

uint32_t zones_count(const ZoneTable *table, ZoneId zone)
{
    return zone_valid(table, zone) ? table->count[zone.player][zone.kind] : 0u;
}

bool zones_invariant_holds(const ZoneTable *table)
{
    if (table == NULL || (table->player_count != 2u && table->player_count != 4u)) {
        return false;
    }
    uint32_t seen[IDS_MAX_INSTANCES + 1u];
    memset(seen, 0, sizeof seen);
    for (uint8_t p = 0; p < table->player_count; p++) {
        for (uint8_t k = 0; k < ZONE_KIND_COUNT; k++) {
            ZoneKind kind = (ZoneKind)k;
            bool slots = zones_is_slot_zone(kind);
            uint32_t limit = slots ? zones_capacity(kind) : table->count[p][k];
            uint32_t occupied = 0u;
            for (uint32_t i = 0; i < ZONES_MAX_CAPACITY; i++) {
                uint32_t v = table->item[p][k][i];
                if (i >= limit) {
                    if (v != 0u) {
                        return false;           /* something beyond the used part */
                    }
                    continue;
                }
                if (v == 0u) {
                    if (!slots) {
                        return false;           /* a gap inside a pile */
                    }
                    continue;
                }
                if (v > IDS_MAX_INSTANCES || seen[v] != 0u || !table->placed[v]) {
                    return false;               /* unknown, duplicated or not marked placed */
                }
                if (table->where[v].player != p || table->where[v].kind != k) {
                    return false;               /* the record disagrees with the zone that holds it */
                }
                seen[v] = 1u;
                occupied++;
            }
            if (occupied != table->count[p][k]) {
                return false;
            }
        }
    }
    for (uint32_t v = 1u; v <= IDS_MAX_INSTANCES; v++) {
        if (table->placed[v] != (seen[v] != 0u)) {
            return false;                       /* marked placed but in no zone */
        }
    }
    return true;
}
