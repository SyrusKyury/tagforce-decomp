#include "ai_permute.h"

#include <stddef.h>
#include <string.h>

static int place_same(const AiPlace *a, const AiPlace *b)
{
    return a->status == b->status && a->player == b->player && a->kind == b->kind && a->position == b->position &&
           a->instance == b->instance;
}

PermuteStatus ai_permute_check(PermuteBuild build, void *user, uint32_t count, AiObservation *scratch, const ScoreTable *table,
                               const AiHint *hints, uint32_t hint_count, const uint32_t *probes, uint32_t probe_count,
                               PermuteReport *report)
{
    AiDecision base;
    AiPlace base_ans[PERMUTE_PROBES_MAX];
    uint32_t k;
    uint32_t p;
    memset(&base, 0, sizeof base);
    memset(base_ans, 0, sizeof base_ans);
    if (report != NULL) {
        memset(report, 0, sizeof *report);
    }
    if (build == NULL || scratch == NULL || table == NULL || report == NULL || count == 0u || count > PERMUTE_MAX ||
        probe_count > PERMUTE_PROBES_MAX || (probes == NULL && probe_count > 0u) || (hints == NULL && hint_count > 0u)) {
        return PERMUTE_INVALID_ARGUMENT;
    }
    for (k = 0u; k < count; k++) {
        AiDecision d;
        if (build(user, k, scratch) != 0) {
            report->permutation = k;
            return PERMUTE_BUILD_FAILED;
        }
        if (ai_decide(scratch, table, hints, hint_count, &d) != AI_DECIDE_OK) {
            report->permutation = k;
            return PERMUTE_INVALID_ARGUMENT;
        }
        if (k == 0u) {
            base = d;
            for (p = 0u; p < probe_count; p++) {
                base_ans[p] = ai_ask_instance(scratch, probes[p]);
            }
            continue;
        }
        if (d.index != base.index || d.source != base.source || d.diag != base.diag) {
            report->permutation = k;
            report->what = PW_DECISION;
            return PERMUTE_DIFFERS;
        }
        for (p = 0u; p < probe_count; p++) {
            AiPlace a = ai_ask_instance(scratch, probes[p]);
            if (!place_same(&a, &base_ans[p])) {
                report->permutation = k;
                report->what = PW_PROBE;
                report->probe = p;
                return PERMUTE_DIFFERS;
            }
        }
    }
    return PERMUTE_SAME;
}
