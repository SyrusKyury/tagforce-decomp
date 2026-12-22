/* Immutable views of the zones, filtered by who is looking.
 *
 * A view is a copy: a list of entries, one per card in every zone, in a fixed order (player, zone kind, position). Building
 * it never changes the zone table. A card the viewer may not see keeps its place in the list (so counts, and the fact that a
 * card is there, stay public) but its `instance` is 0: no identity, so a shuffle of a hidden zone cannot be followed by
 * comparing views (spec scenario S7: the view of a hidden zone is the same before and after a shuffle).
 *
 * Who sees what (a viewer is a seated player, or VIEW_PUBLIC for a spectator):
 *   monster, spell/trap, field, graveyard, banished   everybody. Face-down cards are not modelled by the zone table; until
 *                                                     they are, a set card would be shown, so the rules layer must not place
 *                                                     a face-down card into these zones without a masking flag (unknown, U-W03H-1).
 *   hand, extra   only the owner. A tag partner does not see the other partner's hand: hands are private (scenario T19).
 *   deck          nobody, not even the owner: the order is unknown to players.
 *
 * Short buffers: the required entry count is always reported and nothing is written when the buffer is too small.
 * Threading: pure functions on their arguments; no allocation.
 */
#ifndef DUEL_VIEWS_H
#define DUEL_VIEWS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../zones/duel_zones.h"
#include "../teams/duel_teams.h"

#define VIEW_PUBLIC TEAMS_NONE      /* the viewer value of a spectator */

typedef struct ViewEntry {
    uint32_t instance;      /* 0 when the viewer may not see this card */
    uint8_t player;
    uint8_t kind;           /* a ZoneKind */
    uint16_t position;
} ViewEntry;

typedef enum ViewStatus {
    VIEW_OK = 0,
    VIEW_INVALID_ARGUMENT,  /* null pointer, or the table and layout disagree on the player count */
    VIEW_UNKNOWN_VIEWER,    /* a viewer that is neither a seated player nor VIEW_PUBLIC */
    VIEW_BUFFER_TOO_SMALL   /* `*required` says how many entries are needed; nothing was written */
} ViewStatus;

/* True when `viewer` may see the identity of cards in zone `kind` of player `owner`. */
bool view_can_see(uint8_t viewer, uint8_t owner, ZoneKind kind);

/* Number of entries a view of `table` has (every placed card, hidden ones included). */
size_t view_entry_count(const ZoneTable *table);

/* Writes the view of `viewer` into out[0..capacity). `*required` (may be NULL) always receives the entry count when the
 * arguments are valid. */
ViewStatus view_build(const ZoneTable *table, const TeamLayout *layout, uint8_t viewer, ViewEntry *out, size_t capacity,
                      size_t *required);

#endif
