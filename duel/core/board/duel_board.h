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
 * What runs: shuffle, opening hands, draw, phases, ordinary summon with tributes, set Spell and
 * Trap cards, activations with costs and targets, chains, trigger effects, attacks, life points,
 * victory. An illegal action is refused before it reaches the journal and the decision stays open.
 * Every step is atomic over journal, generator AND board.
 *
 * Effects are data (duel_effect.h). An activation asks for its targets, then for its discards, and
 * only then pays and joins the chain. After an attack, a summon or an activation each side may
 * answer with a fast effect; two passes in a row close the window or resolve the chain, newest link
 * first. A side that has no legal answer is not asked. Triggers wait until the chain is over, their
 * sides order them, and they start the next chain. An attack whose target left the field does not
 * count: the attacker may attack again. If the attacker left, the attack ends.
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
 *   - after an event the turn player is asked for a response first, then the other side:
 *     duel_088B0C88 (chain_prompt.c);
 *   - the card of a negated link leaves the field when that link is reached: duel_link_negate
 *     (chain_resolve.c). The other Spell and Trap cards leave after the whole chain (U-BOARD-9).
 * Unknowns, engineering defaults: U-BOARD-3 a summoned monster may attack in the same turn;
 * U-BOARD-4 a face-up summon in defense position is allowed (the usual rule is a face-down set);
 * U-BOARD-7 the hand limit at the end of a turn was not found, so there is none.
 * U-BOARD-8 targets are chosen before discards, and the cost is paid when both are known;
 * U-BOARD-10 when several replacements fit one movement the first by field position applies.
 * The original also has wins by card effects (reasons 3 to 8 of duel_0884D050): not modelled.
 * Not in this layer yet: set monsters, position changes, continuous, field and equip cards, the
 * summon procedures of summon/special and summon/fusion, responses at the end of a phase, and what
 * duel_effect.h lists as not expressible.
 *
 * Threading: one duel; not thread safe. No allocation. DuelSessionState is large (above 200 KB):
 * keep it in static or heap memory.
 */
#ifndef DUEL_BOARD_H
#define DUEL_BOARD_H

#include <stdint.h>

#include "../execution/actions/duel_actions.h"
#include "../execution/pending/duel_advance.h"
#include "../execution/rng/duel_rng.h"
#include "../execution/turn/duel_turn.h"
#include "../rules/chain-model/duel_chain.h"
#include "../rules/simultaneous/duel_order.h"
#include "../rules/targets/duel_targets.h"
#include "../state/ids/duel_ids.h"
#include "../state/teams/duel_teams.h"
#include "../state/zones/duel_zones.h"
#include "../status/copy/duel_copy.h"
#include "../status/model/duel_status.h"
#include "../status/time/duel_time.h"
#include "../summon/history/duel_history.h"
#include "../summon/ordinary/duel_ordinary.h"
#include "duel_effect.h"

#define BOARD_SIDES 2u
#define BOARD_NOBODY 2u /* `winner` while the duel runs, and for a draw */
#define BOARD_LP_MAX 99999999
#define BOARD_EVENT_ROOM                                                                           \
    32u /* free journal events required before an action is accepted; one action writes fewer */

/* Printed facts of a card. The host supplies them; the board never guesses one. */
typedef struct CardFacts {
    uint8_t is_monster;
    uint8_t special_only; /* no ordinary summon, and no revival before a proper summon */
    uint32_t level;       /* 1..12 for a monster */
    int32_t atk;
    int32_t def;
    EffectPlan effect;
    /* While this monster is on the field, cards of `redirect_who` that would go to the zone
     * `redirect_from` go to `redirect_to` instead (ZoneKind numbers). */
    uint8_t redirects;
    uint8_t redirect_who; /* an EffectSide */
    uint8_t redirect_from;
    uint8_t redirect_to;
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
    BOARD_ACTION_SUMMON_DEFENSE = 5, /* like BOARD_ACTION_SUMMON, in face-up defense position */
    BOARD_ACTION_SET = 6,            /* param: Spell or Trap card of the hand, 0 */
    BOARD_ACTION_ACTIVATE = 7,       /* param: card, 0. Targets and discards are asked afterwards */
    BOARD_ACTION_PASS = 8,           /* no response, or no optional trigger */
    BOARD_ACTION_CHOOSE = 9,         /* param: one target or one card to discard, 0 */
    BOARD_ACTION_ORDER = 10 /* param: order of the triggers, 4 bits each from the lowest; 0 */
} BoardActionKind;

