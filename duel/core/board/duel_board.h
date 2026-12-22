/* The one state of a duel, and the smallest complete duel that runs on it.
 *
 * DuelBoard owns everything the rules read or change: teams, life points, card identities, zones,
 * the turn, statuses with their deadlines, effect copies and the summon history. DuelSessionState
 * adds the journal with the open decision and the random generator. No other module keeps a second
 * copy of these values.
 *
 * Sides and seats. A SIDE (0 or 1) has life points, a field, a graveyard and a banished pile. A
 * SEAT (0..1, or 0..3 in a Tag duel) has a hand, a deck and an extra deck. The rules modules take
 * sides; decisions are asked of seats. Static evidence in this repository:
 *   - `Duel.players[2]` in include/duel.h: a Tag duel still has two field structures;
 *   - duel_piles_swap (libduel_eng/deck_setup.c) swaps hand, deck and zone C between partners, and
 * nothing else;
 *   - duel_tag_slot (libduel_eng/duel_api.c) gives the seat of each side for each turn.
 * board_active_seat reproduces its tables. board_zone turns (seat, kind) into the ZoneId of that
 * rule.
 *
 * What runs: shuffle, opening hands, draw, phases, ordinary summon with tributes, attacks, life
 * points, victory. A main or battle phase asks the active seat for one action at a time: an illegal
 * action is refused before it reaches the journal and the decision stays open. Every step is atomic
 * over journal, generator AND board.
 *
 * Rules read in the reconstructed US code (static evidence, not observed in the running game):
 *   - the starting side draws on its first turn: duel_0883F3A0 (ai_0883F0DC.c) has no turn test;
 *   - nobody attacks on the first turn: duel_08836868, also used for the human player's phase menu;
 *   - five opening cards, and life points as given by the setup: duel_start.c;
 *   - battle damage, then the win test, then the destroyed monsters: duel_0883AEF8 and
 *     duel_0883BB00 are separate steps (ai_08839360.c); duel_0884D72C (duel_end.c) looks for a
 *     winner between them, so a battle that ends the duel sends nobody to the graveyard. The EU
 *     study agrees: event 0x0F, then 0x16 (reference/knowledge, Phase 7);
 *   - at the turn limit more life points win, and with equal ones the duel goes on until they
 *     differ: duel_0884D050 and duel_08833DC0. In the original the limit starts when the time of
 *     the duel runs out; here it is a number of turns.
 * Unknowns, engineering defaults: U-BOARD-3 a summoned monster may attack in the same turn;
 * U-BOARD-4 a face-up summon in defense position is allowed (the usual rule is a face-down set);
 * U-BOARD-7 the hand limit at the end of a turn was not found, so there is none.
 * The original also has wins by card effects (reasons 3 to 8 of duel_0884D050): not modelled.
 * Not in this layer yet: sets, position changes, Spell and Trap cards, chains, special summons.
 *
 * Threading: one duel; not thread safe. No allocation. DuelSessionState is large (above 150 KB):
 * keep it in static or heap memory.
 */
#ifndef DUEL_BOARD_H
#define DUEL_BOARD_H

#include <stdint.h>

#include "../execution/actions/duel_actions.h"
#include "../execution/pending/duel_advance.h"
#include "../execution/rng/duel_rng.h"
#include "../execution/turn/duel_turn.h"
#include "../state/ids/duel_ids.h"
#include "../state/teams/duel_teams.h"
#include "../state/zones/duel_zones.h"
#include "../status/copy/duel_copy.h"
#include "../status/model/duel_status.h"
#include "../status/time/duel_time.h"
#include "../summon/history/duel_history.h"
#include "../summon/ordinary/duel_ordinary.h"

#define BOARD_SIDES 2u
#define BOARD_NOBODY 2u /* `winner` while the duel runs, and for a draw */
#define BOARD_LP_MAX 99999999
#define BOARD_EVENT_ROOM                                                                           \
    32u /* free journal events required before an action is accepted; one action writes fewer */

/* Printed facts of a card. The host supplies them; the board never guesses one. */
typedef struct CardFacts {
    uint8_t is_monster;
    uint32_t level; /* 1..12 for a monster */
    int32_t atk;
    int32_t def;
} CardFacts;

/* Returns 0 and fills `out`, or nonzero for an unknown definition. Must be pure. */
typedef int (*CardFactsFn)(const void *catalog, DefinitionId definition, CardFacts *out);

typedef struct CardCatalog {
    CardFactsFn facts;
    const void *data;
    uint64_t identity; /* names the exact catalog contents; a checkpoint restores only with the same
                          one */
} CardCatalog;

