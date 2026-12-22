/* A whole duel played locally by the baseline AI, for two seats or four (Tag).
 *
 * This is a driver, not a rules layer. The state and every rule belong to core/board: the driver
 * asks it which actions are legal, shows them to the AI through legal_build, and submits the
 * choice. It holds only the AI generators and the statistics.
 * ../solo and ../tag are the two ways to start it.
 *
 * Cards are SYNTHETIC: definition d (1..10) is a level 4 monster with ATK 400 + 200d and DEF 2600 -
 * 200d; definitions 11..16 are Spell and Trap cards that use every part of the chain, and
 * definitions 1 and 2 have trigger effects. Each seat's deck holds LOCAL_DECK_SIZE of them. All
 * monsters are level 4, so no summon needs a tribute and the driver offers none. Declining ends the
 * phase, or passes when the question is a response. The AI uses its own generators and never moves
 * the duel's.
 *
 * Every decision is checked with teams_roles_validate. A monster on the shared field is controlled
 * by the partner who is playing; attacking with a card that came from the other partner's deck is
 * counted in `partner_attacks`. The rules' own unknowns are listed in core/board/duel_board.h.
 * Nothing here is compared with the original game.
 *
 * Determinism: the same LocalConfig gives the same journal, legal lists, cursor and result.
 * Threading: one duel; not thread safe. No allocation. LocalDuel is large: keep it in static or
 * heap memory.
 */
#ifndef DUEL_LOCAL_H
#define DUEL_LOCAL_H

#include <stdint.h>

#include "../../ai/baseline/ai_baseline.h"
#include "../../core/board/duel_board.h"

#define LOCAL_DECK_SIZE 20u
#define LOCAL_HAND_SIZE 5u
#define LOCAL_START_LP 8000
#define LOCAL_MAX_TURNS_LIMIT 200u

typedef enum LocalStatus {
    LOCAL_OK = 0,
    LOCAL_INVALID_ARGUMENT,
    LOCAL_ENGINE_ERROR /* a lower layer refused: the duel stopped, the journal holds what happened
                        */
} LocalStatus;

typedef struct LocalConfig {
    uint8_t seat_count;                  /* 2 or 4 */
    uint64_t seed;                       /* the duel generator */
    uint64_t ai_seed[TEAMS_MAX_PLAYERS]; /* one generator per seat */
    uint32_t max_turns;                  /* 1..LOCAL_MAX_TURNS_LIMIT */
    uint32_t first_ai_only; /* 1: ai_choose_first, no randomness; 0: ai_choose_seeded */
    const CardCatalog *catalog; /* NULL: the synthetic catalog; else the catalog every definition of `deck` is read from */
    const uint32_t *deck;       /* NULL: the synthetic deck; else LOCAL_DECK_SIZE definitions, the same deck for every seat.
                                   Needs a catalog: a deck without one is refused */
} LocalConfig;

typedef struct LocalResult {
    uint32_t winner; /* side 0 or 1, 2 for a draw */
    uint32_t reason; /* a BoardFinish */
    uint32_t turns;
    uint32_t decisions;
    uint32_t events;       /* committed journal events */
    uint32_t digest;       /* turn_digest of the journal */
    uint32_t legal_digest; /* FNV-1a over every legal list shown, in order */
    uint32_t rng_cursor;
    uint32_t rotations; /* partner changes */
    uint32_t partner_attacks;
    uint32_t foreign_hand_choices; /* choices naming a card outside the chooser's hand: must be 0 */
    uint32_t role_errors;          /* must be 0 */
    uint32_t hidden_set_cards;     /* choices about a set card, shown without its identity */
    int32_t lp[BOARD_SIDES];
} LocalResult;

typedef struct LocalDuel {
    DuelSessionState session;
    DuelRng ai_rng[TEAMS_MAX_PLAYERS];
    LocalResult stats;
} LocalDuel;

LocalStatus local_play(LocalDuel *duel, const LocalConfig *config, LocalResult *result);

/* The synthetic catalog, and the values it gives. */
extern const CardCatalog LOCAL_CATALOG;
int32_t local_card_atk(uint32_t definition);
int32_t local_card_def(uint32_t definition);

/* The definition of the n-th card (from 0) of every deck. */
uint32_t local_deck_card(uint32_t n);

#endif