/* What the open decision asks. */
typedef enum BoardQuestion {
    BOARD_ASK_ACTION = 0, /* the turn player: summon, set, activate, attack, next phase, end */
    BOARD_ASK_RESPONSE,   /* activate a fast effect, or pass */
    BOARD_ASK_TRIGGER,    /* activate the optional trigger effect `queue[0]`, or pass */
    BOARD_ASK_TARGET,     /* choose one target */
    BOARD_ASK_DISCARD,    /* choose one card of the own hand */
    BOARD_ASK_ORDER       /* order the simultaneous triggers of one side */
} BoardQuestion;

/* The event that both sides may answer. */
typedef enum BoardWindow {
    BOARD_WINDOW_NONE = 0,
    BOARD_WINDOW_SUMMON,
    BOARD_WINDOW_ATTACK
} BoardWindow;

typedef enum BoardFinish {
    BOARD_RUNNING = 0,
    BOARD_WON_BY_LIFE_POINTS,
    BOARD_WON_BY_DECK_OUT,
    BOARD_TURN_LIMIT
} BoardFinish;

#define BOARD_TRIGGERS_MAX 64u

/* An activation whose targets and discards are being chosen. Nothing is paid or moved before all of
 * them are known. */
typedef struct BoardActivation {
    uint8_t active;
    uint8_t side;
    uint8_t trigger;
    CardRef card;
    uint32_t target_count;
    DeclaredTarget target[EFFECT_MAX_TARGETS];
    uint32_t discard_count;
    InstanceId discard[EFFECT_MAX_DISCARD];
} BoardActivation;

/* What a chain link needs to resolve besides the entry of the chain itself. */
typedef struct BoardLink {
    CardRef card;
    uint8_t negated; /* set and read while the chain resolves, never between steps */
    uint32_t target_count;
    DeclaredTarget target[EFFECT_MAX_TARGETS];
} BoardLink;

typedef struct BoardTrigger {
    PendingTrigger pending; /* key = instance id */
    CardRef card;
} BoardTrigger;

typedef struct BoardChain {
    uint8_t question;   /* a BoardQuestion; meaningful while a decision is open */
    uint8_t asked_side; /* the side that answers it */
    uint8_t window;     /* a BoardWindow */
    uint8_t window_side;
    CardRef window_card;
    CardRef attack_target; /* instance 0 = direct attack */
    uint32_t attack_slot;
    uint8_t priority; /* the side asked next for a response */
    uint8_t passes;   /* passes in a row; two close the window or start the resolution */
    BoardActivation act;
    Chain chain;
    BoardLink link[CHAIN_MAX_LINKS]; /* parallel to chain.link */
    uint32_t waiting_count;          /* triggers that wait for the next window, by arrival */
    BoardTrigger waiting[BOARD_TRIGGERS_MAX];
    uint32_t next_arrival;
    uint8_t ordered[ORDER_SEGMENTS];   /* 1: that side has chosen */
    uint32_t order_of[ORDER_SEGMENTS]; /* the chosen order, packed as in BOARD_ACTION_ORDER */
    uint32_t queue_count;              /* ordered triggers that go on the chain one by one */
    BoardTrigger queue[ORDER_SEGMENTS * ORDER_SEG_MAX];
} BoardChain;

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
    uint8_t face_down[IDS_MAX_INSTANCES];      /* 1 = set Spell or Trap card */
    uint32_t set_turn[IDS_MAX_INSTANCES];      /* turn it was set, 0 = not set */
    uint32_t used_turn[IDS_MAX_INSTANCES];     /* turn of the last ignition effect, 0 = never */
    TurnState turn;                            /* turn.player is a side */
    uint8_t phase_entered; /* 1 once the entry of turn.phase has been processed */
    OrdinaryState ordinary;
    IdSequence decisions;
    SummonHistory summons;
    StatusStore statuses;
    Schedule schedule;
    EffectBook effects;
    BoardChain fx;  /* activations, windows, chain and triggers */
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
    BOARD_UNKNOWN_CARD, /* the catalog does not know a definition, or its effect plan is not valid
                         */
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
