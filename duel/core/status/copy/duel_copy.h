/* Effect copying: snapshot versus linked, replace versus append, and independent grants.
 *
 * An EffectBook keeps, per card (instance id), the printed effect keys, the copies made onto it and the grants given to it.
 *   SNAPSHOT copy: captures the donor's EFFECTIVE effect keys at the moment of the copy; later changes to the donor do not reach it.
 *   LINKED copy:   shows the donor's PRINTED keys as they are now; when the donor loses them (book_card_removed) the copy loses
 *                  them too. A linked copy follows printed keys only, never the donor's own copies, so copy cycles cannot form.
 *   APPEND mode adds the copied keys after the recipient's own; REPLACE masks the recipient's printed keys while the copy is alive.
 *   A grant adds one effect key to a card independently of any copy and of any source.
 * Expiring a copy (or removing a grant) only removes that contribution; the effective set is rebuilt from what is left, so
 * unrelated grants and other copies survive. The effective list is ordered: printed (unless masked), copies in creation order,
 * grants in creation order; duplicate keys are kept (each is its own effect instance).
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_COPY_H
#define DUEL_COPY_H

#include <stdint.h>

#define BOOK_MAX_CARDS 32u
#define BOOK_MAX_PRINTED 4u
#define BOOK_MAX_COPIES 32u
#define BOOK_MAX_GRANTS 32u
#define BOOK_MAX_EFFECTIVE 16u
#define BOOK_CAPTURE_MAX 8u

typedef enum CopyKind { COPY_SNAPSHOT = 1, COPY_LINKED } CopyKind;
typedef enum CopyMode { COPY_APPEND = 1, COPY_REPLACE } CopyMode;

typedef struct CopyId { uint32_t value; } CopyId;
typedef struct GrantId { uint32_t value; } GrantId;

typedef struct BookCard {
    uint32_t card;              /* instance id; 0 = unused slot */
    uint32_t printed_count;
    uint32_t printed[BOOK_MAX_PRINTED];
} BookCard;

typedef struct BookCopy {
    uint8_t alive;
    uint8_t kind;
    uint8_t mode;
    uint32_t recipient;
    uint32_t donor;
    uint32_t captured_count;
    uint32_t captured[BOOK_CAPTURE_MAX];
} BookCopy;

typedef struct BookGrant {
    uint8_t alive;
    uint32_t card;
    uint32_t key;
} BookGrant;

typedef struct EffectBook {
    BookCard card[BOOK_MAX_CARDS];
    uint32_t copy_count;
    BookCopy copy[BOOK_MAX_COPIES];
    uint32_t grant_count;
    BookGrant grant[BOOK_MAX_GRANTS];
} EffectBook;

typedef enum BookStatus {
    BOOK_OK = 0,
    BOOK_INVALID_ARGUMENT,
    BOOK_FULL,
    BOOK_UNKNOWN,               /* unknown copy or grant id, or already ended */
    BOOK_TOO_MANY_EFFECTS       /* a snapshot would exceed BOOK_CAPTURE_MAX */
} BookStatus;

void book_init(EffectBook *book);

/* Sets (replaces) the printed effect keys of a card; 0..BOOK_MAX_PRINTED keys, none zero. */
BookStatus book_set_printed(EffectBook *book, uint32_t card, const uint32_t *keys, uint32_t count);

/* Copies the donor's effects onto the recipient. Nothing changes on a non-OK status. */
BookStatus book_copy(EffectBook *book, uint32_t recipient, uint32_t donor, CopyKind kind, CopyMode mode, CopyId *out);
BookStatus book_copy_expire(EffectBook *book, CopyId id);

BookStatus book_grant(EffectBook *book, uint32_t card, uint32_t key, GrantId *out);
BookStatus book_grant_remove(EffectBook *book, GrantId id);

/* The card's printed effects are gone (it was negated away, left play...): clears them and ends copies and grants it received. */
BookStatus book_card_removed(EffectBook *book, uint32_t card);

/* Writes up to `cap` keys; `*count` gets the total (may exceed cap). */
BookStatus book_effective(const EffectBook *book, uint32_t card, uint32_t *keys, uint32_t cap, uint32_t *count);

#endif
