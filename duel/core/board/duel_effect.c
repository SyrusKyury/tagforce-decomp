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
    case EFFECT_QUICK:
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

int effect_pool_hidden(uint8_t pool) {
    return pool >= EFFECT_POOL_OWN_HAND;
}

int effect_op_needs_cards(uint8_t kind) {
    return kind >= EFFECT_OP_DESTROY && kind <= EFFECT_OP_CHANGE_POSITION;
}

static int pool_is_field(uint8_t pool) {
    return pool >= EFFECT_POOL_OPPONENT_MONSTER && pool <= EFFECT_POOL_ANY_SPELL_TRAP;
}

static int pool_is_monster_zone(uint8_t pool) {
    return pool >= EFFECT_POOL_OPPONENT_MONSTER && pool <= EFFECT_POOL_WINDOW_MONSTER;
}

static int filter_valid(const EffectFilter *f) {
    return f->kind <= EFFECT_KIND_TRAP && f->face <= 2u && f->position <= 2u && f->other <= 1u &&
           f->summonable <= 1u && f->has_atk_max <= 1u &&
           (f->level_max == 0u || f->level_max >= f->level_min) &&
           (!f->has_atk_max || f->atk_max >= f->atk_min);
}

static int choice_valid(const EffectChoice *c) {
    return c->pool <= EFFECT_POOL_RITUAL && c->count <= EFFECT_MAX_TARGETS &&
           (c->count > 0u) == (c->pool != EFFECT_POOL_NONE) && filter_valid(&c->filter);
}

/* The pool an operation takes its cards from. The source itself counts as a card of the field. */
static uint8_t pool_of(const EffectPlan *plan, uint8_t on) {
    return on == EFFECT_ON_TARGETS ? plan->target.pool
           : on == EFFECT_ON_PICKS ? plan->pick.pool
                                   : (uint8_t)EFFECT_POOL_OWN_MONSTER;
}

static int card_op_valid(const EffectPlan *plan, const EffectOp *op) {
    uint8_t pool = pool_of(plan, op->on);
    if (op->on > EFFECT_ON_SOURCE || pool == EFFECT_POOL_NONE) {
        return 0;
    }
    int special = pool == EFFECT_POOL_FUSION || pool == EFFECT_POOL_RITUAL;
    switch (op->kind) {
    case EFFECT_OP_DESTROY:
        return pool_is_field(pool);
    case EFFECT_OP_BANISH:
    case EFFECT_OP_RETURN_TO_DECK:
        return !special;
    case EFFECT_OP_SEND:
        return pool_is_field(pool) || pool == EFFECT_POOL_OWN_DECK;
    case EFFECT_OP_DISCARD:
        return pool == EFFECT_POOL_OWN_HAND;
    case EFFECT_OP_RETURN_TO_HAND:
        return !special && pool != EFFECT_POOL_OWN_HAND;
    case EFFECT_OP_SPECIAL_SUMMON:
        return op->on == EFFECT_ON_SOURCE ||
               (!pool_is_field(pool) && !special &&
                (op->on == EFFECT_ON_TARGETS ? plan->target : plan->pick).filter.summonable);
    case EFFECT_OP_FUSION_SUMMON:
        return pool == EFFECT_POOL_FUSION;
    case EFFECT_OP_RITUAL_SUMMON:
        return pool == EFFECT_POOL_RITUAL;
    case EFFECT_OP_CHANGE_ATK:
    case EFFECT_OP_CHANGE_DEF:
        return pool_is_monster_zone(pool) && op->amount != 0 && op->amount >= -EFFECT_MAX_AMOUNT &&
               op->amount <= EFFECT_MAX_AMOUNT;
    case EFFECT_OP_CHANGE_POSITION:
        return pool_is_monster_zone(pool);
    default:
        return 0;
    }
}

static int op_valid(const EffectPlan *plan, const EffectOp *op) {
    if (effect_op_needs_cards(op->kind)) {
        return card_op_valid(plan, op);
    }
    switch (op->kind) {
    case EFFECT_OP_DESTROY_MONSTERS:
    case EFFECT_OP_DESTROY_SPELLS:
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
        return on->event == 0u && on->scope == 0u && on->mandatory == 0u && on->phase == 0u &&
               on->turn == 0u && on->cause_all == 0u && on->cause_none == 0u;
    }
    int phase = on->event == EV_PHASE_STARTED;
    return on->event >= EV_DISCARDED && on->event <= EV_KIND_LAST &&
           on->scope <= EFFECT_SCOPE_ANY && on->mandatory <= 1u && on->phase <= 6u &&
           on->turn <= 2u && (phase || (on->phase == 0u && on->turn == 0u)) &&
           ((on->cause_all | on->cause_none) & ~CAUSE_ALL) == 0u &&
           (on->cause_all & on->cause_none) == 0u;
}

