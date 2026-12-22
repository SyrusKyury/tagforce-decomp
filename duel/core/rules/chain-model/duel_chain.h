/* The chain: a stack of activations that resolve last in, first out.
 *
 * States:  CHAIN_IDLE      no chain. The first link may have any spell speed.
 *          CHAIN_BUILDING  one or more links; players may add responses.
 *          CHAIN_RESOLVING links resolve from the top; no link can be added now (a new chain starts after this one closes).
 *          CHAIN_IDLE again once the last link has been taken (chain_resolve_next returns the last one and closes the chain).
 * Spell speed rules for a response: its speed is at least 2 (speed 1 effects can only start a chain) and not lower than the
 * speed of the link it answers; a speed 3 link (counter) can only be answered by speed 3.
 * Every link gets a ChainLinkId from the duel's chain-link sequence (ids2); ids keep increasing across chains and a refused
 * link consumes none. A link records its source card, the controlling player and an effect key (which effect of the card).
 * The size limit CHAIN_MAX_LINKS is an engineering bound, not a recorded TF1 rule (unknown U-W09A-1).
 * This part is the model only: priority windows, costs and targets belong to the following W09 parts.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_CHAIN_H
#define DUEL_CHAIN_H

#include <stdint.h>

#include "../../state/ids2/duel_ids2.h"
#include "../../state/teams/duel_teams.h"

#define CHAIN_MAX_LINKS 32u
#define CHAIN_SPEED_MIN 1u
#define CHAIN_SPEED_MAX 3u

typedef enum ChainState { CHAIN_IDLE = 0, CHAIN_BUILDING, CHAIN_RESOLVING } ChainState;

typedef struct ChainLink {
    ChainLinkId id;
    uint32_t source;            /* instance id of the card whose effect this is */
    PlayerId controller;
    uint8_t spell_speed;        /* 1..3 */
    uint32_t effect_key;        /* which effect of the card */
} ChainLink;

typedef struct Chain {
    ChainState state;
    uint32_t count;             /* links on the stack; link[0] is the first, link[count - 1] the top */
    ChainLink link[CHAIN_MAX_LINKS];
    IdSequence ids;             /* the duel's chain-link sequence */
} Chain;

typedef enum ChainStatus {
    CHAIN_OK = 0,
    CHAIN_INVALID_ARGUMENT,     /* null pointer, source 0, speed outside 1..3, bad player */
    CHAIN_BAD_STATE,            /* the operation does not fit the state, e.g. adding a link while resolving */
    CHAIN_SPEED_REFUSED,        /* the response is slower than the rules allow */
    CHAIN_FULL,
    CHAIN_IDS_EXHAUSTED
} ChainStatus;

void chain_init(Chain *chain);

/* Adds a link on top. On any non-OK status nothing changed (no id issued). `out_id` may be NULL. */
ChainStatus chain_add_link(Chain *chain, uint32_t source, PlayerId controller, uint8_t spell_speed, uint32_t effect_key,
                           ChainLinkId *out_id);

/* True when a response of `speed` may be added now (BUILDING state, speed rules). */
int chain_can_respond(const Chain *chain, uint8_t speed);

/* BUILDING -> RESOLVING. */
ChainStatus chain_begin_resolution(Chain *chain);

/* RESOLVING: takes the top link and removes it. After the last one the chain is IDLE again. */
ChainStatus chain_resolve_next(Chain *chain, ChainLink *out);

/* The top link without removing it; CHAIN_BAD_STATE when there is none. */
ChainStatus chain_top(const Chain *chain, ChainLink *out);

#endif
