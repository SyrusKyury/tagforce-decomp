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
 * What runs: shuffle, opening hands, draw, phases, ordinary summon with tributes, set monsters, flip
 * summon, position changes, fusion, ritual and direct special summons, Spell and Trap cards that are
 * spent or stay (continuous, equip, field), activations with costs and targets, chains, trigger and
 * continuous effects, attacks, life points, victory. An illegal action is refused before it reaches
 * the journal and the decision stays open. Every step is atomic over journal, generator AND board.
 *
 * Effects are data (duel_effect.h). An activation asks for its targets, tributes and discards, and
 * only then pays and joins the chain. After an attack, a summon or an activation each side may
 * answer with a fast effect; two passes in a row close the window or resolve the chain, newest link
 * first. A link may ask for more cards while it resolves (a search, a fusion monster and its
 * materials). A side that has no legal answer is not asked. Triggers wait until the chain is over,
 * their sides order them, and they start the next chain. An attack whose target left the field does
 * not count: the attacker may attack again. If the attacker left, the attack ends.
 *
 * Continuous effects are never stored: board_stats and board_passives read them from the face-up
 * cards every time, so nothing has to be undone when a card leaves. A Spell or Trap effect does not
 * reach a monster that is unaffected by it, at resolution and as a continuous effect alike; the
 * activation stays legal (reference/knowledge, R6.28 to R6.31).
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
 * U-BOARD-7 the hand limit at the end of a turn was not found, so there is none.
 * U-BOARD-8 targets are chosen before the cards that pay, and the cost is paid when both are known;
 * U-BOARD-10 when several replacements fit one movement the first by field position applies.
 * The original also has wins by card effects (reasons 3 to 8 of duel_0884D050): not modelled.
 * U-BOARD-11 a monster changes position once per turn, not in the turn it arrived or attacked;
 * U-BOARD-12 an effect turns a set monster up in defense position; fusion materials come from the
 * hand and the field; the original fills the center zone first (duel_zone_order), this board the
 * first free one.
 * Not in this layer yet: unions, responses at the end of a phase, set field cards, and what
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
#include "../summon/solver/duel_solver.h"
#include "duel_effect.h"

#define BOARD_SIDES 2u
#define BOARD_NOBODY 2u /* `winner` while the duel runs, and for a draw */
#define BOARD_LP_MAX 99999999
#define BOARD_EVENT_ROOM                                                                           \
    32u /* free journal events required before an action is accepted; one action writes fewer */

#define CARD_EFFECTS_MAX 4u
#define CARD_AURAS_MAX 2u

/* A continuous effect that changes where cards go: while the card is face up on the field, cards of
 * `who` that would go to the zone `from` go to `to` instead (ZoneKind numbers). */
typedef struct CardRedirect {
    uint8_t active;
    uint8_t who; /* an EffectSide */
    uint8_t from;
    uint8_t to;
} CardRedirect;

/* How a monster can be summoned besides the ordinary summon. */
typedef enum CardRecipeKind {
    CARD_RECIPE_NONE = 0,
    CARD_RECIPE_FUSION, /* extra deck; by EFFECT_OP_FUSION_SUMMON, and directly when `contact` */
    CARD_RECIPE_RITUAL, /* by EFFECT_OP_RITUAL_SUMMON; tributes with at least its level in total */
    CARD_RECIPE_SPECIAL /* directly from the hand, by using the materials */
} CardRecipeKind;

typedef struct CardMaterial {
    uint8_t count;
    uint32_t definition;       /* 0 = any card the constraint accepts */
    SlotConstraint constraint; /* `location_mask` 0 = the usual place of the recipe */
} CardMaterial;

/* When a CARD_RECIPE_SPECIAL is possible. With a condition it may have no materials at all. */
typedef enum CardWayWhen {
    CARD_WAY_ALWAYS = 0,
    CARD_WAY_NO_OWN_MONSTER,
    CARD_WAY_ONLY_THEIR_MONSTERS, /* the opponent has one, the player none */
    CARD_WAY_TOON_WORLD           /* never: that card is only in the original game */
} CardWayWhen;

typedef struct CardRecipe {
    uint8_t kind;    /* a CardRecipeKind */
    uint8_t consume; /* a ProcConsume, for the direct summons */
    uint8_t contact; /* fusion only: 1 = direct summon with materials of the own field */
    uint8_t slot_count;
    uint8_t when; /* a CardWayWhen */
    CardMaterial slot[PROC_MAX_SLOTS];
} CardRecipe;

/* Printed facts of a card. The host supplies them; the board never guesses one. */
typedef struct CardFacts {
    uint8_t is_monster;
    uint8_t special_only; /* no ordinary summon, and no revival before a proper summon */
    uint8_t exclusive;    /* no effect may summon it, not even after a proper summon */
    uint8_t no_ordinary;  /* no ordinary summon and no set; effects may summon it freely */
    uint8_t race;         /* codes of duel/import/map/map_card.py; 0 for a Spell or Trap card */
    uint8_t attribute;
    uint32_t level; /* 1..12 for a monster */
    int32_t atk;
    int32_t def;
    uint32_t archetypes; /* one bit each; the catalog gives them their meaning */
    uint8_t effect_count;
    uint8_t aura_count;
    EffectPlan effect[CARD_EFFECTS_MAX]; /* a Spell or Trap card: the first is its activation */
    EffectAura aura[CARD_AURAS_MAX];
    CardRedirect redirect;
    CardRecipe recipe;
} CardFacts;

