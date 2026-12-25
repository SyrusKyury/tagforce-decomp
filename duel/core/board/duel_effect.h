/* What a card's effects do, as data.
 *
 * An EffectPlan says when an effect may be activated, what it costs, what it targets, what is
 * chosen when it resolves and which operations run then. An EffectAura is a continuous effect: it
 * holds while its card lies face up on the field and is never stored. The host supplies both with
 * the printed facts of the card (CardFacts in duel_board.h); the board holds no code of a single
 * card. A plan may leave its condition and its operations to the catalog (EffectScripted): that is
 * how Lua effects reach the board (duel/lua/effects).
 *
 * Vocabulary: reference/knowledge, Phase 6 and Phase 7. Destroying, sending, discarding and
 * tributing are different things even when all of them end in the graveyard. The passives follow
 * the rule keys 0x6001 to 0x600C and the battle rules of Phase 7 as far as they are listed here.
 * Not expressible yet: unions, negating a summon, redirecting or halving battle damage, attack
 * target filters, must-attack, choosing between two effects of one activation.
 *
 * Threading: pure functions; no allocation.
 */
#ifndef DUEL_EFFECT_H
#define DUEL_EFFECT_H

#include <stdint.h>

#define EFFECT_MAX_TARGETS 3u
#define EFFECT_MAX_COST_CARDS 2u /* discards, and tributes */
#define EFFECT_MAX_OPS 4u
#define EFFECT_MAX_PROPOSED 16u /* operations one script may propose */
#define EFFECT_MAX_AMOUNT 1000000

typedef enum EffectTiming {
    EFFECT_NONE = 0,
    EFFECT_NORMAL_SPELL, /* speed 1: own main phase, from the hand or set */
    EFFECT_QUICK_SPELL,  /* speed 2: from the hand in the own turn, or set in an earlier turn */
    EFFECT_TRAP,         /* speed 2: set in an earlier turn */
    EFFECT_COUNTER_TRAP, /* speed 3: set in an earlier turn */
    EFFECT_IGNITION,     /* speed 1: own main phase, from `place` */
    EFFECT_QUICK,        /* speed 2: monster effect, from `place` */
    EFFECT_TRIGGER       /* answers the event described by `on` */
} EffectTiming;

typedef enum EffectWhen {
    EFFECT_WHEN_ANY = 0,
    EFFECT_WHEN_OPPONENT_ATTACKS,
    EFFECT_WHEN_OPPONENT_SUMMONS,
    EFFECT_WHEN_OPPONENT_ACTIVATES /* answers the newest link of the chain */
} EffectWhen;

/* Where the card must be to use an ignition, quick or trigger effect. A trigger about the card
 * itself works wherever the event left it. */
typedef enum EffectPlace {
    EFFECT_FROM_FIELD = 0,
    EFFECT_FROM_HAND,
    EFFECT_FROM_GRAVEYARD
} EffectPlace;

/* What becomes of an activated Spell or Trap card. */
typedef enum EffectPlacement {
    EFFECT_IS_SPENT = 0,  /* goes to the graveyard after the chain */
    EFFECT_IS_CONTINUOUS, /* stays face up */
    EFFECT_IS_EQUIP,      /* stays, attached to its one target */
    EFFECT_IS_FIELD       /* stays in the field zone and replaces the card that was there */
} EffectPlacement;

/* "Own" and "opponent" are seen from the side that uses the effect. */
typedef enum EffectPool {
    EFFECT_POOL_NONE = 0,
    EFFECT_POOL_OPPONENT_MONSTER,
    EFFECT_POOL_OWN_MONSTER,
    EFFECT_POOL_ANY_MONSTER,
    EFFECT_POOL_WINDOW_MONSTER, /* the monster that attacks or was just summoned */
    EFFECT_POOL_OPPONENT_SPELL_TRAP,
    EFFECT_POOL_OWN_SPELL_TRAP,
    EFFECT_POOL_ANY_SPELL_TRAP,
    EFFECT_POOL_OPPONENT_GRAVE,
    EFFECT_POOL_OWN_GRAVE,
    EFFECT_POOL_ANY_GRAVE,
    EFFECT_POOL_OWN_BANISHED,
    EFFECT_POOL_OWN_HAND, /* from here on hidden from the opponent: picks only, never targets */
    EFFECT_POOL_OWN_DECK,
    EFFECT_POOL_FUSION, /* monsters of the own extra deck whose materials are available */
    EFFECT_POOL_RITUAL  /* ritual monsters of the own hand whose tributes are available */
} EffectPool;

typedef enum EffectSide { EFFECT_SELF = 0, EFFECT_OPPONENT, EFFECT_BOTH } EffectSide;

