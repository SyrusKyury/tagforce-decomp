/* Replacement effects: a movement is changed before it happens.
 *
 * A MoveRequest names the card, where it goes (a destination code = the ZoneKind number: deck 0, hand 1, graveyard 5, banished 6,
 * extra 7) and its causes (CAUSE_* bits, see the windows part). A Replacement says: when a card controlled by `owner` goes to
 * `when_dest` for one of the causes in `cause_any` (0 = any cause), it goes to `to_dest` instead.
 * Resolution rules:
 *   - a replacement may be applied at most once per movement (a redirect cannot fire itself again);
 *   - after a redirect the new destination is checked against the remaining replacements, so a chain A -> B -> C is possible;
 *   - when SEVERAL replacements apply at the same step the owner of the card chooses: repl_resolve returns REPL_NEEDS_CHOICE with
 *     the candidate list, and the caller continues with the picks (indexes into the candidate list at each step). Nothing is chosen
 *     by key or name;
 *   - the result reports the final destination, whether it was redirected and the keys applied in order.
 * repl_payment_possible answers "can a payment that requires arrival at destination D still be made?": it explores every legal pick
 * sequence and says yes if at least one of them ends at D. A payment that no sequence can satisfy is rejected up front.
 * Unknown U-W09G-1: ordering of replacements between players and of "instead" versus "also" effects is not verified for TF1.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_REPLACE_H
#define DUEL_REPLACE_H

#include <stdint.h>

#define DEST_DECK 0u
#define DEST_HAND 1u
#define DEST_GRAVEYARD 5u
#define DEST_BANISHED 6u
#define DEST_EXTRA 7u

#define REPL_MAX 16u
#define REPL_MAX_STEPS 8u

typedef struct Replacement {
    uint32_t key;               /* nonzero */
    uint8_t owner;              /* the card's owner it applies to */
    uint8_t when_dest;
    uint8_t to_dest;
    uint32_t cause_any;         /* 0 = any cause */
} Replacement;

typedef struct ReplTable {
    uint32_t count;
    Replacement def[REPL_MAX];
} ReplTable;

typedef struct MoveRequest {
    uint32_t instance;
    uint8_t owner;
    uint8_t dest;
    uint32_t causes;
} MoveRequest;

typedef struct ReplResult {
    uint8_t dest;               /* final destination */
    uint8_t redirected;
    uint32_t applied_count;
    uint32_t applied[REPL_MAX_STEPS];
    uint32_t candidate_count;   /* when a choice is needed: the replacement keys to choose from */
    uint32_t candidate[REPL_MAX];
} ReplResult;

typedef enum ReplStatus { REPL_OK = 0, REPL_INVALID_ARGUMENT, REPL_NEEDS_CHOICE, REPL_DUPLICATE, REPL_FULL, REPL_BAD_PICK } ReplStatus;

void repl_init(ReplTable *t);
ReplStatus repl_define(ReplTable *t, const Replacement *r);

/* Resolves the move. `picks`/`pick_count` answer choices in order (each is an index into that step's candidates). With too few
 * picks the call stops with REPL_NEEDS_CHOICE and `out` holds the state so far and the candidates. `out` is always filled. */
ReplStatus repl_resolve(const ReplTable *t, const MoveRequest *m, const uint8_t *picks, uint32_t pick_count, ReplResult *out);

/* 1 when some legal pick sequence ends at `required_dest`. */
int repl_payment_possible(const ReplTable *t, const MoveRequest *m, uint8_t required_dest);

#endif
