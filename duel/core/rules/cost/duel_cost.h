/* Cost payment for chain links.
 *
 * A cost is paid when the effect is activated, before the link resolves. Payment is atomic: if the payer cannot afford it nothing
 * changes and nothing is recorded. Each payment is recorded against the link in a ledger. Once paid a cost is never refunded:
 * not when the activation is negated, not when the effect faults at resolution (the caller decides about rollback of the whole
 * step; this module has no refund operation by design).
 * Resources are life points (the payer must hold MORE than the amount: a payment never brings life points to 0. Evidence in
 * libduel_eng: duel_can_pay in rules_check.c, `cost < lp`, and the upkeep costs in ai_088451E8.c, `lp <= cost` cannot pay) and the number of cards in hand (a discard
 * cost counts cards; which cards move is the caller's business).
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_COST_H
#define DUEL_COST_H

#include <stdint.h>

#include "../chain-order/duel_chain_run.h"

#define COST_MAX_ENTRIES 64u

typedef enum CostKind { COST_LP = 1, COST_DISCARD = 2 } CostKind;

typedef struct CostPool {
    int32_t lp[2];
    uint32_t hand[2];
} CostPool;

typedef struct CostEntry {
    ChainLinkId link;
    PlayerId payer;
    uint8_t kind;               /* a CostKind */
    uint32_t amount;
} CostEntry;

typedef struct CostLedger {
    uint32_t count;
    CostEntry entry[COST_MAX_ENTRIES];
} CostLedger;

typedef enum CostStatus {
    COST_OK = 0,
    COST_INVALID_ARGUMENT,      /* null, bad player, unknown kind, amount 0, link id 0 */
    COST_UNAFFORDABLE,          /* the payer lacks the resource; nothing changed */
    COST_LEDGER_FULL
} CostStatus;

void cost_ledger_init(CostLedger *ledger);

/* Pays `amount` of `kind` from `payer` in `pool` for `link` and records it. All or nothing. */
CostStatus cost_pay(CostLedger *ledger, CostPool *pool, ChainLinkId link, PlayerId payer, CostKind kind, uint32_t amount);

/* Total paid for `link` of `kind`. */
uint32_t cost_paid(const CostLedger *ledger, ChainLinkId link, CostKind kind);

/* Called when the link has been resolved or negated: reports how much stays paid (always everything paid; there is no refund).
 * A faulted outcome also keeps it. Returns the total paid for the link over all kinds. */
uint32_t cost_kept_after(const CostLedger *ledger, ChainLinkId link, LinkOutcome outcome);

#endif
