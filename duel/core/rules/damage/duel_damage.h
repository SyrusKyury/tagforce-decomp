/* The damage step and the damage calculation.
 *
 * Steps, in order: DS_START, DS_BEFORE_CALC, DS_CALC, DS_AFTER_CALC, DS_END, then DS_DONE. Responses are possible at START,
 * BEFORE_CALC, AFTER_CALC and END (dmg_window_open is 1 there); the calculation itself is not a window (engineering default,
 * unknown U-W09H-1: TF1's response windows inside the damage step are not verified).
 * The effective values are READ ONCE, when the step advances into DS_CALC: dmg_advance takes the current effective attacker ATK
 * and the current effective target value (ATK or DEF) at that moment. Changes made in the earlier windows are therefore in the
 * result, changes after the calculation are not. The outcome is computed from the frozen numbers:
 *   target in attack position  atk > value: target destroyed, damage = atk - value to the target's controller;
 *                              atk < value: attacker destroyed, damage = value - atk to the attacker's controller;
 *                              equal: both destroyed when the value is above 0, nobody at 0 against 0; no damage
 *                              (static evidence: src/libduel_eng/battle_calc.c, duel_088482F8, `D->defending == 0 && av > 0`);
 *   target in defense position atk > value: target destroyed, no damage; atk < value: attacker's controller takes value - atk,
 *                              nobody is destroyed; equal: nothing;
 *   direct attack              the attacker's ATK is the damage to the defending player.
 * "Destroyed" is a verdict, not a movement: the card may stay on the field until a later checkpoint, so nothing is moved here.
 * Unknown U-W09H-2: first-strike and flip effects are not modelled. Piercing is not modelled either, but its card list and
 * conditions can be read in the same function of battle_calc.c.
 *
 * Threading: one battle at a time; not thread safe. No allocation.
 */
#ifndef DUEL_DAMAGE_H
#define DUEL_DAMAGE_H

#include <stdint.h>

typedef enum DamageStep { DS_START = 1, DS_BEFORE_CALC, DS_CALC, DS_AFTER_CALC, DS_END, DS_DONE } DamageStep;
typedef enum TargetMode { TARGET_ATTACK = 1, TARGET_DEFENSE, TARGET_DIRECT } TargetMode;

typedef struct DamageOutcome {
    uint8_t attacker_destroyed;
    uint8_t target_destroyed;
    uint32_t damage;            /* life points lost by `damaged_player` */
    uint8_t damaged_player;     /* meaningful when damage > 0 */
} DamageOutcome;

typedef struct DamageStepState {
    DamageStep step;
    uint8_t attacker_player;
    uint8_t target_player;
    TargetMode mode;
    int32_t frozen_atk;         /* values read at the calculation */
    int32_t frozen_value;
    uint8_t calculated;
    DamageOutcome outcome;
} DamageStepState;

typedef enum DamageStatus { DMG_OK = 0, DMG_INVALID_ARGUMENT, DMG_BAD_STATE } DamageStatus;

/* Starts at DS_START. The two players must differ. */
DamageStatus dmg_begin(DamageStepState *d, uint8_t attacker_player, uint8_t target_player, TargetMode mode);

/* Moves to the next step. When the next step is DS_CALC the effective values are read from `atk_now` and `value_now` (both >= 0;
 * `value_now` is ignored for a direct attack and should be 0). Otherwise they are ignored. */
DamageStatus dmg_advance(DamageStepState *d, int32_t atk_now, int32_t value_now);

/* 1 when responses can be made in the current step. */
int dmg_window_open(const DamageStepState *d);

/* The outcome, available from DS_AFTER_CALC on. */
DamageStatus dmg_outcome(const DamageStepState *d, DamageOutcome *out);

#endif
