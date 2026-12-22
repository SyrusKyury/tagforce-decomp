/* Status model: every change to a card is a contribution, never a saved old value.
 *
 * A StatusEntry records: id, source effect, beneficiary (a CardRef: card incarnation), kind, value, creation sequence, duration
 * anchor, reset policy, optional group and lifecycle state. Value is a plain integer here; the pure expressions of the spec are a
 * later layer (W07-B recomputation reads the entries and sums them).
 * Lifecycle (spec 6): Absent -> Active (apply); Active -> Suspended (suspend); Suspended -> Active (resume); Active or Suspended ->
 * Expired (expire). Expired is terminal: a second expire, a resume or a suspend of an expired status is refused, so each status
 * has exactly one terminal transition and cannot be resurrected.
 * A continuous contribution is keyed by (source effect, beneficiary instance and incarnation, modifier position): applying the
 * same key while the earlier one is not expired is refused (no duplicate on reevaluation). A new incarnation of the card is a
 * different beneficiary, so it does not inherit anything.
 * Duration anchor: 0 = no deadline (continuous); otherwise the tick at which the status naturally expires; this model stores it,
 * W07-C decides what a tick is.
 * Unknown U-W07A-1: the reset policy values are the engineering set below, not yet matched to TF1 evidence (W07-E).
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_STATUS_H
#define DUEL_STATUS_H

#include <stdint.h>

#include "../../state/ids/duel_ids.h"

#define STATUS_MAX 128u

typedef enum StatusKind { STATUS_ATK = 1, STATUS_DEF = 2, STATUS_LEVEL = 3 } StatusKind;
typedef enum StatusReset { STATUS_RESET_NEVER = 0, STATUS_RESET_ON_LEAVE, STATUS_RESET_ON_CONTROL_CHANGE, STATUS_RESET_ON_FACE_DOWN } StatusReset;
typedef enum StatusState { STATUS_ABSENT = 0, STATUS_ACTIVE, STATUS_SUSPENDED, STATUS_EXPIRED } StatusState;

typedef struct StatusId { uint32_t value; } StatusId;

typedef struct StatusSpec {
    uint32_t source_effect;     /* nonzero */
    CardRef beneficiary;
    StatusKind kind;
    int32_t value;
    uint32_t duration_anchor;   /* 0 = no deadline */
    StatusReset reset;
    uint32_t group;             /* 0 = none */
    uint8_t position;           /* modifier position within the source effect, part of the continuous key */
} StatusSpec;

typedef struct StatusEntry {
    StatusId id;
    StatusSpec spec;
    uint32_t created;           /* creation sequence */
    StatusState state;
} StatusEntry;

typedef struct StatusStore {
    uint32_t count;
    uint32_t next_sequence;
    StatusEntry entry[STATUS_MAX];
} StatusStore;

typedef enum StatusStatus {
    STATUS_OK = 0,
    STATUS_INVALID_ARGUMENT,
    STATUS_DUPLICATE,           /* same continuous key still alive */
    STATUS_FULL,
    STATUS_UNKNOWN,             /* no such status id */
    STATUS_BAD_TRANSITION       /* not allowed from the current state */
} StatusStatus;

void status_init(StatusStore *store);

/* Absent -> Active. Nothing changes on a non-OK status. `out_id` may be NULL. */
StatusStatus status_apply(StatusStore *store, const StatusSpec *spec, StatusId *out_id);
StatusStatus status_suspend(StatusStore *store, StatusId id);
StatusStatus status_resume(StatusStore *store, StatusId id);
StatusStatus status_expire(StatusStore *store, StatusId id);
StatusStatus status_get(const StatusStore *store, StatusId id, StatusEntry *out);

/* Number of statuses in `state`. */
uint32_t status_count_in(const StatusStore *store, StatusState state);

#endif
