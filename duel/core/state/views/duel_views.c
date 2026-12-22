#include "duel_views.h"

bool view_can_see(uint8_t viewer, uint8_t owner, ZoneKind kind)
{
    switch (kind) {
    case ZONE_MONSTER:
    case ZONE_SPELL_TRAP:
    case ZONE_FIELD:
    case ZONE_GRAVEYARD:
    case ZONE_BANISHED:
        return true;
    case ZONE_HAND:
    case ZONE_EXTRA:
        return viewer == owner;
    case ZONE_DECK:
    case ZONE_KIND_COUNT:
    default:
        return false;
    }
}

size_t view_entry_count(const ZoneTable *table)
{
    size_t n = 0u;
    if (table == NULL) {
        return 0u;
    }
    for (uint8_t p = 0u; p < table->player_count; p++) {
        for (uint8_t k = 0u; k < ZONE_KIND_COUNT; k++) {
            n += table->count[p][k];
        }
    }
    return n;
}

ViewStatus view_build(const ZoneTable *table, const TeamLayout *layout, uint8_t viewer, ViewEntry *out, size_t capacity,
                      size_t *required)
{
    if (table == NULL || layout == NULL || (out == NULL && capacity > 0u) || table->player_count != layout->player_count) {
        return VIEW_INVALID_ARGUMENT;
    }
    if (viewer != VIEW_PUBLIC && viewer >= layout->player_count) {
        return VIEW_UNKNOWN_VIEWER;
    }
    size_t need = view_entry_count(table);
    if (required != NULL) {
        *required = need;
    }
    if (need > capacity) {
        return VIEW_BUFFER_TOO_SMALL;
    }
    size_t at = 0u;
    for (uint8_t p = 0u; p < table->player_count; p++) {
        for (uint8_t k = 0u; k < ZONE_KIND_COUNT; k++) {
            bool slots = zones_is_slot_zone((ZoneKind)k);
            uint32_t span = slots ? zones_capacity((ZoneKind)k) : table->count[p][k];
            bool visible = view_can_see(viewer, p, (ZoneKind)k);
            for (uint32_t pos = 0u; pos < span; pos++) {
                uint32_t id = table->item[p][k][pos];
                if (id == 0u) {
                    continue;   /* an empty slot is not an entry */
                }
                out[at].instance = visible ? id : 0u;
                out[at].player = p;
                out[at].kind = k;
                out[at].position = (uint16_t)pos;
                at++;
            }
        }
    }
    return VIEW_OK;
}
