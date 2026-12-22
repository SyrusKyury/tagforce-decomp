/* Deadlines of statuses, driven by game events only (never frames or wall time).
 *
 * A Schedule holds pending expiries, each tied to a status of the status model and to a boundary:
 *   SCHED_TURN_CLOSE         the closing of any turn;
 *   SCHED_PLAYER_TURN_CLOSE  the closing of a turn whose turn player is `player`;
 *   SCHED_PHASE_ENTRY        the entry into `phase` on a turn of `player`.
 * `remaining` closures/entries must happen before the status expires (Duration.turns(n)); with include_current = 0 the
 * closure of the creation turn does not count. Entering the End Phase removes nothing: only a TURN_CLOSE event does. A skipped
 * phase simply emits no PHASE_ENTER event, so a status waiting for that entry stays until an eligible entry. An extra turn is
 * just another turn id with its own close event.
 * time_fire handles one event: it snapshots the entries present at the start, so work added meanwhile cannot re-enter this
 * boundary, and it expires each due status exactly once. A status that is already expired (it left play, was cancelled) is
 * skipped and its entry dropped, counted as stale. A suspended status still ages and may expire (spec 6).
 * A second close event for a turn id already closed is ignored: no double aging.
 * Unknown U-W07C-1: precedence between several reasons for one removal is the open verification item of spec 6.1.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_TIME_H
#define DUEL_TIME_H

#include <stdint.h>

#include "../model/duel_status.h"

#define SCHED_MAX 128u

typedef enum SchedKind { SCHED_TURN_CLOSE = 1, SCHED_PLAYER_TURN_CLOSE, SCHED_PHASE_ENTRY } SchedKind;
typedef enum TimeEventKind { TIME_TURN_CLOSE = 1, TIME_PHASE_ENTER } TimeEventKind;

typedef struct SchedEntry {
    StatusId status;
    uint8_t kind;
    uint8_t player;             /* 0 or 1 */
    uint8_t phase;              /* phase number, entries of PHASE_ENTRY only */
    uint8_t live;
    uint32_t remaining;         /* >= 1 */
    uint32_t created_turn;
    uint8_t include_current;
} SchedEntry;

typedef struct Schedule {
    uint32_t count;
    SchedEntry entry[SCHED_MAX];
    uint32_t last_closed_turn;  /* 0 = none */
} Schedule;

typedef struct TimeEvent {
    TimeEventKind kind;
    uint32_t turn_id;           /* nonzero */
    uint8_t player;             /* turn player */
    uint8_t phase;              /* PHASE_ENTER only */
} TimeEvent;

typedef struct TimeResult {
    uint32_t expired;           /* statuses that reached their terminal transition on this event */
    uint32_t stale;             /* entries dropped because the status was already gone */
    uint8_t ignored_duplicate;  /* a second close of the same turn id */
} TimeResult;

typedef enum TimeStatus { TIME_OK = 0, TIME_INVALID_ARGUMENT, TIME_FULL } TimeStatus;

void sched_init(Schedule *s);

/* Adds a deadline; nothing changes on a non-OK status. `remaining` 1..1000. */
TimeStatus sched_add(Schedule *s, StatusId status, SchedKind kind, uint8_t player, uint8_t phase, uint32_t remaining,
                     uint32_t created_turn, int include_current);

/* Drops the deadline of `status` (e.g. it left play and its policy resets): the number of entries dropped. */
uint32_t sched_cancel(Schedule *s, StatusId status);

TimeStatus time_fire(Schedule *s, StatusStore *store, const TimeEvent *ev, TimeResult *out);

/* Drops what is over: expired statuses and deadlines that fired or were cancelled. The rest keeps its order and gets new,
 * smaller ids, in the store and in the schedule, so no caller may keep a StatusId across this call. */
TimeStatus time_compact(Schedule *s, StatusStore *store);

/* Entries still waiting. */
uint32_t sched_pending(const Schedule *s);

#endif
