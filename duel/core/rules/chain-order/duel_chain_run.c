#include "duel_chain_run.h"

#include <stddef.h>
#include <string.h>

ChainRunStatus chain_run(Chain *chain, LinkResolveFn resolve, void *user, ChainTrace *trace)
{
    if (trace != NULL) {
        memset(trace, 0, sizeof *trace);
    }
    if (chain == NULL || resolve == NULL) {
        return CHAIN_RUN_INVALID_ARGUMENT;
    }
    if (chain_begin_resolution(chain) != CHAIN_OK) {
        return CHAIN_RUN_BAD_STATE;
    }
    uint32_t guard = chain->count;
    while (chain->state == CHAIN_RESOLVING && guard > 0u) {
        guard--;
        ChainLink top;
        if (chain_top(chain, &top) != CHAIN_OK) {
            return CHAIN_RUN_BAD_STATE;
        }
        LinkOutcome o = resolve(&top, user);
        int known = o == LINK_RESOLVED || o == LINK_NEGATED || o == LINK_FAULT;
        if (trace != NULL && trace->count < CHAIN_MAX_LINKS) {
            trace->id[trace->count] = top.id;
            trace->outcome[trace->count] = (uint8_t)(known ? o : LINK_FAULT);
            trace->count++;
        }
        if (!known || o == LINK_FAULT) {
            return CHAIN_RUN_FAULT;
        }
        ChainLink taken;
        if (chain_resolve_next(chain, &taken) != CHAIN_OK || taken.id.value != top.id.value) {
            return CHAIN_RUN_BAD_STATE;
        }
    }
    return chain->state == CHAIN_IDLE ? CHAIN_RUN_OK : CHAIN_RUN_BAD_STATE;
}

void chain_discard(Chain *chain)
{
    if (chain == NULL) {
        return;
    }
    chain->state = CHAIN_IDLE;
    chain->count = 0u;
}
