/* What happened when a card was summoned, kept so later rules can ask about it.
 *
 * Each record holds: the card instance and its incarnation, the route window (ordinary, special, contact, fusion), the origin
 * (a direct procedure the player attempted, or an invocation produced by a resolving effect, with the responsible effect key),
 * whether the attempt completed, and whether it counts as a PROPER summon (completed through the route's own procedure). A Fusion
 * type alone proves nothing: `proper` is set only from the attempt that really completed.
 * A card put into the graveyard directly, or placed by an effect without a procedure, has NO record, so it was never properly
 * summoned and a revival that requires a proper summon is refused for it. A new incarnation is a different stay: records are
 * matched by instance and incarnation, so a card that left and came back needs a new proper summon.
 * history_record also appends one journal event (kind SUMMON_EVENT_KIND, actor = summoning player, value[0] = instance,
 * value[1] = packed route window | origin << 8 | completed << 16 | proper << 24) inside the caller's open transaction; if the
 * journal refuses, nothing is recorded.
 * Unknown U-W08I-1: the journal event kind code is an engineering allocation (1 is used by life-point operations); the trace
 * kinds table has no per-event code yet.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_HISTORY_H
#define DUEL_HISTORY_H

#include <stdint.h>

#include "../denied/duel_denied.h"
#include "../../execution/journal/duel_journal.h"

#define HISTORY_MAX 256u
#define SUMMON_EVENT_KIND 2u

typedef enum SummonOrigin { ORIGIN_DIRECT = 1, ORIGIN_BY_EFFECT } SummonOrigin;

typedef struct SummonRecord {
    uint32_t instance;
    uint32_t incarnation;
    uint32_t route_window;
    uint8_t origin;
    uint32_t responsible_effect;    /* nonzero iff origin is BY_EFFECT */
    uint8_t completed;
    uint8_t proper;
    uint8_t player;
} SummonRecord;

typedef struct SummonHistory {
    uint32_t count;
    SummonRecord rec[HISTORY_MAX];
} SummonHistory;

typedef enum HistoryStatus { HISTORY_OK = 0, HISTORY_INVALID_ARGUMENT, HISTORY_FULL, HISTORY_JOURNAL_ERROR } HistoryStatus;

void history_init(SummonHistory *h);

/* Records the outcome of `attempt` (which must be in a terminal state COMPLETED or DENIED; prevented attempts left no summon
 * to record). Appends the journal event; on any non-OK status neither the history nor the open transaction changes. */
HistoryStatus history_record(SummonHistory *h, Journal *journal, const SummonAttempt *attempt, uint32_t instance, uint32_t incarnation,
                             uint8_t player, SummonOrigin origin, uint32_t responsible_effect);

/* The latest record of this instance and incarnation, or NULL. */
const SummonRecord *history_latest(const SummonHistory *h, uint32_t instance, uint32_t incarnation);

/* 1 when this stay of the card began with a completed proper summon. */
int history_revival_allowed(const SummonHistory *h, uint32_t instance, uint32_t incarnation);

#endif
