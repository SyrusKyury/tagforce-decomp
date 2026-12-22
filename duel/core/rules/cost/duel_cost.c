#include "duel_cost.h"

#include <stddef.h>

void cost_ledger_init(CostLedger *ledger)
{
    if (ledger != NULL) {
        ledger->count = 0u;
    }
}

CostStatus cost_pay(CostLedger *ledger, CostPool *pool, ChainLinkId link, PlayerId payer, CostKind kind, uint32_t amount)
{
    if (ledger == NULL || pool == NULL || link.value == 0u || payer.value > 1u || amount == 0u ||
        (kind != COST_LP && kind != COST_DISCARD)) {
        return COST_INVALID_ARGUMENT;
    }
    if (ledger->count >= COST_MAX_ENTRIES) {
        return COST_LEDGER_FULL;
    }
    if (kind == COST_LP) {
        if (amount > (uint32_t)INT32_MAX || pool->lp[payer.value] <= (int32_t)amount) {      /* a payment never takes the last life point */
            return COST_UNAFFORDABLE;
        }
        pool->lp[payer.value] -= (int32_t)amount;
    } else {
        if (pool->hand[payer.value] < amount) {
            return COST_UNAFFORDABLE;
        }
        pool->hand[payer.value] -= amount;
    }
    CostEntry *e = &ledger->entry[ledger->count++];
    e->link = link;
    e->payer = payer;
    e->kind = (uint8_t)kind;
    e->amount = amount;
    return COST_OK;
}

uint32_t cost_paid(const CostLedger *ledger, ChainLinkId link, CostKind kind)
{
    uint32_t sum = 0u;
    if (ledger == NULL) {
        return 0u;
    }
    for (uint32_t i = 0u; i < ledger->count; i++) {
        if (ledger->entry[i].link.value == link.value && ledger->entry[i].kind == (uint8_t)kind) {
            sum += ledger->entry[i].amount;
        }
    }
    return sum;
}

uint32_t cost_kept_after(const CostLedger *ledger, ChainLinkId link, LinkOutcome outcome)
{
    (void)outcome;      /* no outcome refunds a cost */
    return cost_paid(ledger, link, COST_LP) + cost_paid(ledger, link, COST_DISCARD);
}
