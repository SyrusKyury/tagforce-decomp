/* A complete Tag Duel played locally: four players in two teams, with a partner rotation at every turn of a team.
 *
 * Seats follow the legacy duel manager (teams.h): team 0 is players 0 and 2, team 1 is players 1 and 3. Turns alternate between the
 * teams; inside a team the PARTICIPANT alternates too: on the n-th turn of a team (n = 0, 1, 2 ...) the participant is the team's
 * member number n mod 2. The rest follows the same synthetic subset as the solo duel (duel_solo.h): one normal summon per turn, battle
 * from turn 2, duel_damage for the calculation, every choice made through legal_build, the baseline AI and duel_submit.
 * What is specific to Tag, and kept in separate fields as the specification asks ("never derive an opponent by subtracting an id"):
 *   - the CHOOSER and the current PARTICIPANT are the same player (the team member whose turn slot it is) and the only one whose hand
 *     and deck are used; the partner's hand stays private and never appears in a choice;
 *   - a monster on the field is controlled by the player who summoned it, but any member of the acting team may attack with it: the
 *     chooser is then not the controller (counted in `partner_attacks`). Targets are the monsters of both opposing players;
 *   - life points are per TEAM (assumption A1), not per player; an attack on a team lowers the team's life points;
 *   - a participant who cannot draw loses the duel for the team (assumption A2); the turn limit is decided by team life points;
 *   - every decision is checked with teams_roles_validate: chooser, participant, controller, affected player and affected team.
 * Unknown U-W12L-1 (Q01 of the specification stays open): which private and shared resources TF1 really changes at a partner rotation
 * (shared or separate fields, life points, graveyards, usage limits) is NOT verified. A1, A2 and the field sharing above are engineering
 * stand-ins; the part shows that the reconstructed layers compose for four players, and that Tag promotion stays blocked on evidence.
 *
 * Determinism: the same TagConfig gives the same journal, legal-action digest, RNG cursor and result.
 * Threading: one duel; not thread safe. No allocation. TagDuel is large (about 190 KB): keep it static or on the heap.
 */
#ifndef DUEL_TAG_H
#define DUEL_TAG_H

#include <stdint.h>

#include "../../ai/baseline/ai_baseline.h"
#include "../../core/execution/actions/duel_actions.h"
#include "../../core/execution/rng-cursor/duel_rngrec.h"
#include "../../core/rules/damage/duel_damage.h"
#include "../../core/state/teams/duel_teams.h"
#include "../../core/state/zones/duel_zones.h"

#define TAG_PLAYERS 4u
#define TAG_DECK_SIZE 20u
#define TAG_HAND_SIZE 5u
#define TAG_START_LP 8000
#define TAG_MAX_TURNS_LIMIT 200u
#define TAG_INSTANCES (TAG_PLAYERS * TAG_DECK_SIZE)

#define TAG_EV_TURN 40u         /* actor = participant, value0 = turn, value1 = team */
#define TAG_EV_ROTATE 41u       /* actor = new participant, value0 = turn, value1 = previous participant */
#define TAG_EV_DRAW 42u         /* actor = participant, value0 = instance */
#define TAG_EV_SUMMON 43u       /* value0 = instance, value1 = slot | position << 8 */
#define TAG_EV_ATTACK 44u       /* value0 = attacker instance, value1 = target instance (0 direct); actor = chooser */
#define TAG_EV_DAMAGE 45u       /* actor = chooser, value0 = amount, value1 = team | life points left << 8 */
#define TAG_EV_DESTROY 46u      /* actor = owner, value0 = instance */
#define TAG_EV_RESULT 47u       /* value0 = winning team (0, 1) or 2 for a draw, value1 = TagReason */

#define TAG_CH_SUMMON_ATK 1u    /* instance = a card in the participant's hand, amount = free slot of the participant */
#define TAG_CH_SUMMON_DEF 2u
#define TAG_CH_ATTACK 3u        /* instance = attacker of the team, amount = target instance, or 0 for a direct attack */

typedef enum TagReason { TAG_REASON_LIFE_POINTS = 1, TAG_REASON_DECK_OUT, TAG_REASON_TURN_LIMIT } TagReason;

typedef enum TagStatus {
    TAG_OK = 0,
    TAG_INVALID_ARGUMENT,
    TAG_ENGINE_ERROR
} TagStatus;

typedef struct TagConfig {
    uint64_t seed;
    uint64_t ai_seed[TAG_PLAYERS];
    uint32_t max_turns;         /* 1..TAG_MAX_TURNS_LIMIT */
    uint32_t first_ai_only;
} TagConfig;

typedef struct TagResult {
    uint32_t winner;            /* team 0 or 1, 2 for a draw */
    uint32_t reason;
    uint32_t turns;
    uint32_t decisions;
    uint32_t events;
    uint32_t digest;
    uint32_t legal_digest;
    uint32_t rng_cursor;
    uint32_t rotations;         /* partner rotations that happened */
    uint32_t partner_attacks;   /* attacks where the chooser did not control the attacker */
    uint32_t foreign_hand_choices;  /* choices naming a card outside the participant's hand: must be 0 */
    uint32_t role_errors;       /* decisions whose roles teams_roles_validate refused: must be 0 */
    int32_t team_lp[TEAMS_COUNT];
} TagResult;

typedef struct TagDuel {
    DuelCore core;
    ZoneTable zones;
    TeamLayout layout;
    DuelRng rng;
    DuelRng ai_rng[TAG_PLAYERS];
    int32_t team_lp[TEAMS_COUNT];
    int32_t atk[TAG_INSTANCES + 1u];
    int32_t def[TAG_INSTANCES + 1u];
    uint8_t position[TAG_INSTANCES + 1u];
    uint8_t attacked[TAG_INSTANCES + 1u];
    uint32_t next_decision;
    uint32_t decisions;
    uint32_t legal_digest;
    uint32_t first_ai_only;
    uint32_t summoned;
    uint32_t over;
    uint32_t winner;
    uint32_t reason;
    uint32_t rotations;
    uint32_t partner_attacks;
    uint32_t foreign_hand_choices;
    uint32_t role_errors;
} TagDuel;

TagStatus tag_play(TagDuel *duel, const TagConfig *config, TagResult *result);

/* The participant of `turn` (1-based): the member of the acting team chosen by that team's turn count. */
uint32_t tag_participant(uint32_t turn);

/* The player who owns (summoned or was dealt) an instance. */
uint32_t tag_owner(uint32_t instance);

#endif
