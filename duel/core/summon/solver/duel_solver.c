#include "duel_solver.h"

#include <string.h>

typedef struct Search {
    const Procedure *proc;
    const SlotConstraint *constraint;
    const GroupRule *rules;
    size_t rule_count;
    const MaterialCandidate *cand;
    size_t cand_count;
    uint8_t player;
    uint32_t budget;
    uint32_t total;                                 /* positions */
    uint8_t slot_of[SOLVER_MAX_POSITIONS];
    uint8_t first_of_slot[SOLVER_MAX_POSITIONS];    /* 1 when the position is the first of its slot */
    uint32_t chosen[SOLVER_MAX_POSITIONS];
    uint8_t used[SOLVER_MAX_CANDIDATES];
    uint32_t nodes;
    int exhausted;
} Search;

static int fits(const Search *s, uint32_t pos, uint32_t c)
{
    if (s->used[c]) {
        return 0;
    }
    if (!s->first_of_slot[pos] && c <= s->chosen[pos - 1u]) {
        return 0;                                   /* within one slot candidates only increase */
    }
    return material_accepts(&s->proc->slot[s->slot_of[pos]], &s->constraint[s->slot_of[pos]], &s->cand[c], s->player) == MAT_OK;
}

static int complete_ok(const Search *s)
{
    MaterialCandidate set[SOLVER_MAX_POSITIONS];
    for (uint32_t i = 0u; i < s->total; i++) {
        set[i] = s->cand[s->chosen[i]];
    }
    return group_check(s->rules, s->rule_count, set, s->total) == MAT_OK;
}

/* returns 1 when a complete assignment was found from `pos` on */
static int dfs(Search *s, uint32_t pos)
{
    if (pos == s->total) {
        return complete_ok(s);
    }
    for (uint32_t c = 0u; c < s->cand_count; c++) {
        if (s->nodes >= s->budget) {
            s->exhausted = 1;
            return 0;
        }
        s->nodes++;
        if (!fits(s, pos, c)) {
            continue;
        }
        s->chosen[pos] = c;
        s->used[c] = 1u;
        if (dfs(s, pos + 1u)) {
            return 1;
        }
        s->used[c] = 0u;
        if (s->exhausted) {
            return 0;
        }
    }
    return 0;
}

SolverStatus solver_solve(const Procedure *proc, const SlotConstraint *constraint, const GroupRule *rules, size_t rule_count,
                          const MaterialCandidate *cand, size_t cand_count, uint8_t player, const uint32_t *prefix,
                          size_t prefix_count, uint32_t budget, SolveResult *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (proc == NULL || constraint == NULL || cand == NULL || out == NULL || (rule_count > 0u && rules == NULL) ||
        (prefix_count > 0u && prefix == NULL) || cand_count == 0u || cand_count > SOLVER_MAX_CANDIDATES || player > 1u || budget == 0u ||
        budget > 1000000u || proc->slot_count == 0u || proc->slot_count > PROC_MAX_SLOTS) {
        return SOLVER_INVALID_ARGUMENT;
    }
    Search s;
    memset(&s, 0, sizeof s);
    s.proc = proc;
    s.constraint = constraint;
    s.rules = rules;
    s.rule_count = rule_count;
    s.cand = cand;
    s.cand_count = cand_count;
    s.player = player;
    s.budget = budget;
    for (uint32_t i = 0u; i < proc->slot_count; i++) {
        if (proc->slot[i].count == 0u || s.total + proc->slot[i].count > SOLVER_MAX_POSITIONS) {
            return SOLVER_INVALID_ARGUMENT;
        }
        for (uint32_t k = 0u; k < proc->slot[i].count; k++) {
            s.slot_of[s.total] = (uint8_t)i;
            s.first_of_slot[s.total] = k == 0u ? 1u : 0u;
            s.total++;
        }
    }
    if (prefix_count > s.total) {
        return SOLVER_INVALID_ARGUMENT;
    }
    for (size_t i = 0u; i < prefix_count; i++) {
        if (prefix[i] >= cand_count) {
            return SOLVER_INVALID_ARGUMENT;
        }
    }
    for (size_t i = 0u; i < prefix_count; i++) {
        s.chosen[i] = prefix[i];
        if (!fits(&s, (uint32_t)i, prefix[i])) {
            out->outcome = SOLVE_NO_SOLUTION;               /* the partial choice itself is illegal */
            return SOLVER_OK;
        }
        s.used[prefix[i]] = 1u;
    }
    int found = dfs(&s, (uint32_t)prefix_count);
    out->nodes = s.nodes;
    if (found) {
        out->outcome = SOLVE_SOLVED;
        out->count = s.total;
        for (uint32_t i = 0u; i < s.total; i++) {
            out->chosen[i] = s.chosen[i];
        }
    } else {
        out->outcome = s.exhausted ? SOLVE_BUDGET_EXHAUSTED : SOLVE_NO_SOLUTION;
    }
    return SOLVER_OK;
}
