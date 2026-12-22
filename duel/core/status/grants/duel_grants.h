/* Granted effects with an optional linked source.
 *
 * Built on the EffectBook of duel_copy: a grant gives one effect key to a card. Here a grant also records WHO granted it:
 *   source 0     independent: the grant outlives any card (an effect that resolved and finished, like "this monster gains ...");
 *   source != 0  linked to that source card (an equipment-like relation): when the source goes away the grant goes with it.
 * Removing a source ends only the grants linked to that source; independent grants and grants of other sources survive, and so do
 * copies (a copy expiring or its donor leaving never touches a grant: they are separate contributions).
 * Every call reports how many grants it ended so the caller can recompute once.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_GRANTS_H
#define DUEL_GRANTS_H

#include <stdint.h>

#include "../copy/duel_copy.h"

#define GRANTS_MAX 32u

typedef struct GrantRecord {
    GrantId id;                 /* id in the EffectBook */
    uint32_t card;
    uint32_t source;            /* 0 = independent */
    uint8_t alive;
} GrantRecord;

typedef struct GrantLedger {
    uint32_t count;
    GrantRecord record[GRANTS_MAX];
} GrantLedger;

typedef enum GrantsStatus { GRANTS_OK = 0, GRANTS_INVALID_ARGUMENT, GRANTS_FULL } GrantsStatus;

void grants_init(GrantLedger *ledger);

/* Gives `key` to `card`, linked to `source` (0 for independent). Nothing changes on a non-OK status. */
GrantsStatus grants_give(EffectBook *book, GrantLedger *ledger, uint32_t card, uint32_t key, uint32_t source, GrantId *out);

/* The source went away: ends the grants linked to it. */
GrantsStatus grants_source_gone(EffectBook *book, GrantLedger *ledger, uint32_t source, uint32_t *ended);

/* Number of live grants. */
uint32_t grants_alive(const GrantLedger *ledger);

#endif
