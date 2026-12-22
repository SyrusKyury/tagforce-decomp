#include "duel_chain.h"

#include <stddef.h>

void chain_init(Chain *chain)
{
    if (chain == NULL) {
        return;
    }
    chain->state = CHAIN_IDLE;
    chain->count = 0u;
    idseq_init(&chain->ids);
}

int chain_can_respond(const Chain *chain, uint8_t speed)
{
    if (chain == NULL || chain->state != CHAIN_BUILDING || chain->count == 0u || speed < CHAIN_SPEED_MIN || speed > CHAIN_SPEED_MAX) {
        return 0;
    }
    uint8_t top = chain->link[chain->count - 1u].spell_speed;
    if (speed < 2u || speed < top) {
        return 0;
    }
    return top == CHAIN_SPEED_MAX ? speed == CHAIN_SPEED_MAX : 1;
}

ChainStatus chain_add_link(Chain *chain, uint32_t source, PlayerId controller, uint8_t spell_speed, uint32_t effect_key,
                           ChainLinkId *out_id)
{
    if (chain == NULL || source == 0u || controller.value >= TEAMS_MAX_PLAYERS || spell_speed < CHAIN_SPEED_MIN ||
        spell_speed > CHAIN_SPEED_MAX) {
        return CHAIN_INVALID_ARGUMENT;
    }
    if (chain->state == CHAIN_RESOLVING) {
        return CHAIN_BAD_STATE;
    }
    if (chain->state == CHAIN_BUILDING && !chain_can_respond(chain, spell_speed)) {
        return chain->count >= CHAIN_MAX_LINKS ? CHAIN_FULL : CHAIN_SPEED_REFUSED;
    }
    if (chain->count >= CHAIN_MAX_LINKS) {
        return CHAIN_FULL;
    }
    ChainLinkId id = {0u};
    IdSequence probe = chain->ids;
    if (chain_link_id_issue(&probe, &id) != IDS2_OK) {
        return CHAIN_IDS_EXHAUSTED;
    }
    chain->ids = probe;
    ChainLink *l = &chain->link[chain->count];
    l->id = id;
    l->source = source;
    l->controller = controller;
    l->spell_speed = spell_speed;
    l->effect_key = effect_key;
    chain->count += 1u;
    chain->state = CHAIN_BUILDING;
    if (out_id != NULL) {
        *out_id = id;
    }
    return CHAIN_OK;
}

ChainStatus chain_begin_resolution(Chain *chain)
{
    if (chain == NULL) {
        return CHAIN_INVALID_ARGUMENT;
    }
    if (chain->state != CHAIN_BUILDING || chain->count == 0u) {
        return CHAIN_BAD_STATE;
    }
    chain->state = CHAIN_RESOLVING;
    return CHAIN_OK;
}

ChainStatus chain_resolve_next(Chain *chain, ChainLink *out)
{
    if (chain == NULL || out == NULL) {
        return CHAIN_INVALID_ARGUMENT;
    }
    if (chain->state != CHAIN_RESOLVING || chain->count == 0u) {
        return CHAIN_BAD_STATE;
    }
    chain->count -= 1u;
    *out = chain->link[chain->count];
    if (chain->count == 0u) {
        chain->state = CHAIN_IDLE;
    }
    return CHAIN_OK;
}

ChainStatus chain_top(const Chain *chain, ChainLink *out)
{
    if (chain == NULL || out == NULL) {
        return CHAIN_INVALID_ARGUMENT;
    }
    if (chain->count == 0u) {
        return CHAIN_BAD_STATE;
    }
    *out = chain->link[chain->count - 1u];
    return CHAIN_OK;
}
