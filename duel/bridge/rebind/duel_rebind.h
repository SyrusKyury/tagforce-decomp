/* Rebinding requested during a duel waits for the next compatible duel.
 *
 * A rebind request is a provider Claim (duel_provider.h) made while a duel is running, in any chain state (idle, building a chain,
 * resolving it). Nothing in the running duel changes because of it: the active manifest is the one frozen at the start, so a
 * chain in progress resolves with the bindings it began with and the original path is not suppressed or doubled. The request is
 * only stored, with the chain state it was made in.
 * When the next duel starts, rebind_start_next applies the stored requests, once, but only if the API version and capabilities of
 * that duel are compatible with the client (negotiate). If they are not, the requests stay pending and the call says
 * REBIND_INCOMPATIBLE: nothing is applied, rejected or lost, and a later compatible start applies them. Requests are resolved with
 * prov_resolve against the active manifest: an accepted claim becomes REBIND_APPLIED (the new manifest is the active one), a rejected
 * one becomes REBIND_REJECTED with the provider's reason (stale revision, occupied slot, competing claims ...). A claimant id is
 * used once: asking again with the same id is refused, so a retry after a restore cannot apply a change twice.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_REBIND_H
#define DUEL_REBIND_H

#include <stdint.h>

#include "../provider/duel_provider.h"
#include "../negotiation/duel_negotiate.h"
#include "../../core/rules/chain-model/duel_chain.h"

typedef enum RebindState {
    REBIND_PENDING = 1,
    REBIND_APPLIED = 2,
    REBIND_REJECTED = 3
} RebindState;

typedef struct RebindEntry {
    Claim claim;
    uint32_t state;             /* a RebindState */
    uint32_t reason;            /* a RejectReason when REJECTED, else 0 */
    uint32_t chain_state;       /* the ChainState when the request was made */
} RebindEntry;

typedef struct RebindQueue {
    Manifest active;
    uint32_t count;
    RebindEntry entry[PROV_MAX];
} RebindQueue;

typedef enum RebindStatus {
    REBIND_OK = 0,
    REBIND_INVALID_ARGUMENT,
    REBIND_FULL,
    REBIND_DUPLICATE_CLAIMANT,
    REBIND_INCOMPATIBLE,        /* the next duel's agreement failed; requests stay pending */
    REBIND_NOT_FOUND
} RebindStatus;

RebindStatus rebind_open(RebindQueue *q, const Manifest *active);

/* Stores a request. `chain` may be NULL (no chain known: recorded as idle). The active manifest is never touched. */
RebindStatus rebind_request(RebindQueue *q, const Claim *claim, const Chain *chain);

/* Applies the pending requests for the duel that starts now, when the agreement is compatible. */
RebindStatus rebind_start_next(RebindQueue *q, const EngineOffer *engine, const ClientNeed *client);

RebindStatus rebind_state(const RebindQueue *q, uint32_t claimant, RebindEntry *out);

uint32_t rebind_pending_count(const RebindQueue *q);

#endif
