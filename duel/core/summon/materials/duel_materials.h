/* Material candidates and the constraints a procedure puts on them.
 *
 * A MaterialCandidate describes one physical card that could be used: instance, definition, where it is, who controls it and
 * the attributes constraints can look at (race, attribute, level, archetypes). A SlotConstraint refines one MaterialSlot of a procedure:
 *   location mask  which zones the card may come from (bit = 1 << ZoneKind number, see MAT_LOC_*; 0 is invalid: a slot that
 *                  accepts nothing is a definition error, not a silent "no solution");
 *   level range    min..max (max 0 = no upper bound);
 *   race           0 = any, otherwise the exact race code;
 *   attribute      0 = any, otherwise the exact attribute code;
 *   archetypes     0 = any, otherwise at least one bit in common;
 *   own_only       1 = the controller must be the summoning player.
 * The slot's own matcher (flexible or a definition id) is applied too. A GroupRule constrains the chosen set as a whole:
 *   MAT_ALL_SAME_RACE        all chosen cards share one race (param unused);
 *   MAT_LEVEL_SUM_AT_LEAST   the sum of levels is at least `param`;
 *   MAT_FROM_FIELD_AT_LEAST  at least `param` chosen cards are in a monster zone (they make room for the summoned one);
 *   MAT_DISTINCT_DEFINITIONS no two chosen cards have the same definition.
 * Every function is a pure check: no state, no search. Choosing distinct instances is done by the solver (W08-F); group_check
 * also refuses a set that names the same instance twice, so a double use can never pass.
 *
 * Threading: reentrant, no globals. No allocation.
 */
#ifndef DUEL_MATERIALS_H
#define DUEL_MATERIALS_H

#include <stddef.h>
#include <stdint.h>

#include "../model/duel_procedure.h"

#define MAT_LOC_HAND (1u << 1)
#define MAT_LOC_MONSTER (1u << 2)
#define MAT_LOC_SPELL_TRAP (1u << 3)
#define MAT_LOC_FIELD (1u << 4)
#define MAT_LOC_GRAVEYARD (1u << 5)
#define MAT_LOC_BANISHED (1u << 6)
#define MAT_LOC_DECK (1u << 0)
#define MAT_LOC_EXTRA (1u << 7)
#define MAT_LOC_ALL 0xFFu
#define MAT_MAX_GROUP 8u

typedef struct MaterialCandidate {
    uint32_t instance;          /* nonzero */
    uint32_t definition;        /* nonzero */
    uint8_t location;           /* a ZoneKind number 0..7 */
    uint8_t controller;         /* 0 or 1 */
    uint8_t race;
    uint8_t level;
    uint8_t attribute;
    uint32_t archetypes;        /* one bit each */
} MaterialCandidate;

typedef struct SlotConstraint {
    uint8_t location_mask;      /* nonzero */
    uint8_t level_min;
    uint8_t level_max;          /* 0 = no upper bound */
    uint8_t race;               /* 0 = any */
    uint8_t own_only;
    uint8_t attribute;          /* 0 = any */
    uint32_t archetypes;        /* 0 = any */
    uint32_t races;             /* 0 = any; one of these: 1 << race */
    uint8_t attributes;         /* 0 = any; one of these: 1 << attribute */
} SlotConstraint;

typedef enum GroupRuleKind { MAT_ALL_SAME_RACE = 1, MAT_LEVEL_SUM_AT_LEAST, MAT_DISTINCT_DEFINITIONS, MAT_FROM_FIELD_AT_LEAST } GroupRuleKind;

typedef struct GroupRule {
    GroupRuleKind kind;
    uint32_t param;
} GroupRule;

typedef enum MatStatus { MAT_OK = 0, MAT_INVALID_ARGUMENT, MAT_REJECTED } MatStatus;

/* MAT_OK when the candidate fits the slot and its constraint for `player`; MAT_REJECTED when it does not;
 * MAT_INVALID_ARGUMENT for bad input (including an invalid constraint or candidate). */
MatStatus material_accepts(const MaterialSlot *slot, const SlotConstraint *constraint, const MaterialCandidate *candidate, uint8_t player);

/* MAT_OK when the whole set satisfies every rule; MAT_REJECTED otherwise (also when an instance repeats). */
MatStatus group_check(const GroupRule *rules, size_t rule_count, const MaterialCandidate *chosen, size_t chosen_count);

#endif
