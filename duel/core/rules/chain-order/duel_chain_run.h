/* Resolving a whole chain: every link exactly once, newest first.
 *
 * chain_run takes a chain in BUILDING state, begins resolution and calls `resolve` once per link, from the top down. The callback
 * answers LINK_RESOLVED (the effect happened), LINK_NEGATED (the activation was negated: the effect does not happen; the cost was
 * paid before and is not this module's business) or LINK_FAULT (the effect could not be carried out). The link is removed only
 * after the callback answered RESOLVED or NEGATED, so a fault leaves that link and the older ones on the chain, state RESOLVING;
 * the caller rolls back with chain_discard. The callback receives a copy of the link and no chain pointer: it cannot add or
 * remove links, so a link cannot resolve twice and the order cannot change.
 * The trace lists what was called, in order, with the outcome: it is the evidence for "one activation per link".
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_CHAIN_RUN_H
#define DUEL_CHAIN_RUN_H

#include <stdint.h>

#include "../chain-model/duel_chain.h"

typedef enum LinkOutcome { LINK_RESOLVED = 0, LINK_NEGATED, LINK_FAULT } LinkOutcome;

typedef LinkOutcome (*LinkResolveFn)(const ChainLink *link, void *user);

typedef struct ChainTrace {
    uint32_t count;
    ChainLinkId id[CHAIN_MAX_LINKS];
    uint8_t outcome[CHAIN_MAX_LINKS];       /* a LinkOutcome */
} ChainTrace;

typedef enum ChainRunStatus {
    CHAIN_RUN_OK = 0,           /* every link was resolved or negated; the chain is IDLE */
    CHAIN_RUN_INVALID_ARGUMENT,
    CHAIN_RUN_BAD_STATE,        /* not BUILDING, or empty */
    CHAIN_RUN_FAULT             /* a link faulted (or the callback answered an unknown outcome); it stays on the chain */
} ChainRunStatus;

/* `trace` may be NULL. */
ChainRunStatus chain_run(Chain *chain, LinkResolveFn resolve, void *user, ChainTrace *trace);

/* Empties the chain (any state) after a fault; the id sequence is kept. */
void chain_discard(Chain *chain);

#endif
