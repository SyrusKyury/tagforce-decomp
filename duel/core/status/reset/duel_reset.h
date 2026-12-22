/* Reset policies: what a status does when its card changes control, turns face down or leaves play.
 *
 * Each status carries a StatusReset policy (duel_status.h). A card event resets (expires, and cancels its pending deadline) the
 * non-expired statuses of THAT card incarnation whose policy covers the event:
 *   RESET_NEVER                  no event touches it;
 *   RESET_ON_LEAVE               leaving play only;
 *   RESET_ON_CONTROL_CHANGE      a control change, and leaving play;
 *   RESET_ON_FACE_DOWN           turning face down, and leaving play.
 * Statuses of other cards, other incarnations (a later copy in the same slot) and other policies are untouched. Every status the
 * event looked at is reported as a fact with its prior state, so the "retain prior-state facts" requirement of T04 is kept
 * without the engine saving any old value: facts are history, not something to restore from.
 * Unknown U-W07E-1: which policy each TF1 effect really uses is not matched to captures; these three events and the policy
 * coverage above are the engineering set.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_RESET_H
#define DUEL_RESET_H

#include <stdint.h>

#include "../model/duel_status.h"
#include "../time/duel_time.h"

#define RESET_FACTS_MAX 64u

typedef enum CardEvent { CARD_LEFT_PLAY = 1, CARD_CONTROL_CHANGED, CARD_TURNED_FACE_DOWN } CardEvent;

typedef struct ResetFact {
    StatusId status;
    uint8_t event;              /* a CardEvent */
    uint8_t prior_state;        /* a StatusState before the event */
    uint8_t reset;              /* 1 when the status was expired by this event */
} ResetFact;

typedef struct ResetReport {
    uint32_t count;
    ResetFact fact[RESET_FACTS_MAX];
    uint32_t reset_count;
} ResetReport;

typedef enum ResetStatus { RESET_OK = 0, RESET_INVALID_ARGUMENT } ResetStatus;

/* `sched` may be NULL (no deadlines to cancel). `out` is zeroed first. */
ResetStatus status_card_event(StatusStore *store, Schedule *sched, CardRef card, CardEvent event, ResetReport *out);

#endif
