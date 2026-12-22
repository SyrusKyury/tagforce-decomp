#include "duel_cycle.h"

#include <stddef.h>
#include <string.h>

static int holds(const CycRule *r, const int32_t *state)
{
    int32_t v = state[r->cond_stat];
    return r->op == (uint8_t)CYC_GE ? v >= r->threshold : v < r->threshold;
}

static void step(const RuleSet *set, const int32_t *cur, int32_t *next)
{
    int64_t acc[CYC_MAX_STATS];
    for (uint32_t s = 0u; s < set->stat_count; s++) {
        acc[s] = set->base[s];
    }
    for (uint32_t i = 0u; i < set->rule_count; i++) {
        if (holds(&set->rule[i], cur)) {
            acc[set->rule[i].target] += set->rule[i].delta;
        }
    }
    for (uint32_t s = 0u; s < set->stat_count; s++) {
        int64_t v = acc[s];
        next[s] = v > INT32_MAX ? INT32_MAX : (v < INT32_MIN ? INT32_MIN : (int32_t)v);
    }
}

static int same(const RuleSet *set, const int32_t *a, const int32_t *b)
{
    for (uint32_t s = 0u; s < set->stat_count; s++) {
        if (a[s] != b[s]) {
            return 0;
        }
    }
    return 1;
}

CycStatus cycle_evaluate(const RuleSet *set, uint32_t budget, CycResult *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (set == NULL || out == NULL || budget == 0u || budget > CYC_MAX_HISTORY || set->stat_count == 0u ||
        set->stat_count > CYC_MAX_STATS || set->rule_count > CYC_MAX_RULES) {
        return CYC_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < set->rule_count; i++) {
        const CycRule *r = &set->rule[i];
        if (r->id == 0u || r->cond_stat >= set->stat_count || r->target >= set->stat_count || (r->op != (uint8_t)CYC_GE && r->op != (uint8_t)CYC_LT)) {
            return CYC_INVALID_ARGUMENT;
        }
    }
    int32_t hist[CYC_MAX_HISTORY + 1u][CYC_MAX_STATS];
    memset(hist, 0, sizeof hist);
    for (uint32_t s = 0u; s < set->stat_count; s++) {
        hist[0][s] = set->base[s];
    }
    for (uint32_t it = 1u; it <= budget; it++) {
        step(set, hist[it - 1u], hist[it]);
        out->iterations = it;
        if (same(set, hist[it], hist[it - 1u])) {
            out->outcome = CYC_CONVERGED;
            memcpy(out->state, hist[it], sizeof out->state);
            return CYC_OK;
        }
        for (uint32_t j = 0u; j < it; j++) {
            if (same(set, hist[it], hist[j])) {
                /* loop between states j..it-1: participants are rules whose condition changes inside the loop */
                out->outcome = CYC_CYCLE;
                for (uint32_t i = 0u; i < set->rule_count; i++) {
                    int first = holds(&set->rule[i], hist[j]);
                    for (uint32_t k = j + 1u; k < it; k++) {
                        if (holds(&set->rule[i], hist[k]) != first) {
                            out->participant[out->participant_count++] = set->rule[i].id;
                            break;
                        }
                    }
                }
                for (uint32_t s = 0u; s < set->stat_count; s++) {
                    out->state[s] = set->base[s];
                }
                return CYC_OK;
            }
        }
    }
    out->outcome = CYC_BUDGET;
    for (uint32_t s = 0u; s < set->stat_count; s++) {
        out->state[s] = set->base[s];
    }
    return CYC_OK;
}
