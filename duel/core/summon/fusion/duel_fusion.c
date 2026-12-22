#include "duel_fusion.h"

#include <stddef.h>
#include <string.h>

FusionVerdict fusion_plan(const Procedure *proc, const SlotConstraint *constraint, const GroupRule *rules, size_t rule_count,
                          const MaterialCandidate *cand, size_t cand_count, const FusionInput *in, FusionPlan *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (proc == NULL || constraint == NULL || cand == NULL || in == NULL || out == NULL || in->turn_player > 1u || in->player > 1u ||
        in->free_slots > ORD_SLOTS || in->search_budget == 0u || in->search_budget > 1000000u || in->fusion_monster_in_extra > 1u) {
        if (out != NULL) {
            out->verdict = FUSION_INVALID_ARGUMENT;
        }
        return FUSION_INVALID_ARGUMENT;
    }
    FusionVerdict v = FUSION_ALLOWED;
    if (proc->method != (uint8_t)PROC_FUSION) {
        v = FUSION_WRONG_METHOD;
    } else if (in->player != in->turn_player) {
        v = FUSION_NOT_YOUR_TURN;
    } else if (in->phase != ORD_PHASE_MAIN1 && in->phase != ORD_PHASE_MAIN2) {
        v = FUSION_NOT_MAIN_PHASE;
    } else if (!in->fusion_monster_in_extra) {
        v = FUSION_TARGET_NOT_IN_EXTRA;
    }
    if (v != FUSION_ALLOWED) {
        out->verdict = v;
        return v;
    }
    SolveResult r;
    if (solver_solve(proc, constraint, rules, rule_count, cand, cand_count, in->player, NULL, 0u, in->search_budget, &r) != SOLVER_OK) {
        out->verdict = FUSION_INVALID_ARGUMENT;
        return FUSION_INVALID_ARGUMENT;
    }
    out->nodes = r.nodes;
    if (r.outcome == SOLVE_BUDGET_EXHAUSTED) {
        out->verdict = FUSION_SEARCH_EXHAUSTED;
        return FUSION_SEARCH_EXHAUSTED;
    }
    if (r.outcome != SOLVE_SOLVED) {
        out->verdict = FUSION_NO_SOLUTION;
        return FUSION_NO_SOLUTION;
    }
    uint32_t leaving = 0u;
    for (uint32_t i = 0u; i < r.count; i++) {
        const MaterialCandidate *m = &cand[r.chosen[i]];
        if (m->location == FUSION_LOC_MONSTER && m->controller == in->player) {
            leaving++;
        }
    }
    if (in->free_slots + leaving < 1u) {
        out->verdict = FUSION_NO_ZONE_SPACE;
        return FUSION_NO_ZONE_SPACE;
    }
    out->verdict = FUSION_ALLOWED;
    out->window = WINDOW_FUSION;
    out->formal = 1u;
    out->count = r.count;
    for (uint32_t i = 0u; i < r.count; i++) {
        out->chosen[i] = r.chosen[i];
    }
    return FUSION_ALLOWED;
}
