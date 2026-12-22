#include "duel_copy.h"

#include <stddef.h>
#include <string.h>

void book_init(EffectBook *book)
{
    if (book != NULL) {
        memset(book, 0, sizeof *book);
    }
}

static BookCard *find_card(EffectBook *book, uint32_t card)
{
    for (uint32_t i = 0u; i < BOOK_MAX_CARDS; i++) {
        if (book->card[i].card == card) {
            return &book->card[i];
        }
    }
    return NULL;
}

static BookCard *get_card(EffectBook *book, uint32_t card)
{
    BookCard *c = find_card(book, card);
    return c != NULL ? c : find_card(book, 0u);
}

static const BookCard *peek_card(const EffectBook *book, uint32_t card)
{
    for (uint32_t i = 0u; i < BOOK_MAX_CARDS; i++) {
        if (book->card[i].card == card) {
            return &book->card[i];
        }
    }
    return NULL;
}

BookStatus book_set_printed(EffectBook *book, uint32_t card, const uint32_t *keys, uint32_t count)
{
    if (book == NULL || card == 0u || count > BOOK_MAX_PRINTED || (count > 0u && keys == NULL)) {
        return BOOK_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < count; i++) {
        if (keys[i] == 0u) {
            return BOOK_INVALID_ARGUMENT;
        }
    }
    BookCard *c = get_card(book, card);
    if (c == NULL) {
        return BOOK_FULL;
    }
    c->card = card;
    c->printed_count = count;
    memset(c->printed, 0, sizeof c->printed);
    for (uint32_t i = 0u; i < count; i++) {
        c->printed[i] = keys[i];
    }
    return BOOK_OK;
}

static int masked(const EffectBook *book, uint32_t card)
{
    for (uint32_t i = 0u; i < book->copy_count; i++) {
        if (book->copy[i].alive && book->copy[i].recipient == card && book->copy[i].mode == (uint8_t)COPY_REPLACE) {
            return 1;
        }
    }
    return 0;
}

static void push(uint32_t *keys, uint32_t cap, uint32_t *count, uint32_t key)
{
    if (*count < cap) {
        keys[*count] = key;
    }
    (*count)++;
}

BookStatus book_effective(const EffectBook *book, uint32_t card, uint32_t *keys, uint32_t cap, uint32_t *count)
{
    if (count != NULL) {
        *count = 0u;
    }
    if (book == NULL || card == 0u || count == NULL || (cap > 0u && keys == NULL)) {
        return BOOK_INVALID_ARGUMENT;
    }
    const BookCard *c = peek_card(book, card);
    if (c != NULL && !masked(book, card)) {
        for (uint32_t i = 0u; i < c->printed_count; i++) {
            push(keys, cap, count, c->printed[i]);
        }
    }
    for (uint32_t i = 0u; i < book->copy_count; i++) {
        const BookCopy *cp = &book->copy[i];
        if (!cp->alive || cp->recipient != card) {
            continue;
        }
        if (cp->kind == (uint8_t)COPY_SNAPSHOT) {
            for (uint32_t k = 0u; k < cp->captured_count; k++) {
                push(keys, cap, count, cp->captured[k]);
            }
        } else {
            const BookCard *d = peek_card(book, cp->donor);
            for (uint32_t k = 0u; d != NULL && k < d->printed_count; k++) {
                push(keys, cap, count, d->printed[k]);
            }
        }
    }
    for (uint32_t i = 0u; i < book->grant_count; i++) {
        if (book->grant[i].alive && book->grant[i].card == card) {
            push(keys, cap, count, book->grant[i].key);
        }
    }
    return BOOK_OK;
}

BookStatus book_copy(EffectBook *book, uint32_t recipient, uint32_t donor, CopyKind kind, CopyMode mode, CopyId *out)
{
    if (book == NULL || recipient == 0u || donor == 0u || recipient == donor || (kind != COPY_SNAPSHOT && kind != COPY_LINKED) ||
        (mode != COPY_APPEND && mode != COPY_REPLACE)) {
        return BOOK_INVALID_ARGUMENT;
    }
    if (book->copy_count >= BOOK_MAX_COPIES) {
        return BOOK_FULL;
    }
    BookCopy *cp = &book->copy[book->copy_count];
    memset(cp, 0, sizeof *cp);
    if (kind == COPY_SNAPSHOT) {
        uint32_t tmp[BOOK_MAX_EFFECTIVE];
        uint32_t n = 0u;
        (void)book_effective(book, donor, tmp, BOOK_MAX_EFFECTIVE, &n);
        if (n > BOOK_CAPTURE_MAX) {
            return BOOK_TOO_MANY_EFFECTS;
        }
        cp->captured_count = n;
        for (uint32_t i = 0u; i < n; i++) {
            cp->captured[i] = tmp[i];
        }
    }
    cp->alive = 1u;
    cp->kind = (uint8_t)kind;
    cp->mode = (uint8_t)mode;
    cp->recipient = recipient;
    cp->donor = donor;
    book->copy_count++;
    if (out != NULL) {
        out->value = book->copy_count;
    }
    return BOOK_OK;
}

BookStatus book_copy_expire(EffectBook *book, CopyId id)
{
    if (book == NULL) {
        return BOOK_INVALID_ARGUMENT;
    }
    if (id.value == 0u || id.value > book->copy_count || !book->copy[id.value - 1u].alive) {
        return BOOK_UNKNOWN;
    }
    book->copy[id.value - 1u].alive = 0u;
    return BOOK_OK;
}

BookStatus book_grant(EffectBook *book, uint32_t card, uint32_t key, GrantId *out)
{
    if (book == NULL || card == 0u || key == 0u) {
        return BOOK_INVALID_ARGUMENT;
    }
    if (book->grant_count >= BOOK_MAX_GRANTS) {
        return BOOK_FULL;
    }
    BookGrant *g = &book->grant[book->grant_count++];
    g->alive = 1u;
    g->card = card;
    g->key = key;
    if (out != NULL) {
        out->value = book->grant_count;
    }
    return BOOK_OK;
}

BookStatus book_grant_remove(EffectBook *book, GrantId id)
{
    if (book == NULL) {
        return BOOK_INVALID_ARGUMENT;
    }
    if (id.value == 0u || id.value > book->grant_count || !book->grant[id.value - 1u].alive) {
        return BOOK_UNKNOWN;
    }
    book->grant[id.value - 1u].alive = 0u;
    return BOOK_OK;
}

BookStatus book_card_removed(EffectBook *book, uint32_t card)
{
    if (book == NULL || card == 0u) {
        return BOOK_INVALID_ARGUMENT;
    }
    BookCard *c = find_card(book, card);
    if (c != NULL) {
        memset(c, 0, sizeof *c);
    }
    for (uint32_t i = 0u; i < book->copy_count; i++) {
        if (book->copy[i].recipient == card) {
            book->copy[i].alive = 0u;
        }
    }
    for (uint32_t i = 0u; i < book->grant_count; i++) {
        if (book->grant[i].card == card) {
            book->grant[i].alive = 0u;
        }
    }
    return BOOK_OK;
}