/* Returns 0 and fills `out`, or nonzero for an unknown definition. Must be pure. */
typedef int (*CardFactsFn)(const void *catalog, DefinitionId definition, CardFacts *out);

struct DuelSessionState;

/* What a scripted effect is told. `event_card` is 0 when there was no event or no subject. */
typedef struct EffectCall {
    InstanceId card;
    DefinitionId definition;
    uint8_t effect; /* index in CardFacts.effect, or in CardFacts.aura */
    uint8_t side;   /* the side that uses the effect */
    InstanceId event_card;
    uint8_t event_side;
    uint32_t target_count;
    InstanceId target[EFFECT_MAX_TARGETS];
    uint32_t pick_count;
    InstanceId pick[EFFECT_MAX_TARGETS];
} EffectCall;

typedef struct ProposedOp {
    EffectOp op; /* `on` is not used */
    uint32_t card_count;
    InstanceId card[2u * EFFECT_MAX_TARGETS + 1u];
} ProposedOp;

typedef struct EffectProposal {
    uint32_t count;
    ProposedOp op[EFFECT_MAX_PROPOSED];
} EffectProposal;

/* Hooks for scripted effects. All are pure functions of the session: same state, same answer. They
 * get a card only from the call or from queries, and change nothing: the board applies what they
 * propose, and refuses an operation on a card that is neither a target, a pick nor the source. */
typedef struct EffectHooks {
    int (*condition)(const void *data, const struct DuelSessionState *s, const EffectCall *call);
    /* nonzero = the script failed: the link ends without any operation */
    int (*resolve)(const void *data, const struct DuelSessionState *s, const EffectCall *call,
                   EffectProposal *out);
    /* the change an aura makes now; nonzero = failed, no change */
    int (*aura)(const void *data, const struct DuelSessionState *s, const EffectCall *call,
                int32_t *atk, int32_t *def);
} EffectHooks;

typedef struct CardCatalog {
    CardFactsFn facts;
    const void *data;
    uint64_t identity; /* names the exact catalog contents; a checkpoint restores only with the same
                          one */
    EffectHooks hooks; /* needed only by catalogs with scripted effects */
} CardCatalog;

typedef enum BoardActionKind {
    BOARD_ACTION_SUMMON =
        1, /* param: hand instance, bit mask of the own monster slots to tribute */
    BOARD_ACTION_ATTACK =
        2, /* param: attacking instance, target instance or 0 for a direct attack */
    BOARD_ACTION_NEXT_PHASE = 3,
    BOARD_ACTION_END_TURN = 4,
    BOARD_ACTION_SET_MONSTER = 5, /* like BOARD_ACTION_SUMMON, face down in defense position */
    BOARD_ACTION_SET = 6,         /* param: Spell or Trap card of the hand, 0 */
    BOARD_ACTION_ACTIVATE = 7,  /* param: card, index of its effect. Choices are asked afterwards */
    BOARD_ACTION_PASS = 8,      /* no response, or no optional trigger */
    BOARD_ACTION_CHOOSE = 9,    /* param: one card, 0 */
    BOARD_ACTION_ORDER = 10,    /* param: order of the triggers, 4 bits each from the lowest; 0 */
    BOARD_ACTION_POSITION = 11, /* param: own monster, 0. A face-down one is flip summoned */
    BOARD_ACTION_SPECIAL = 12   /* param: monster with a direct procedure, 0. Materials follow */
} BoardActionKind;

