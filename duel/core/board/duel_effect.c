#include "duel_effect.h"

#include <stddef.h>

#include "../rules/targets/duel_targets.h"
#include "../rules/windows/duel_windows.h"

uint8_t effect_speed(uint8_t timing) {
    switch (timing) {
    case EFFECT_NORMAL_SPELL:
    case EFFECT_IGNITION:
    case EFFECT_TRIGGER:
        return 1u;
    case EFFECT_QUICK_SPELL:
    case EFFECT_TRAP:
        return 2u;
    case EFFECT_COUNTER_TRAP:
        return 3u;
    default:
        return 0u;
    }
}

int effect_is_spell_trap(uint8_t timing) {
    return timing >= EFFECT_NORMAL_SPELL && timing <= EFFECT_COUNTER_TRAP;
}

static int op_valid(const EffectPlan *plan, const EffectOp *op) {
    int from_graveyard =
        plan->pool == EFFECT_POOL_OWN_GRAVE_MONSTER || plan->pool == EFFECT_POOL_ANY_GRAVE_MONSTER;
    int from_field = plan->target_count > 0u && !from_graveyard;
    switch (op->kind) {
    case EFFECT_OP_DESTROY:
        return from_field;
    case EFFECT_OP_BANISH:
    case EFFECT_OP_RETURN_TO_HAND:
        return plan->target_count > 0u;
    case EFFECT_OP_SPECIAL_SUMMON:
        return plan->target_count > 0u && from_graveyard;
    case EFFECT_OP_CHANGE_ATK:
        return from_field && plan->pool != EFFECT_POOL_OPPONENT_SPELL_TRAP && op->amount != 0 &&
               op->amount >= -EFFECT_MAX_AMOUNT && op->amount <= EFFECT_MAX_AMOUNT;
    case EFFECT_OP_DESTROY_MONSTERS:
        return op->who <= EFFECT_BOTH;
    case EFFECT_OP_DAMAGE:
    case EFFECT_OP_GAIN_LP:
        return op->who <= EFFECT_OPPONENT && op->amount > 0 && op->amount <= EFFECT_MAX_AMOUNT;
    case EFFECT_OP_DRAW:
        return op->who <= EFFECT_OPPONENT && op->amount > 0 && op->amount <= 10;
    case EFFECT_OP_NEGATE:
        return plan->when == EFFECT_WHEN_OPPONENT_ACTIVATES;
    default:
        return 0;
    }
}

static int trigger_valid(const EffectPlan *plan) {
    const EffectTrigger *on = &plan->on;
    if (plan->timing != EFFECT_TRIGGER) {
        return on->event == 0u && on->self == 0u && on->mandatory == 0u && on->cause_all == 0u &&
               on->cause_none == 0u;
    }
    return on->event >= EV_DISCARDED && on->event <= EV_DESTROYED && on->self <= 1u &&
           on->mandatory <= 1u && ((on->cause_all | on->cause_none) & ~CAUSE_ALL) == 0u &&
           (on->cause_all & on->cause_none) == 0u;
}

int effect_plan_valid(const EffectPlan *plan, int is_monster) {
    if (plan == NULL || plan->timing > EFFECT_TRIGGER || !trigger_valid(plan)) {
        return 0;
    }
    if (plan->timing == EFFECT_NONE) {
        return plan->op_count == 0u && plan->lp_cost == 0u && plan->discard_cost == 0u &&
               plan->target_count == 0u;
    }
    int fast = effect_speed(plan->timing) >= 2u;
    int targets = plan->target_count > 0u;
    if (effect_is_spell_trap(plan->timing) == (is_monster != 0) ||
        plan->when > EFFECT_WHEN_OPPONENT_ACTIVATES || (plan->when != EFFECT_WHEN_ANY && !fast) ||
        plan->lp_cost > EFFECT_MAX_AMOUNT || plan->discard_cost > EFFECT_MAX_DISCARD ||
        plan->pool > EFFECT_POOL_ANY_GRAVE_MONSTER || plan->target_count > EFFECT_MAX_TARGETS ||
        targets != (plan->pool != EFFECT_POOL_NONE) || plan->op_count == 0u ||
        plan->op_count > EFFECT_MAX_OPS) {
        return 0;
    }
    if (targets != (plan->target_policy == TARGET_POLICY_ALL ||
                    plan->target_policy == TARGET_POLICY_SURVIVORS)) {
        return 0;
    }
    if (plan->pool == EFFECT_POOL_WINDOW_MONSTER && ((plan->when != EFFECT_WHEN_OPPONENT_ATTACKS &&
                                                      plan->when != EFFECT_WHEN_OPPONENT_SUMMONS) ||
                                                     plan->target_count != 1u)) {
        return 0;
    }
    for (uint32_t i = 0u; i < plan->op_count; i++) {
        if (!op_valid(plan, &plan->op[i])) {
            return 0;
        }
    }
    return 1;
}
