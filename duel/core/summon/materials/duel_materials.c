#include "duel_materials.h"

static int candidate_valid(const MaterialCandidate *c)
{
    return c->instance != 0u && c->definition != 0u && c->location <= 7u && c->controller <= 1u;
}

static int constraint_valid(const SlotConstraint *k)
{
    return k->location_mask != 0u && (k->level_max == 0u || k->level_max >= k->level_min);
}

MatStatus material_accepts(const MaterialSlot *slot, const SlotConstraint *constraint, const MaterialCandidate *candidate, uint8_t player)
{
    if (slot == NULL || constraint == NULL || candidate == NULL || player > 1u || !candidate_valid(candidate) ||
        !constraint_valid(constraint) || slot->count == 0u) {
        return MAT_INVALID_ARGUMENT;
    }
    if (!slot->flexible && slot->definition != candidate->definition) {
        return MAT_REJECTED;
    }
    if ((constraint->location_mask & (uint8_t)(1u << candidate->location)) == 0u) {
        return MAT_REJECTED;
    }
    if (candidate->level < constraint->level_min || (constraint->level_max != 0u && candidate->level > constraint->level_max)) {
        return MAT_REJECTED;
    }
    if (constraint->race != 0u && candidate->race != constraint->race) {
        return MAT_REJECTED;
    }
    if (constraint->attribute != 0u && candidate->attribute != constraint->attribute) {
        return MAT_REJECTED;
    }
    if (constraint->races != 0u && (candidate->race > 31u || (constraint->races >> candidate->race & 1u) == 0u)) {
        return MAT_REJECTED;
    }
    if (constraint->attributes != 0u && (candidate->attribute > 7u || (constraint->attributes >> candidate->attribute & 1u) == 0u)) {
        return MAT_REJECTED;
    }
    if (constraint->archetypes != 0u && (candidate->archetypes & constraint->archetypes) == 0u) {
        return MAT_REJECTED;
    }
    if (constraint->own_only && candidate->controller != player) {
        return MAT_REJECTED;
    }
    return MAT_OK;
}

MatStatus group_check(const GroupRule *rules, size_t rule_count, const MaterialCandidate *chosen, size_t chosen_count)
{
    if ((rule_count > 0u && rules == NULL) || chosen == NULL || chosen_count == 0u || chosen_count > MAT_MAX_GROUP) {
        return MAT_INVALID_ARGUMENT;
    }
    for (size_t i = 0u; i < chosen_count; i++) {
        if (!candidate_valid(&chosen[i])) {
            return MAT_INVALID_ARGUMENT;
        }
        for (size_t j = 0u; j < i; j++) {
            if (chosen[j].instance == chosen[i].instance) {
                return MAT_REJECTED;                 /* never the same physical card twice */
            }
        }
    }
    for (size_t r = 0u; r < rule_count; r++) {
        switch (rules[r].kind) {
        case MAT_ALL_SAME_RACE:
            for (size_t i = 1u; i < chosen_count; i++) {
                if (chosen[i].race != chosen[0].race) {
                    return MAT_REJECTED;
                }
            }
            break;
        case MAT_LEVEL_SUM_AT_LEAST: {
            uint32_t sum = 0u;
            for (size_t i = 0u; i < chosen_count; i++) {
                sum += chosen[i].level;
            }
            if (sum < rules[r].param) {
                return MAT_REJECTED;
            }
            break;
        }
        case MAT_FROM_FIELD_AT_LEAST: {
            uint32_t from_field = 0u;
            for (size_t i = 0u; i < chosen_count; i++) {
                from_field += (1u << chosen[i].location) == MAT_LOC_MONSTER ? 1u : 0u;
            }
            if (from_field < rules[r].param) {
                return MAT_REJECTED;
            }
            break;
        }
        case MAT_DISTINCT_DEFINITIONS:
            for (size_t i = 0u; i < chosen_count; i++) {
                for (size_t j = 0u; j < i; j++) {
                    if (chosen[j].definition == chosen[i].definition) {
                        return MAT_REJECTED;
                    }
                }
            }
            break;
        default:
            return MAT_INVALID_ARGUMENT;
        }
    }
    return MAT_OK;
}
