/* One attack, from declaration to its result.
 *
 * Flow: battle_declare records the attacker, the two players, the mode (attack position, defense position or direct) and, for a
 * monster target, the target as a held reference with the place it was chosen at (the W09-F target set, policy ALL).
 * battle_begin_damage rechecks that target right before the damage step: if the card left or was replaced by another card in the
 * slot, NO damage step runs and the state becomes B_TARGET_GONE with no damage; the attacker may then be given a new target (or
 * a direct attack when allowed) with battle_replay, a bounded number of times. The old target is never silently swapped for the
 * new occupant of its slot.
 * The attacker is held the same way: if it is no longer that incarnation in a monster zone of its player, the battle ends in
 * B_CANCELLED with no damage and nobody destroyed. There is no replay without an attacker.
 * battle_confirm repeats both checks inside the damage step. Call it after every response window before the calculation: a card that
 * left during START or BEFORE_CALC cancels the battle. After the calculation it changes nothing.
 * Unknown U-W09I-2: what TF1 does when a card leaves inside the damage step is not verified; no damage is the engineering default.
 * battle_step advances the damage step (see duel_damage). When it enters the calculation it calls the `read` callback exactly
 * once to get the CURRENT effective attacker ATK and target value, so an ATK change made in an earlier window counts and one made
 * afterwards does not. The result is available after the calculation.
 * Unknown U-W09I-1: replay rules (how many, direct attack after replay) are not verified for TF1; the bound is an engineering limit.
 *
 * Threading: one battle at a time; not thread safe. No allocation.
 */
#ifndef DUEL_BATTLE_H
#define DUEL_BATTLE_H

#include <stdint.h>

#include "../damage/duel_damage.h"
#include "../targets/duel_targets.h"

#define BATTLE_MAX_REPLAYS 4u

typedef enum BattleState { B_DECLARED = 1, B_DAMAGE, B_TARGET_GONE, B_FINISHED, B_CANCELLED } BattleState;

typedef int (*BattleReadFn)(void *user, int32_t *attacker_atk, int32_t *target_value);

typedef struct Battle {
    BattleState state;
    CardRef attacker;
    uint8_t attacker_player;
    uint8_t defender_player;
    TargetMode mode;
    TargetSet target;               /* empty for a direct attack */
    DamageStepState dmg;
    uint32_t replays;
    uint32_t reads;                 /* how many times the values were read (must end at 1 per damage step) */
} Battle;

typedef enum BattleStatus {
    BATTLE_OK = 0,
    BATTLE_INVALID_ARGUMENT,
    BATTLE_BAD_STATE,
    BATTLE_TARGET_GONE,             /* the target is no longer valid; no damage step */
    BATTLE_READ_FAILED,
    BATTLE_REPLAY_LIMIT,
    BATTLE_CANCELLED                /* the battle ended without damage because a participant left */
} BattleStatus;

/* For a direct attack `target` is ignored (zone/position too). */
BattleStatus battle_declare(Battle *b, CardRef attacker, uint8_t attacker_player, uint8_t defender_player, TargetMode mode,
                            CardRef target, ZoneId zone, uint32_t position);

BattleStatus battle_begin_damage(Battle *b, const IdsRegistry *ids, const ZoneTable *zones);

/* In B_DAMAGE before the calculation: BATTLE_OK, or BATTLE_CANCELLED when a participant left. BATTLE_OK after the calculation. */
BattleStatus battle_confirm(Battle *b, const IdsRegistry *ids, const ZoneTable *zones);

/* B_TARGET_GONE -> B_DECLARED with a new target or mode. */
BattleStatus battle_replay(Battle *b, TargetMode mode, CardRef target, ZoneId zone, uint32_t position);

/* One damage-step advance. `read` is called when this advance enters the calculation. */
BattleStatus battle_step(Battle *b, BattleReadFn read, void *user);

BattleStatus battle_result(const Battle *b, DamageOutcome *out);

#endif