static int timing_valid(const EffectPlan *plan) {
    int spell_trap = effect_is_spell_trap(plan->timing);
    int fast = effect_speed(plan->timing) >= 2u;
    if (plan->timing == EFFECT_NONE || plan->timing > EFFECT_TRIGGER ||
        plan->when > EFFECT_WHEN_OPPONENT_ACTIVATES || plan->place > EFFECT_FROM_GRAVEYARD ||
        plan->placement > EFFECT_IS_FIELD || plan->once_per_turn > 1u ||
        plan->scripted > (EFFECT_SCRIPTED_CONDITION | EFFECT_SCRIPTED_RESOLVE)) {
        return 0;
    }
    if ((plan->when != EFFECT_WHEN_ANY && !fast) || (spell_trap && plan->place != 0u) ||
        (!spell_trap && plan->placement != EFFECT_IS_SPENT)) {
        return 0;
    }
    switch (plan->placement) {
    case EFFECT_IS_FIELD:
        return plan->timing == EFFECT_NORMAL_SPELL;
    case EFFECT_IS_EQUIP:
        return plan->target.count == 1u && pool_is_monster_zone(plan->target.pool);
    default:
        return 1;
    }
}

static int costs_valid(const EffectPlan *plan) {
    return plan->lp_cost <= EFFECT_MAX_AMOUNT && plan->discard_cost <= EFFECT_MAX_COST_CARDS &&
           plan->tribute_cost <= EFFECT_MAX_COST_CARDS && plan->self_cost <= 1u &&
           (!plan->self_cost || !effect_is_spell_trap(plan->timing));
}

int effect_plan_valid(const EffectPlan *plan) {
    if (plan == NULL || !timing_valid(plan) || !trigger_valid(plan) || !costs_valid(plan) ||
        !choice_valid(&plan->target) || !choice_valid(&plan->pick) ||
        effect_pool_hidden(plan->target.pool) || plan->pick.pool == EFFECT_POOL_WINDOW_MONSTER ||
        plan->op_count > EFFECT_MAX_OPS) {
        return 0;
    }
    int policy =
        plan->target_policy == TARGET_POLICY_ALL || plan->target_policy == TARGET_POLICY_SURVIVORS;
    if ((plan->target.count > 0u) != policy || (!policy && plan->target_policy != 0u) ||
        (plan->target.pool == EFFECT_POOL_WINDOW_MONSTER &&
         ((plan->when != EFFECT_WHEN_OPPONENT_ATTACKS &&
           plan->when != EFFECT_WHEN_OPPONENT_SUMMONS) ||
          plan->target.count != 1u))) {
        return 0;
    }
    /* a script or a card that stays may have no operation of its own */
    int scripted = (plan->scripted & EFFECT_SCRIPTED_RESOLVE) != 0u;
    if ((plan->op_count == 0u && !scripted && plan->placement == EFFECT_IS_SPENT) ||
        (plan->op_count > 0u && scripted)) {
        return 0;
    }
    int summons = plan->pick.pool == EFFECT_POOL_FUSION || plan->pick.pool == EFFECT_POOL_RITUAL;
    if (summons &&
        (plan->pick.count != 1u || plan->op_count != 1u || plan->op[0].on != EFFECT_ON_PICKS)) {
        return 0; /* the materials belong to one monster and one operation */
    }
    for (uint32_t i = 0u; i < plan->op_count; i++) {
        if (!op_valid(plan, &plan->op[i])) {
            return 0;
        }
    }
    return 1;
}

int effect_aura_valid(const EffectAura *aura) {
    return aura != NULL && aura->scope >= EFFECT_AURA_SELF && aura->scope <= EFFECT_AURA_MONSTERS &&
           aura->who <= EFFECT_BOTH && aura->scripted <= 1u && filter_valid(&aura->filter) &&
           aura->atk >= -EFFECT_MAX_AMOUNT && aura->atk <= EFFECT_MAX_AMOUNT &&
           aura->def >= -EFFECT_MAX_AMOUNT && aura->def <= EFFECT_MAX_AMOUNT &&
           (aura->passives & ~EFFECT_PASSIVE_ALL) == 0u;
}