typedef enum EffectCardKind {
    EFFECT_KIND_ANY = 0,
    EFFECT_KIND_MONSTER,
    EFFECT_KIND_SPELL,
    EFFECT_KIND_TRAP
} EffectCardKind;

/* Every field that is 0 accepts anything. */
typedef struct EffectFilter {
    uint8_t kind; /* an EffectCardKind */
    uint8_t race;
    uint8_t attribute;
    uint8_t level_min;
    uint8_t level_max;
    uint8_t face;        /* 1 face up, 2 face down */
    uint8_t position;    /* 1 attack, 2 defense */
    uint8_t other;       /* 1 = not the card that uses the effect */
    uint8_t summonable;  /* 1 = may be special summoned; required by EFFECT_OP_SPECIAL_SUMMON */
    uint8_t has_atk_max; /* 1 = ATK at most `atk_max` */
    uint32_t atk_min;    /* effective ATK of a monster on the field, printed ATK elsewhere */
    uint32_t atk_max;
    uint32_t archetypes; /* bits: at least one in common */
    uint32_t definition;
} EffectFilter;

typedef struct EffectChoice {
    uint8_t pool; /* an EffectPool */
    uint8_t count;
    EffectFilter filter;
} EffectChoice;

typedef enum EffectOpKind {
    EFFECT_OP_DESTROY = 1,
    EFFECT_OP_BANISH,
    EFFECT_OP_SEND, /* to the graveyard, without destroying */
    EFFECT_OP_DISCARD,
    EFFECT_OP_RETURN_TO_HAND, /* also: from the deck to the hand */
    EFFECT_OP_RETURN_TO_DECK, /* and shuffle */
    EFFECT_OP_SPECIAL_SUMMON, /* in attack position, to the side that uses the effect */
    EFFECT_OP_FUSION_SUMMON,  /* the picked fusion monster, with chosen materials */
    EFFECT_OP_RITUAL_SUMMON,  /* the picked ritual monster, with chosen tributes */
    EFFECT_OP_CHANGE_ATK,     /* by `amount`, until the end of the turn */
    EFFECT_OP_CHANGE_DEF,
    EFFECT_OP_CHANGE_POSITION,  /* attack <-> face-up defense; a face-down monster is turned up */
    EFFECT_OP_DESTROY_MONSTERS, /* every monster of `who` */
    EFFECT_OP_DESTROY_SPELLS,   /* every Spell and Trap card of `who` */
    EFFECT_OP_DAMAGE,           /* `who` loses `amount` */
    EFFECT_OP_GAIN_LP,          /* `who` gains `amount` */
    EFFECT_OP_DRAW,             /* `who` draws `amount` cards */
    EFFECT_OP_NEGATE            /* negates the activation this effect answers */
} EffectOpKind;

/* Which cards an operation acts on. */
typedef enum EffectOn { EFFECT_ON_TARGETS = 0, EFFECT_ON_PICKS, EFFECT_ON_SOURCE } EffectOn;

typedef struct EffectOp {
    uint8_t kind; /* an EffectOpKind */
    uint8_t who;  /* an EffectSide */
    uint8_t on;   /* an EffectOn */
    int32_t amount;
} EffectOp;

/* The event a trigger effect waits for (kinds and causes: rules/windows). */
typedef struct EffectTrigger {
    uint8_t event; /* an EventKind */
    uint8_t scope; /* an EffectScope */
    uint8_t mandatory;
    uint8_t phase; /* phase events only: turn phase + 1, 0 = any */
    uint8_t turn;  /* phase events only: 0 any turn, 1 own turn, 2 turn of the opponent */
    uint32_t cause_all;
    uint32_t cause_none;
} EffectTrigger;

typedef enum EffectScope {
    EFFECT_SCOPE_SELF = 0, /* the event is about this very card */
    EFFECT_SCOPE_OTHER,    /* about another card */
    EFFECT_SCOPE_ANY
} EffectScope;

#define EFFECT_SCRIPTED_CONDITION 1u
#define EFFECT_SCRIPTED_RESOLVE 2u

typedef struct EffectPlan {
    uint8_t timing;    /* an EffectTiming */
    uint8_t when;      /* an EffectWhen; quick effects, quick spells and traps only */
    uint8_t place;     /* an EffectPlace; ignition, quick and trigger effects only */
    uint8_t placement; /* an EffectPlacement; Spell and Trap timings only */
    uint8_t once_per_turn;
    uint8_t scripted; /* EFFECT_SCRIPTED_* bits */
    EffectTrigger on;
    uint32_t lp_cost;
    uint8_t discard_cost;
    uint8_t tribute_cost;
    uint8_t self_cost;     /* 1: the card itself goes to the graveyard as a cost */
    EffectChoice target;   /* chosen at activation */
    uint8_t target_policy; /* a TargetPolicy (rules/targets); 0 without targets */
    EffectChoice pick;     /* chosen when the effect resolves */
    uint8_t op_count;
    EffectOp op[EFFECT_MAX_OPS];
} EffectPlan;

