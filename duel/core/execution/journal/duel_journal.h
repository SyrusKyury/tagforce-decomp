/* The journal of committed events, with an open transaction for provisional ones.
 *
 * Events are appended in order and numbered by the journal's own EventId sequence. A resolution first stages events in an
 * OPEN transaction; commit makes them part of the journal, discard drops them AND gives their ids back, so a rejected
 * proposal leaves the journal and its numbering exactly as they were (spec: provisional operations commit together or are
 * discarded together with tentative ids). Committed events are never changed or removed.
 *
 * Capacity is fixed at compile time. A full journal reports JOURNAL_FULL instead of dropping or overwriting events.
 *
 * Threading: a journal belongs to one duel; not thread safe. No allocation.
 */
#ifndef DUEL_JOURNAL_H
#define DUEL_JOURNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "../../state/ids2/duel_ids2.h"
#include "duel_event_kinds.h"

#define JOURNAL_CAPACITY 4096u

typedef struct JournalEvent {
    EventId id;
    uint16_t kind;      /* a JournalKind */
    uint8_t actor;      /* player the event belongs to */
    uint32_t value[2];  /* kind-specific payload; the trace layer defines the meaning */
} JournalEvent;

typedef enum JournalStatus {
    JOURNAL_OK = 0,
    JOURNAL_INVALID_ARGUMENT,   /* null pointer, or an index outside the committed events */
    JOURNAL_FULL,               /* no room left; nothing was changed */
    JOURNAL_NO_TRANSACTION,     /* append, commit or discard without begin */
    JOURNAL_TRANSACTION_OPEN,   /* begin while one is already open */
    JOURNAL_EXHAUSTED           /* the event id sequence is used up; nothing was changed */
} JournalStatus;

typedef struct Journal {
    JournalEvent events[JOURNAL_CAPACITY];
    uint32_t committed;         /* events that are final */
    uint32_t staged;            /* events appended since begin (stored after the committed ones) */
    bool open;
    IdSequence ids;             /* issues event ids */
    uint32_t ids_at_begin;      /* sequence position to restore on discard */
} Journal;

/* Name of the trace kind (kinds.json) an event kind is written as: "decision", "event" or "rng". NULL for a code that is not in
 * the registry and for JOURNAL_KIND_HASH, which the journal never holds. */
const char *journal_trace_kind(uint16_t kind);

void journal_init(Journal *journal);

/* Opens a transaction. */
JournalStatus journal_begin(Journal *journal);

/* Stages one event; its id is written to `out_id` (may be NULL). Failure effects: nothing changes. */
JournalStatus journal_append(Journal *journal, uint16_t kind, uint8_t actor, uint32_t v0, uint32_t v1, EventId *out_id);

/* Makes the staged events final. */
JournalStatus journal_commit(Journal *journal);

/* Drops the staged events and restores the id sequence. */
JournalStatus journal_discard(Journal *journal);

/* Number of committed events. Staged events are not counted. */
uint32_t journal_count(const Journal *journal);

/* Copies committed event `index` (0-based) into `out`. */
JournalStatus journal_get(const Journal *journal, uint32_t index, JournalEvent *out);

#endif
