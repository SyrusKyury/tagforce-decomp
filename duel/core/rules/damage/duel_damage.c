#include "duel_damage.h"

#include <stddef.h>
#include <string.h>

DamageStatus dmg_begin(DamageStepState *d, uint8_t attacker_player, uint8_t target_player, TargetMode mode)
{
    if (d == NULL || attacker_player > 1u || target_player > 1u || attacker_player == target_player ||
        (mode != TARGET_ATTACK && mode != TARGET_DEFENSE && mode != TARGET_DIRECT)) {
        return DMG_INVALID_ARGUMENT;
    }
    memset(d, 0, sizeof *d);
    d->step = DS_START;
    d->attacker_player = attacker_player;
    d->target_player = target_player;
    d->mode = mode;
    return DMG_OK;
}

static void compute(DamageStepState *d)
{
    int32_t atk = d->frozen_atk, v = d->frozen_value;
    DamageOutcome *o = &d->outcome;
    memset(o, 0, sizeof *o);
    if (d->mode == TARGET_DIRECT) {
        o->damage = (uint32_t)atk;
        o->damaged_player = d->target_player;
    } else if (d->mode == TARGET_ATTACK) {
        if (atk > v) {
            o->target_destroyed = 1u;
            o->damage = (uint32_t)(atk - v);
            o->damaged_player = d->target_player;
        } else if (atk < v) {
            o->attacker_destroyed = 1u;
            o->damage = (uint32_t)(v - atk);
            o->damaged_player = d->attacker_player;
        } else if (atk > 0) {       /* a 0 against 0 battle destroys nobody */
            o->attacker_destroyed = 1u;
            o->target_destroyed = 1u;
        }
    } else {
        if (atk > v) {
            o->target_destroyed = 1u;
        } else if (atk < v) {
            o->damage = (uint32_t)(v - atk);
            o->damaged_player = d->attacker_player;
        }
    }
    d->calculated = 1u;
}

DamageStatus dmg_advance(DamageStepState *d, int32_t atk_now, int32_t value_now)
{
    if (d == NULL || atk_now < 0 || value_now < 0) {
        return DMG_INVALID_ARGUMENT;
    }
    if (d->step == DS_DONE) {
        return DMG_BAD_STATE;
    }
    DamageStep next = (DamageStep)((int)d->step + 1);
    if (next == DS_CALC) {
        d->frozen_atk = atk_now;
        d->frozen_value = d->mode == TARGET_DIRECT ? 0 : value_now;
        compute(d);
    }
    d->step = next;
    return DMG_OK;
}

int dmg_window_open(const DamageStepState *d)
{
    if (d == NULL) {
        return 0;
    }
    return d->step == DS_START || d->step == DS_BEFORE_CALC || d->step == DS_AFTER_CALC || d->step == DS_END;
}

DamageStatus dmg_outcome(const DamageStepState *d, DamageOutcome *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (d == NULL || out == NULL) {
        return DMG_INVALID_ARGUMENT;
    }
    if (!d->calculated || d->step < DS_AFTER_CALC) {
        return DMG_BAD_STATE;
    }
    *out = d->outcome;
    return DMG_OK;
}
