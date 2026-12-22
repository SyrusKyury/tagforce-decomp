/* Card snapshots: printed data versus effective data, and last-known information (LKI), filtered by the viewer.
 *
 * A snapshot records where a card is and two sets of numbers: the PRINTED data (what the card definition says) and the
 * EFFECTIVE data (printed data after status effects, from the status layer). Both are given by the caller; this module only
 * keeps them apart and decides who may read them. A viewer who may not see the card gets the location only (counts and places
 * stay public, as in duel_views): instance, incarnation and both data sets are zero, so no hidden field leaks, and the
 * `visible` flag is 0. Who may see a card: the zone rule of duel_views (view_can_see) and, for a face-down card, only its owner.
 *
 * LKI: when a card leaves a zone the caller records its snapshot (lki_record). It is kept with the visibility it had when it
 * left: a card that left face-down is still hidden to the opponent afterwards, a face-up one stays readable. lki_get answers by
 * exact reference (instance and incarnation): a reference to another incarnation finds nothing, and it never returns the data
 * of the card's later life. The store holds LKI_MAX records; when full the oldest is replaced (documented, U-W03G-1: the
 * retention rule of the original game is not verified).
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_SNAPSHOTS_H
#define DUEL_SNAPSHOTS_H

#include <stdbool.h>
#include <stdint.h>

#include "../views/duel_views.h"

#define LKI_MAX 16u

typedef struct CardData {
    int32_t atk;
    int32_t def;
    uint8_t level;
    uint8_t attribute;
    uint16_t race;
} CardData;

typedef struct CardSnapshot {
    uint32_t instance;          /* 0 when hidden from the viewer */
    uint32_t incarnation;       /* 0 when hidden */
    uint8_t player;
    uint8_t kind;               /* a ZoneKind */
    uint16_t position;
    uint8_t visible;            /* 1 when identity and data are readable */
    uint8_t face_up;            /* meaningful only when visible */
    CardData printed;           /* zero when hidden */
    CardData effective;         /* zero when hidden */
} CardSnapshot;

typedef struct LkiRecord {
    uint8_t used;
    uint8_t face_up;
    uint8_t player;
    uint8_t kind;
    uint16_t position;
    uint32_t instance;
    uint32_t incarnation;
    CardData printed;
    CardData effective;
} LkiRecord;

typedef struct LkiStore {
    uint32_t next;              /* slot the next record goes to */
    LkiRecord rec[LKI_MAX];
} LkiStore;

typedef enum SnapStatus {
    SNAP_OK = 0,
    SNAP_INVALID_ARGUMENT,
    SNAP_UNKNOWN_VIEWER,
    SNAP_NOT_PLACED,        /* the card is in no zone (snap_take) */
    SNAP_NOT_FOUND          /* no LKI for that exact reference */
} SnapStatus;

/* True when `viewer` may read the identity and data of a card of `owner` in zone `kind`, face up or not. */
bool snap_can_read(uint8_t viewer, uint8_t owner, ZoneKind kind, bool face_up);

/* Snapshot of the card where it is now, as `viewer` may see it. */
SnapStatus snap_take(const ZoneTable *table, const TeamLayout *layout, uint8_t viewer, CardRef ref, bool face_up,
                     const CardData *printed, const CardData *effective, CardSnapshot *out);

void lki_init(LkiStore *store);

/* Records the card as it was in `zone` at `position` just before it left. */
SnapStatus lki_record(LkiStore *store, CardRef ref, ZoneId zone, uint32_t position, bool face_up, const CardData *printed,
                      const CardData *effective);

/* The newest record of exactly this reference, as `viewer` may read it. */
SnapStatus lki_get(const LkiStore *store, const TeamLayout *layout, uint8_t viewer, CardRef ref, CardSnapshot *out);

#endif
