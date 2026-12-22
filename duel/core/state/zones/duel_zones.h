/* Zones and the single-primary-location invariant.
 *
 * Every instance (W03-A) is either in exactly one zone or in none. It can never be in two zones at once and a zone
 * never holds the same instance twice. Moving is one operation that either completes or leaves everything as it was, so
 * a failed move cannot lose or duplicate a card (the legacy take-then-put drops a card when the put is refused, W01-C).
 *
 * Zones are per player. Slot zones (monster, spell/trap, field) have fixed positions that may be empty; pile zones
 * (deck, hand, graveyard, banished, extra) are ordered lists without gaps, where position 0 is the bottom.
 *
 * Threading: a table is owned by one duel and is not thread safe. No function allocates memory.
 */
#ifndef DUEL_ZONES_H
#define DUEL_ZONES_H

#include <stdbool.h>
#include <stdint.h>

#include "duel_ids.h"

#define ZONES_MAX_PLAYERS 4u
#define ZONES_PILE_CAPACITY 128u
#define ZONES_MAX_CAPACITY ZONES_PILE_CAPACITY

typedef enum ZoneKind {
    ZONE_DECK = 0,
    ZONE_HAND,
    ZONE_MONSTER,
    ZONE_SPELL_TRAP,
    ZONE_FIELD,
    ZONE_GRAVEYARD,
    ZONE_BANISHED,
    ZONE_EXTRA,
    ZONE_KIND_COUNT
} ZoneKind;

typedef struct ZoneId {
    uint8_t player;
    uint8_t kind;   /* a ZoneKind */
} ZoneId;

typedef enum ZonesStatus {
    ZONES_OK = 0,
    ZONES_INVALID_ARGUMENT,   /* null pointer, zero instance id or an unknown zone */
    ZONES_UNKNOWN_INSTANCE,   /* the instance id is above IDS_MAX_INSTANCES */
    ZONES_ALREADY_PLACED,     /* the instance is already in a zone: remove or move it instead */
    ZONES_NOT_PLACED,         /* the instance is in no zone */
    ZONES_POSITION_INVALID,   /* position outside the zone, or a slot that is occupied */
    ZONES_FULL                /* the zone has no room */
} ZonesStatus;

typedef struct ZoneTable {
    uint8_t player_count;                                              /* 2 or 4 */
    uint16_t count[ZONES_MAX_PLAYERS][ZONE_KIND_COUNT];                /* pile length; slot zones: occupied slots */
    uint32_t item[ZONES_MAX_PLAYERS][ZONE_KIND_COUNT][ZONES_MAX_CAPACITY]; /* instance ids, 0 = empty slot */
    ZoneId where[IDS_MAX_INSTANCES + 1u];                              /* index = instance id; valid when placed[] */
    bool placed[IDS_MAX_INSTANCES + 1u];
} ZoneTable;

/* Slot count of a slot zone, the pile capacity of a pile zone, 0 for an unknown kind. */
uint32_t zones_capacity(ZoneKind kind);

/* True for monster, spell/trap and field zones. */
bool zones_is_slot_zone(ZoneKind kind);

/* Empties the table for a duel with `player_count` players (2 or 4). */
ZonesStatus zones_init(ZoneTable *table, uint8_t player_count);

/* Places an unplaced instance. Piles: `position` 0..count inserts there, later items move up. Slots: `position` is the
 * slot and must be empty. On any non-OK status the table is unchanged. */
ZonesStatus zones_place(ZoneTable *table, InstanceId instance, ZoneId zone, uint32_t position);

/* Removes a placed instance from its zone; later pile items move down. On failure the table is unchanged. */
ZonesStatus zones_remove(ZoneTable *table, InstanceId instance);

/* Moves a placed instance to `zone` at `position` as one operation. If the destination refuses, the instance stays
 * exactly where it was, at the same position. On any non-OK status the table is unchanged. */
ZonesStatus zones_move(ZoneTable *table, InstanceId instance, ZoneId zone, uint32_t position);

/* Writes the zone of a placed instance. ZONES_NOT_PLACED if it is in none. */
ZonesStatus zones_locate(const ZoneTable *table, InstanceId instance, ZoneId *out);

/* Writes the instance at `position` of a zone. For a slot zone an empty slot yields ZONES_NOT_PLACED. */
ZonesStatus zones_at(const ZoneTable *table, ZoneId zone, uint32_t position, InstanceId *out);

/* Number of cards in a zone (occupied slots for a slot zone); 0 for an unknown zone. */
uint32_t zones_count(const ZoneTable *table, ZoneId zone);

/* Full audit of the invariant: every placed instance appears in exactly one slot of exactly the zone `where` names, every
 * occupied slot names a placed instance, counts match, piles have no gaps. Returns true when consistent. */
bool zones_invariant_holds(const ZoneTable *table);

#endif
