#include "media_neutral.h"

#include <string.h>

static NeutralStatus plan_one(const NeutralMedia *m, uint32_t kind, NeutralReport *r)
{
    CuePlan plan;
    if (cue_plan(&m->set.slot[kind], m->data[kind], m->size[kind], (int)m->worker_up, &m->limits, &plan) != CUE_OK) {
        return NEUTRAL_INVALID_ARGUMENT;
    }
    r->cues_planned++;
    if (plan.play != 0u) {
        r->played++;
        r->frames_shown += plan.frames;
    } else {
        r->skipped++;
    }
    r->warned += plan.warn;
    return NEUTRAL_OK;
}

NeutralStatus neutral_present(const DuelCore *core, const NeutralMedia *media, NeutralReport *report)
{
    uint32_t i;
    if (core == NULL || media == NULL || report == NULL) {
        return NEUTRAL_INVALID_ARGUMENT;
    }
    memset(report, 0, sizeof *report);
    for (i = 0u; i < core->journal.committed; i++) {
        const JournalEvent *e = &core->journal.events[i];
        report->events_seen++;
        if (media->enabled != 0u && e->kind == TURN_EVENT_PHASE) {
            uint32_t phase = e->value[1] & 0xFFu;
            NeutralStatus s = NEUTRAL_OK;
            if (phase == (uint32_t)PHASE_DRAW) {
                s = plan_one(media, CUE_SUMMON, report);
            } else if (phase == (uint32_t)PHASE_BATTLE) {
                s = plan_one(media, CUE_ATTACK, report);
            }
            if (s != NEUTRAL_OK) {
                return s;
            }
        }
    }
    return NEUTRAL_OK;
}

NeutralStatus neutral_run(uint64_t seed, uint32_t max_turns, const uint8_t *answers, uint32_t answer_count,
                          const NeutralMedia *media, DuelCore *core, TurnResult *result, NeutralReport *report)
{
    if (media == NULL || core == NULL || result == NULL || report == NULL) {
        return NEUTRAL_INVALID_ARGUMENT;
    }
    if (turn_play(seed, max_turns, answers, answer_count, core, result) != TURN_OK) {
        return NEUTRAL_DUEL_FAILED;
    }
    return neutral_present(core, media, report);
}
