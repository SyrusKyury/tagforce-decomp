/* Typed identities of the things a duel produces while it runs: events, groups, chain links and decisions.
 *
 * Each id is its own struct type, so an EventId can never be passed where a DecisionId is expected. Zero is never valid.
 * Ids come from a per-duel sequence that only counts up: they are never reused and never wrap. When the sequence is
 * used up the issue call reports exhaustion and changes nothing.
 *
 * Why separate sequences: replay compares ordered events by id, so event numbering must not shift when an unrelated
 * kind of id (a decision, a chain link) is issued in between. Each kind owns its own IdSequence.
 *
 * Threading: a sequence belongs to one duel and is not thread safe. No function allocates memory.
 */
#ifndef DUEL_IDS2_H
#define DUEL_IDS2_H

#include <stdbool.h>
#include <stdint.h>

typedef struct EventId { uint32_t value; } EventId;
typedef struct GroupId { uint32_t value; } GroupId;
typedef struct ChainLinkId { uint32_t value; } ChainLinkId;
typedef struct DecisionId { uint32_t value; } DecisionId;

typedef enum Ids2Status {
    IDS2_OK = 0,
    IDS2_INVALID_ARGUMENT,  /* null pointer; nothing was changed */
    IDS2_EXHAUSTED          /* the sequence is at its maximum; nothing was changed */
} Ids2Status;

/* The last value issued; 0 means none yet, so the first id is 1. */
typedef struct IdSequence { uint32_t last; } IdSequence;

/* Starts (or restarts) a sequence: the next id issued is 1. */
void idseq_init(IdSequence *sequence);

/* Issue the next id of each kind. Failure effects: on any non-OK status the sequence and `out` are unchanged. */
Ids2Status event_id_issue(IdSequence *sequence, EventId *out);
Ids2Status group_id_issue(IdSequence *sequence, GroupId *out);
Ids2Status chain_link_id_issue(IdSequence *sequence, ChainLinkId *out);
Ids2Status decision_id_issue(IdSequence *sequence, DecisionId *out);

/* True for a nonzero id. */
bool event_id_valid(EventId id);
bool group_id_valid(GroupId id);
bool chain_link_id_valid(ChainLinkId id);
bool decision_id_valid(DecisionId id);

/* Two ids are equal when their values are equal. */
bool event_id_equal(EventId a, EventId b);
bool group_id_equal(GroupId a, GroupId b);
bool chain_link_id_equal(ChainLinkId a, ChainLinkId b);
bool decision_id_equal(DecisionId a, DecisionId b);

#endif
