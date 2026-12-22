/* The Sky Dragon aura, end to end through the status layer (spec 7.2, PRODUCT.md worked acceptance example).
 *
 * "Gains 300 ATK for each Dragon in your Graveyard." The aura is a continuous contribution of the Sky Dragon card:
 * sky_reevaluate counts the qualifying Dragons in the OWNER's graveyard (a card qualifies when the race table says its definition
 * is a Dragon; the Sky Dragon itself counts only if it is in the graveyard, which it is not while on the field), then keeps the
 * status store in step: no contribution when the count is 0, one contribution of 300 * count otherwise. Reevaluating with an
 * unchanged count changes nothing (same status id: repeated reads return the same value and never duplicate). A changed count
 * expires the old contribution and applies the new one; sky_remove expires the current one exactly once.
 * ATK is then read with status_effective(base 1800), so the numbers are 1800, 2100, 2400 for 0, 1, 2 Dragons.
 * The race table maps definition ids to a race; card data integration (content catalog) is not part of this slice.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef SKY_SLICE_H
#define SKY_SLICE_H

#include <stdint.h>

#include "../recompute/duel_recompute.h"
#include "../../state/zones/duel_zones.h"

#define SKY_BASE_ATK 1800
#define SKY_BONUS_PER_DRAGON 300
#define SKY_SOURCE_EFFECT 1u
#define RACE_TABLE_MAX 32u

typedef enum Race { RACE_OTHER = 0, RACE_DRAGON = 1 } Race;

typedef struct RaceEntry {
    uint32_t definition;
    uint8_t race;               /* a Race */
} RaceEntry;

typedef struct RaceTable {
    uint32_t count;
    RaceEntry entry[RACE_TABLE_MAX];
} RaceTable;

typedef struct SkyAura {
    CardRef dragon;             /* the Sky Dragon incarnation */
    uint8_t owner;              /* whose graveyard counts */
    StatusId current;           /* 0 when no contribution exists */
    uint32_t counted;           /* Dragons behind the current contribution */
} SkyAura;

typedef enum SkyStatus { SKY_OK = 0, SKY_INVALID_ARGUMENT, SKY_STATUS_ERROR } SkyStatus;

void race_table_init(RaceTable *t);
SkyStatus race_table_set(RaceTable *t, uint32_t definition, Race race);

void sky_init(SkyAura *aura, CardRef dragon, uint8_t owner);

/* Brings the status store in line with the owner's graveyard. `changed` (may be NULL) is 1 when the contribution was replaced. */
SkyStatus sky_reevaluate(SkyAura *aura, StatusStore *store, const IdsRegistry *ids, const ZoneTable *zones, const RaceTable *races, int *changed);

/* Reads the current ATK from the status store. */
SkyStatus sky_atk(const SkyAura *aura, const StatusStore *store, int32_t *atk);

/* The aura is removed (the card left, or its effect was negated away): expires the contribution once. */
SkyStatus sky_remove(SkyAura *aura, StatusStore *store);

#endif