/* Rules that a continuous effect gives to a monster. */
#define EFFECT_PASSIVE_CANNOT_ATTACK (1u << 0)
#define EFFECT_PASSIVE_CANNOT_CHANGE_POSITION (1u << 1)
#define EFFECT_PASSIVE_NOT_TARGETED (1u << 2) /* by effects of the opponent */
#define EFFECT_PASSIVE_NO_BATTLE_DESTRUCTION (1u << 3)
#define EFFECT_PASSIVE_NO_EFFECT_DESTRUCTION (1u << 4)
#define EFFECT_PASSIVE_UNAFFECTED_BY_SPELLS (1u << 5)
#define EFFECT_PASSIVE_UNAFFECTED_BY_TRAPS (1u << 6)
#define EFFECT_PASSIVE_DIRECT_ATTACK (1u << 7) /* may attack directly past monsters */
#define EFFECT_PASSIVE_TWO_ATTACKS (1u << 8)
#define EFFECT_PASSIVE_PIERCING (1u << 9)
#define EFFECT_PASSIVE_NO_BATTLE_DAMAGE (1u << 10) /* in battles of this monster, to its side */
#define EFFECT_PASSIVE_NOT_TRIBUTED_FOR_SUMMON (1u << 11)
#define EFFECT_PASSIVE_NOT_TRIBUTED (1u << 12) /* for nothing: summons, rituals, costs */
#define EFFECT_PASSIVE_NOT_BANISHED (1u << 13) /* from the field */
#define EFFECT_PASSIVE_CANNOT_CHANGE_CONTROL (1u << 14) /* no operation changes it yet */
/* Rules only the original game carries out: this board takes them and does nothing. */
#define EFFECT_PASSIVE_NO_BATTLE_DESTRUCTION_ONCE (1u << 15)
#define EFFECT_PASSIVE_NO_EFFECT_DESTRUCTION_ONCE (1u << 16)
#define EFFECT_PASSIVE_NO_DESTRUCTION_ONCE (1u << 17)
#define EFFECT_PASSIVE_COUNTER_INSTEAD (1u << 18)
#define EFFECT_PASSIVE_NOT_ATTACKED (1u << 19)
#define EFFECT_PASSIVE_ATTACKED_FIRST (1u << 20)
#define EFFECT_PASSIVE_TWO_TRIBUTES (1u << 21)
#define EFFECT_PASSIVE_ATTACKS_ALL (1u << 22)
#define EFFECT_PASSIVE_ATTACKS_IN_DEFENSE (1u << 23)
#define EFFECT_PASSIVE_MUST_ATTACK (1u << 24)
#define EFFECT_PASSIVE_UNAFFECTED_BY_MONSTERS (1u << 25)
#define EFFECT_PASSIVE_UNAFFECTED_BY_OPPONENT (1u << 26)
#define EFFECT_PASSIVE_BANISHED_WHEN_LEAVES (1u << 27)
#define EFFECT_PASSIVE_NEGATES_DESTROYED (1u << 28)   /* only the original game carries it out */
#define EFFECT_PASSIVE_SUMMON_UNANSWERED (1u << 29)   /* only the original game carries it out */
#define EFFECT_PASSIVE_ALL ((1u << 30) - 1u)

typedef enum EffectAuraScope {
    EFFECT_AURA_SELF = 1,
    EFFECT_AURA_EQUIPPED, /* the monster this equip card is attached to */
    EFFECT_AURA_MONSTERS  /* the face-up monsters of `who` that pass `filter` */
} EffectAuraScope;

typedef struct EffectAura {
    uint8_t scope;       /* an EffectAuraScope */
    uint8_t who;         /* an EffectSide */
    uint8_t scripted;    /* 1: the catalog computes the change of ATK and DEF */
    EffectFilter filter; /* printed values only: an aura never depends on an aura */
    int32_t atk;
    int32_t def;
    uint32_t passives;
} EffectAura;

/* Spell speed 1..3 of an effect that is activated by a player; 0 for none. */
uint8_t effect_speed(uint8_t timing);

/* 1 for the timings of Spell and Trap cards. */
int effect_is_spell_trap(uint8_t timing);

/* 1 for the pools whose cards the opponent may not see. */
int effect_pool_hidden(uint8_t pool);

/* Whether an operation acts on cards, and on which ones a plan allows it to act. */
int effect_op_needs_cards(uint8_t kind);

/* Whether the plan is complete and does not contradict itself. The empty plan is not valid. */
int effect_plan_valid(const EffectPlan *plan);
int effect_aura_valid(const EffectAura *aura);

#endif