typedef enum BoardActionKind {
    BOARD_ACTION_SUMMON =
        1, /* param: hand instance, bit mask of the own monster slots to tribute */
    BOARD_ACTION_ATTACK =
        2, /* param: attacking instance, target instance or 0 for a direct attack */
    BOARD_ACTION_NEXT_PHASE = 3,
    BOARD_ACTION_END_TURN = 4,
    BOARD_ACTION_SUMMON_DEFENSE = 5 /* like BOARD_ACTION_SUMMON, in face-up defense position */
} BoardActionKind;

typedef enum BoardFinish {
    BOARD_RUNNING = 0,
    BOARD_WON_BY_LIFE_POINTS,
    BOARD_WON_BY_DECK_OUT,
    BOARD_TURN_LIMIT
} BoardFinish;

typedef struct DuelBoard {
    TeamLayout layout;
    uint8_t first_side;
    int32_t lp[BOARD_SIDES];
    IdsRegistry ids;
    ZoneTable
        zones; /* index = side for field zones and graveyards, seat for hand, deck and extra */
    uint8_t owner_seat[IDS_MAX_INSTANCES];     /* indexed by instance id - 1 */
    uint32_t attacked_turn[IDS_MAX_INSTANCES]; /* turn of the last attack, 0 = never */
    uint8_t in_defense[IDS_MAX_INSTANCES];     /* 1 = in defense position; 0 off the field */
    TurnState turn;                            /* turn.player is a side */
    uint8_t phase_entered; /* 1 once the entry of turn.phase has been processed */
    OrdinaryState ordinary;
    IdSequence decisions;
    SummonHistory summons;
    StatusStore statuses;
    Schedule schedule;
    EffectBook effects;
    uint8_t finish; /* a BoardFinish */
    uint8_t winner; /* a side, or BOARD_NOBODY */
} DuelBoard;

typedef struct DuelSessionState {
    DuelCore core;
    DuelRng rng;
    DuelBoard board;
    DuelBoard undo; /* the board before the running step; meaningless between steps */
    CardCatalog catalog;
    uint8_t faulted; /* an accepted action could not be applied: create a new session */
} DuelSessionState;

typedef struct BoardDeck {
    const uint32_t *definitions;
    uint32_t count;
} BoardDeck;

typedef struct BoardSetup {
    uint8_t seat_count; /* 2 or 4 */
    uint8_t first_side;
    int32_t life_points;
    uint32_t opening_hand;
    uint32_t max_turns; /* after this many turns the side with more life points wins; while they are
                           equal the duel goes on until they differ */
    uint64_t seed;
    BoardDeck deck[TEAMS_MAX_PLAYERS]; /* one per seat */
} BoardSetup;

typedef enum BoardStatus {
    BOARD_OK = 0,
    BOARD_INVALID_ARGUMENT,
    BOARD_UNKNOWN_CARD, /* the catalog does not know a definition */
    BOARD_WAITING,      /* a decision is open; core.pending says whose */
    BOARD_FINISHED,
    BOARD_STALE,   /* wrong seat, revision or decision id */
    BOARD_ILLEGAL, /* a legal submission of an action the rules refuse; the decision stays open */
    BOARD_LIMIT,   /* the journal, a pile or an id sequence has no room */
    BOARD_FAULT
} BoardStatus;

/* Creates the duel up to the opening hands. On any non-OK status `s` must not be used. */
BoardStatus board_start(DuelSessionState *s, const BoardSetup *setup, const CardCatalog *catalog);

/* Runs until a decision is open (BOARD_WAITING) or the duel is over (BOARD_FINISHED). */
BoardStatus board_advance(DuelSessionState *s);

/* Checks and applies one action of the seat that owns the open decision. Only BOARD_OK changes
 * anything, except BOARD_FAULT. */
BoardStatus board_submit(DuelSessionState *s, const SubmittedDecision *who, const Action *action);

/* Whether board_submit would accept `action` for the open decision. The one source of legality: a
 * chooser or an interface lists actions by asking here, never by its own copy of the rules. */
int board_action_legal(const DuelSessionState *s, const Action *action);

/* The seat that plays for `side` in the current turn. */
uint8_t board_active_seat(const DuelBoard *board, uint8_t side);

/* The zone of `kind` that belongs to `seat`: its own hand, deck and extra deck; its side's field,
 * graveyard and banished pile. */
ZoneId board_zone(const DuelBoard *board, uint8_t seat, ZoneKind kind);

/* Everything that must hold between steps, across all parts of the board. */
int board_invariant_holds(const DuelSessionState *s);

#endif
