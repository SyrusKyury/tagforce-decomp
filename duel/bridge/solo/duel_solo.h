/* A complete solo duel, played locally from the shuffle to a result, with both sides chosen by the baseline AI.
 *
 * "Solo" here means one duel between two players with no Tag partner (the Tag Duel is W12-L). The rules are a SYNTHETIC SUBSET, not
 * TF1's: engineering stand-ins that let the real layers run together (zones, the legal action list, the AI chooser, duel_submit, the
 * journal, the recorded random generator and the damage step) until somebody wins. Nothing here is compared with the original:
 *   - each player owns SOLO_DECK_SIZE monsters (instance ids 1..N for player 0, N+1..2N for player 1); a card's ATK and DEF come from
 *     a fixed formula of its id (no tribute: every card may be normal summoned);
 *   - the decks are shuffled with the duel generator, one recorded draw per swap; no other random draw exists. The AI choosers use
 *     their OWN generators (seeded from `ai_seed`), so they never touch the duel's cursor;
 *   - both players start with SOLO_START_LP life points and draw SOLO_HAND_SIZE cards; the first player does not draw on turn 1;
 *   - a turn: draw (an empty deck loses the duel), main phase (one normal summon in attack or defense position), battle phase from
 *     turn 2 (each monster in attack position may attack once, a monster of the opponent or directly when the opponent has none),
 *     end of turn. Every choice is a decision: the rules layer states the legal choices as a DecisionRequest, `legal_build` makes the
 *     list for the deciding player, the AI picks an index, `legal_to_action` maps it back and `duel_submit` commits it;
 *   - battle uses duel_damage (values read once at the calculation); a destroyed monster goes to its owner's graveyard;
 *   - the duel ends when a player's life points reach 0, when a player cannot draw, or after `max_turns` turns (a draw).
 * Unknown U-W12K-1: the real TF1 summon, tribute, set, position-change, spell/trap and chain rules are not modelled here; the part
 * shows that the reconstructed layers compose into a finished duel, not that the duel is TF1's.
 * Journal kinds written here are local codes (SOLO_EV_*) next to the generic ones of the layers below (decision 0, rng 2); their
 * mapping to the trace kinds table belongs to the bridge translation and is not done here.
 *
 * Determinism: the same SoloConfig always gives the same journal, digest, legal-action digest, RNG cursor and result.
 * Threading: one duel; not thread safe. No allocation. SoloDuel is large (about 150 KB): keep it static or on the heap.
 */
#ifndef DUEL_SOLO_H
#define DUEL_SOLO_H

#include <stdint.h>

#include "../../ai/baseline/ai_baseline.h"
#include "../../core/execution/actions/duel_actions.h"
#include "../../core/execution/rng-cursor/duel_rngrec.h"
#include "../../core/rules/damage/duel_damage.h"
#include "../../core/state/zones/duel_zones.h"

#define SOLO_DECK_SIZE 20u
#define SOLO_HAND_SIZE 5u
#define SOLO_START_LP 8000
#define SOLO_MAX_TURNS_LIMIT 200u

/* Journal kinds written by this layer. */
#define SOLO_EV_TURN 30u        /* value0 = turn, value1 = player */
#define SOLO_EV_DRAW 31u        /* value0 = instance, value1 = player */
#define SOLO_EV_SUMMON 32u      /* value0 = instance, value1 = slot | position << 8 */
#define SOLO_EV_ATTACK 33u      /* value0 = attacker instance, value1 = target instance (0 for a direct attack) */
#define SOLO_EV_DAMAGE 34u      /* value0 = amount, value1 = life points left (actor = the player who lost them) */
#define SOLO_EV_DESTROY 35u     /* value0 = instance, value1 = player */
#define SOLO_EV_RESULT 36u      /* value0 = winner (0, 1) or 2 for a draw, value1 = SoloReason */

/* Choice kinds of the decisions. */
#define SOLO_CH_SUMMON_ATK 1u   /* instance = hand card, amount = free monster slot */
#define SOLO_CH_SUMMON_DEF 2u
#define SOLO_CH_ATTACK 3u       /* instance = attacker, amount = target slot + 1, or 0 for a direct attack */

typedef enum SoloPosition { SOLO_POS_ATTACK = 1, SOLO_POS_DEFENSE = 2 } SoloPosition;

typedef enum SoloReason {
    SOLO_REASON_LIFE_POINTS = 1,
    SOLO_REASON_DECK_OUT,
    SOLO_REASON_TURN_LIMIT
} SoloReason;

typedef enum SoloStatus {
    SOLO_OK = 0,
    SOLO_INVALID_ARGUMENT,
    SOLO_ENGINE_ERROR       /* a lower layer refused: the duel stopped, the journal holds what happened */
} SoloStatus;

typedef struct SoloConfig {
    uint64_t seed;              /* the duel generator */
    uint64_t ai_seed[2];        /* each AI's own generator */
    uint32_t max_turns;         /* 1..SOLO_MAX_TURNS_LIMIT */
    uint32_t first_ai_only;     /* 1: both AIs use ai_choose_first (no randomness at all); 0: ai_choose_seeded */
} SoloConfig;

typedef struct SoloResult {
    uint32_t winner;            /* 0, 1, or 2 for a draw */
    uint32_t reason;            /* a SoloReason */
    uint32_t turns;
    uint32_t decisions;
    uint32_t events;            /* journal events */
    uint32_t digest;            /* FNV-1a of the journal (turn_digest) */
    uint32_t legal_digest;      /* FNV-1a over every legal list shown to a player, in order */
    uint32_t rng_cursor;        /* the duel generator's cursor at the end */
    int32_t lp[2];
} SoloResult;

typedef struct SoloDuel {
    DuelCore core;
    ZoneTable zones;
    DuelRng rng;
    DuelRng ai_rng[2];
    int32_t lp[2];
    int32_t atk[IDS_MAX_INSTANCES + 1u];
    int32_t def[IDS_MAX_INSTANCES + 1u];
    uint8_t position[IDS_MAX_INSTANCES + 1u];
    uint8_t attacked[IDS_MAX_INSTANCES + 1u];
    uint32_t next_decision;
    uint32_t decisions;
    uint32_t legal_digest;
    uint32_t first_ai_only;
    uint32_t summoned;          /* 1 once the turn player has normal summoned this turn */
    uint32_t over;              /* 1 once the duel has a result */
    uint32_t winner;
    uint32_t reason;
} SoloDuel;

SoloStatus solo_play(SoloDuel *duel, const SoloConfig *config, SoloResult *result);

/* The synthetic card values, exposed so tests can check the formula. */
int32_t solo_card_atk(uint32_t instance);
int32_t solo_card_def(uint32_t instance);

#endif
