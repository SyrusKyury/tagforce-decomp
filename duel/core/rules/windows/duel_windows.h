/* Trigger windows after events.
 *
 * A GameEvent records what happened (kind), why (a cause SET: one event can carry several causes, e.g. DISCARD and COST), the
 * instance, who initiated it and its simultaneity group (events with the same group happened at the same time).
 * A TriggerDef says which events its effect waits for: the kind, the causes that must ALL be present (`cause_all`) and the
 * causes that must NOT be present (`cause_none`). So "when discarded by an effect" and "when a card is discarded as a cost" are
 * different triggers over the same kind, and a discard by effect never fires the cost one.
 * trig_event queues, for one event, every matching trigger once, in definition order. The queue keeps the arrival sequence and the
 * group. trig_open_window hands out everything queued so far, in arrival order, and EMPTIES the queue: work created after the
 * window opened waits for the next window and cannot re-enter this one. Ordering choices between simultaneous triggers (per
 * side) are not made here (W09-E): this part only produces the eligible set with its groups, deterministically.
 * Unknown U-W09D-1: which windows TF1 really opens after each event kind is not verified; here the caller decides when a window
 * opens.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_WINDOWS_H
#define DUEL_WINDOWS_H

#include <stdint.h>

#define CAUSE_COST 1u
#define CAUSE_EFFECT 2u
#define CAUSE_BATTLE 4u
#define CAUSE_RULE 8u
#define CAUSE_DISCARD 16u
/* how a summoned monster arrived */
#define CAUSE_NORMAL_SUMMON 32u
#define CAUSE_FLIP_SUMMON 64u
#define CAUSE_SPECIAL_SUMMON 128u
#define CAUSE_ALL 255u

#define TRIG_MAX_DEFS 32u
#define TRIG_MAX_PENDING 64u

typedef enum EventKind { EV_DISCARDED = 1, EV_SENT_TO_GRAVEYARD, EV_SUMMONED, EV_DESTROYED,
                         EV_FLIPPED, EV_ATTACK_DECLARED, EV_PHASE_STARTED } EventKind;
#define EV_KIND_LAST EV_PHASE_STARTED       /* EV_PHASE_STARTED is about no card: its instance is 0 */

typedef struct GameEvent {
    uint32_t id;                /* nonzero */
    EventKind kind;
    uint32_t causes;            /* CAUSE_* set, nonzero */
    uint32_t instance;
    uint8_t player;             /* initiating player */
    uint32_t group;             /* simultaneity group, nonzero */
} GameEvent;

typedef struct TriggerDef {
    uint32_t key;               /* nonzero effect key */
    uint8_t controller;
    EventKind kind;
    uint32_t cause_all;         /* every one of these must be among the event's causes */
    uint32_t cause_none;        /* none of these may be among them */
    uint8_t mandatory;
} TriggerDef;

typedef struct PendingTrigger {
    uint32_t seq;               /* arrival order, starting at 1 */
    uint32_t key;
    uint8_t controller;
    uint8_t mandatory;
    uint32_t event_id;
    uint32_t group;
} PendingTrigger;

typedef struct TriggerTable {
    uint32_t def_count;
    TriggerDef def[TRIG_MAX_DEFS];
    uint32_t pending_count;
    PendingTrigger pending[TRIG_MAX_PENDING];
    uint32_t next_seq;
} TriggerTable;

typedef enum TrigStatus { TRIG_OK = 0, TRIG_INVALID_ARGUMENT, TRIG_DUPLICATE, TRIG_FULL } TrigStatus;

void trig_init(TriggerTable *t);

/* Registers a trigger. A key may be registered once. Nothing changes on a non-OK status. */
TrigStatus trig_define(TriggerTable *t, const TriggerDef *def);

/* Queues the triggers the event satisfies; `queued` (may be NULL) gets how many. If the queue cannot hold them all, nothing is queued
 * and TRIG_FULL is returned. */
TrigStatus trig_event(TriggerTable *t, const GameEvent *ev, uint32_t *queued);

/* Copies up to `cap` pending triggers to `out` in arrival order, empties the queue and reports the count in `n`. If `cap` is too
 * small nothing is taken and TRIG_FULL is returned. */
TrigStatus trig_open_window(TriggerTable *t, PendingTrigger *out, uint32_t cap, uint32_t *n);

#endif
