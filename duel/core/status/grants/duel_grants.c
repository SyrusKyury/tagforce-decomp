#include "duel_grants.h"

#include <stddef.h>
#include <string.h>

void grants_init(GrantLedger *ledger)
{
    if (ledger != NULL) {
        memset(ledger, 0, sizeof *ledger);
    }
}

GrantsStatus grants_give(EffectBook *book, GrantLedger *ledger, uint32_t card, uint32_t key, uint32_t source, GrantId *out)
{
    if (book == NULL || ledger == NULL || card == 0u || key == 0u || source == card) {
        return GRANTS_INVALID_ARGUMENT;
    }
    if (ledger->count >= GRANTS_MAX) {
        return GRANTS_FULL;
    }
    GrantId id;
    BookStatus s = book_grant(book, card, key, &id);
    if (s == BOOK_FULL) {
        return GRANTS_FULL;
    }
    if (s != BOOK_OK) {
        return GRANTS_INVALID_ARGUMENT;
    }
    GrantRecord *r = &ledger->record[ledger->count++];
    r->id = id;
    r->card = card;
    r->source = source;
    r->alive = 1u;
    if (out != NULL) {
        *out = id;
    }
    return GRANTS_OK;
}

GrantsStatus grants_source_gone(EffectBook *book, GrantLedger *ledger, uint32_t source, uint32_t *ended)
{
    if (ended != NULL) {
        *ended = 0u;
    }
    if (book == NULL || ledger == NULL || ended == NULL || source == 0u) {
        return GRANTS_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < ledger->count; i++) {
        GrantRecord *r = &ledger->record[i];
        if (r->alive && r->source == source) {
            r->alive = 0u;
            if (book_grant_remove(book, r->id) == BOOK_OK) {
                (*ended)++;
            }
        }
    }
    return GRANTS_OK;
}

uint32_t grants_alive(const GrantLedger *ledger)
{
    uint32_t n = 0u;
    if (ledger == NULL) {
        return 0u;
    }
    for (uint32_t i = 0u; i < ledger->count; i++) {
        n += ledger->record[i].alive ? 1u : 0u;
    }
    return n;
}