/* What the open decision asks. */
typedef enum BoardQuestion {
    BOARD_ASK_ACTION = 0, /* the turn player: any action that starts something */
    BOARD_ASK_RESPONSE,   /* activate a fast effect, or pass */
    BOARD_ASK_TRIGGER,    /* activate the optional trigger effect `queue[0]`, or pass */
    BOARD_ASK_ORDER,      /* order the simultaneous triggers of one side */
    BOARD_ASK_TARGET,     /* from here on: choose one card */
    BOARD_ASK_TRIBUTE,    /* a monster of the own side, as a cost */
    BOARD_ASK_DISCARD,    /* a card of the own hand, as a cost */
    BOARD_ASK_PICK,       /* a card the resolving effect works on */
    BOARD_ASK_MATERIAL    /* a material or tribute of the summon that is being made */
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

/* An activation whose targets and costs are being chosen. Nothing is paid or moved before all of
 * them are known. */
typedef struct BoardActivation {
    uint8_t active;
    uint8_t side;
    uint8_t trigger;
    uint8_t effect; /* index in CardFacts.effect */
    CardRef card;
    InstanceId event_card;
    uint8_t event_side;
    uint32_t target_count;
    DeclaredTarget target[EFFECT_MAX_TARGETS];
    uint32_t tribute_count;
    InstanceId tribute[EFFECT_MAX_COST_CARDS];
    uint32_t discard_count;
    InstanceId discard[EFFECT_MAX_COST_CARDS];
} BoardActivation;

/* What a chain link needs to resolve besides the entry of the chain itself. */
typedef struct BoardLink {
    CardRef card;
    uint8_t effect;
    uint8_t negated;
    uint8_t stays; /* the card stays on the field after the chain */
    InstanceId event_card;
    uint8_t event_side;
    uint32_t target_count;
    DeclaredTarget target[EFFECT_MAX_TARGETS];
} BoardLink;

typedef struct BoardTrigger {
    PendingTrigger pending; /* key = instance id * CARD_EFFECTS_MAX + effect index */
    CardRef card;
    InstanceId event_card;
    uint8_t event_side;
} BoardTrigger;

/* The choices of the link that is resolving. */
typedef struct BoardPicks {
    uint32_t count;
    DeclaredTarget card[EFFECT_MAX_TARGETS];
} BoardPicks;

typedef enum BoardSummonKind {
    BOARD_SUMMON_NONE = 0,
    BOARD_SUMMON_FUSION, /* inside a resolving link */
    BOARD_SUMMON_RITUAL, /* inside a resolving link */
    BOARD_SUMMON_SPECIAL,
    BOARD_SUMMON_CONTACT
} BoardSummonKind;

/* A summon whose materials are being chosen. */
typedef struct BoardSummon {
    uint8_t kind; /* a BoardSummonKind */
    uint8_t side;
    CardRef monster;
    uint32_t count;
    InstanceId material[SOLVER_MAX_POSITIONS];
} BoardSummon;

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
    BoardSummon summon;
    Chain chain;                     /* RESOLVING between steps only while a choice is open */
    uint32_t link_count;             /* links of this chain, also those that already resolved */
    BoardLink link[CHAIN_MAX_LINKS]; /* parallel to chain.link */
    BoardPicks pick;
    uint32_t waiting_count; /* triggers that wait for the next window, by arrival */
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
    uint8_t attacks[IDS_MAX_INSTANCES];        /* attacks in `attacked_turn` */
    uint8_t in_defense[IDS_MAX_INSTANCES];     /* 1 = in defense position; 0 off the field */
    uint8_t face_down[IDS_MAX_INSTANCES];      /* 1 = set card */
    uint32_t set_turn[IDS_MAX_INSTANCES];      /* turn a Spell or Trap card was set, 0 = not set */
    uint32_t position_turn[IDS_MAX_INSTANCES]; /* turn a monster arrived or last changed position */
    uint32_t used_turn[IDS_MAX_INSTANCES];     /* turn of the bits in `used_effects` */
    uint8_t used_effects[IDS_MAX_INSTANCES];   /* once-per-turn effects used, one bit each */
    uint32_t equipped_to[IDS_MAX_INSTANCES];   /* instance this equip card is attached to, or 0 */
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
    BoardDeck deck[TEAMS_MAX_PLAYERS];  /* one per seat */
    BoardDeck extra[TEAMS_MAX_PLAYERS]; /* fusion monsters; may be empty */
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

/* Every action board_submit would accept for the open decision, in a fixed order. For BOARD_ASK_ORDER
 * only the order of arrival is listed: see board_order_triggers. `*count` is how many there are, even
 * when only `capacity` of them fit. */
void board_list_actions(const DuelSessionState *s, Action *out, uint32_t capacity, uint32_t *count);

/* The cards whose triggers the open BOARD_ASK_ORDER is about, by arrival; 0 for another question.
 * Position k of BOARD_ACTION_ORDER names one of them. */
uint32_t board_order_triggers(const DuelSessionState *s, InstanceId out[ORDER_SEG_MAX]);

/* The seat that plays for `side` in the current turn. */
uint8_t board_active_seat(const DuelBoard *board, uint8_t side);

/* The zone of `kind` that belongs to `seat`: its own hand, deck and extra deck; its side's field,
 * graveyard and banished pile. */
ZoneId board_zone(const DuelBoard *board, uint8_t seat, ZoneKind kind);

/* The ATK and DEF of a monster now: printed values, statuses and continuous effects, never below 0.
 * For a card that is not on the field: the printed values. */
int board_stats(const DuelSessionState *s, InstanceId card, int32_t *atk, int32_t *def);

/* The EFFECT_PASSIVE_* rules that hold for a monster of the field. */
uint32_t board_passives(const DuelSessionState *s, InstanceId card);

/* Whether `card` passes `filter`; `source` is the card that asks. `printed` ignores
 * everything that changed the values. */
int board_passes_filter(const DuelSessionState *s, InstanceId source, const EffectFilter *filter,
                        InstanceId card, int printed);

/* Whether `seat` may know what `card` is: open cards, the own hand and extra deck, and the set
 * cards of the own side. Nobody knows a deck. */
int board_can_see(const DuelBoard *board, uint8_t seat, InstanceId card);

/* Whether the facts of a card are complete and do not contradict each other. */
int board_card_valid(const CardFacts *facts);

/* Everything that must hold between steps, across all parts of the board. */
int board_invariant_holds(const DuelSessionState *s);

#endif
