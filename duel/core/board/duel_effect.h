/* What a card's effect does, as data.
 *
 * An EffectPlan says when the effect may be activated, what it costs, what it targets and which
 * operations run when it resolves. The host supplies it with the printed facts of the card
 * (CardFacts in duel_board.h); the board reads it and never holds code of a single card. It is the
 * shape a script loader has to produce later; it is not a card format of its own.
 *
 * Vocabulary: reference/knowledge, Phase 6. Destroying, sending, discarding and tributing are
 * different things even when all of them end in the graveyard; negating an activation is not
 * destroying its card. Not expressible yet: negating a summon, unions and equipment, protections,
 * replacing damage, fusion and ritual summons, choosing between several effects of one card.
 *
 * Threading: pure functions; no allocation.
 */
#ifndef DUEL_EFFECT_H
#define DUEL_EFFECT_H

#include <stdint.h>

#define EFFECT_MAX_TARGETS 3u
#define EFFECT_MAX_DISCARD 2u
#define EFFECT_MAX_OPS 4u
#define EFFECT_MAX_AMOUNT 1000000

typedef enum EffectTiming {
    EFFECT_NONE = 0,
    EFFECT_NORMAL_SPELL, /* speed 1: own main phase, from the hand or set */
    EFFECT_QUICK_SPELL,  /* speed 2: from the hand in the own turn, or set in an earlier turn */
    EFFECT_TRAP,         /* speed 2: set in an earlier turn */
    EFFECT_COUNTER_TRAP, /* speed 3: set in an earlier turn */
    EFFECT_IGNITION,     /* monster on the field, own main phase, once per turn */
    EFFECT_TRIGGER       /* monster: answers the event described by `on` */
} EffectTiming;

typedef enum EffectWhen {
    EFFECT_WHEN_ANY = 0,
    EFFECT_WHEN_OPPONENT_ATTACKS,
    EFFECT_WHEN_OPPONENT_SUMMONS,
    EFFECT_WHEN_OPPONENT_ACTIVATES /* answers the newest link of the chain */
} EffectWhen;

/* Where the targets come from. "Own" and "opponent" are seen from the side that activates. */
typedef enum EffectPool {
    EFFECT_POOL_NONE = 0,
    EFFECT_POOL_OPPONENT_MONSTER,
    EFFECT_POOL_OWN_MONSTER,
    EFFECT_POOL_ANY_MONSTER,
    EFFECT_POOL_WINDOW_MONSTER, /* the monster that attacks or was just summoned */
    EFFECT_POOL_OPPONENT_SPELL_TRAP,
    EFFECT_POOL_OWN_GRAVE_MONSTER,
    EFFECT_POOL_ANY_GRAVE_MONSTER
} EffectPool;

typedef enum EffectSide { EFFECT_SELF = 0, EFFECT_OPPONENT, EFFECT_BOTH } EffectSide;

typedef enum EffectOpKind {
    EFFECT_OP_DESTROY = 1,      /* the targets */
    EFFECT_OP_BANISH,           /* the targets */
    EFFECT_OP_RETURN_TO_HAND,   /* the targets, to their owners */
    EFFECT_OP_SPECIAL_SUMMON,   /* the targets, in attack position, to the side that activated */
    EFFECT_OP_CHANGE_ATK,       /* the targets, by `amount`, until the end of the turn */
    EFFECT_OP_DESTROY_MONSTERS, /* every monster of `who`; no target */
    EFFECT_OP_DAMAGE,           /* `who` loses `amount` */
    EFFECT_OP_GAIN_LP,          /* `who` gains `amount` */
    EFFECT_OP_DRAW,             /* `who` draws `amount` cards */
    EFFECT_OP_NEGATE            /* negates the activation this effect answers */
} EffectOpKind;

typedef struct EffectOp {
    uint8_t kind; /* an EffectOpKind */
    uint8_t who;  /* an EffectSide */
    int32_t amount;
} EffectOp;

/* The event a trigger effect waits for (kinds and causes: rules/windows). */
typedef struct EffectTrigger {
    uint8_t event; /* an EventKind */
    uint8_t self;  /* 1: the event must be about this very card; 0: about any other card */
    uint8_t mandatory;
    uint32_t cause_all;
    uint32_t cause_none;
} EffectTrigger;

typedef struct EffectPlan {
    uint8_t timing; /* an EffectTiming */
    uint8_t when;   /* an EffectWhen; quick spells and traps only */
    EffectTrigger on;
    uint32_t lp_cost;
    uint8_t discard_cost;
    uint8_t pool; /* an EffectPool */
    uint8_t target_count;
    uint8_t target_policy; /* a TargetPolicy (rules/targets); 0 without targets */
    uint8_t op_count;
    EffectOp op[EFFECT_MAX_OPS];
} EffectPlan;

/* Spell speed 1..3 of an effect that is activated by a player; 0 for none. */
uint8_t effect_speed(uint8_t timing);

/* 1 for the timings of Spell and Trap cards. */
int effect_is_spell_trap(uint8_t timing);

/* Whether the plan is complete and does not contradict itself or the kind of card. The empty plan
 * is valid. */
int effect_plan_valid(const EffectPlan *plan, int is_monster);

#endif
