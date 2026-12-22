#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_neutral.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#include "test_vectors.inc"

static const uint8_t ANSWERS[] = {TURN_ANSWER_NEXT, TURN_ANSWER_NEXT, TURN_ANSWER_END_TURN, TURN_ANSWER_NEXT, TURN_ANSWER_NEXT};

static DuelCore base_core;
static DuelCore core;
static DuelCore copy;
static TurnResult base_res;
static TurnResult res;
static NeutralReport rep;

enum { SC_VALID, SC_ABSENT, SC_CORRUPT, SC_OVERSIZED, SC_VIDEO, SC_AMBIGUOUS, SC_WORKER_DOWN, SC_DISABLED, SC_COUNT };

static uint8_t corrupt_gif[sizeof GIF_ANIM];

static NeutralMedia make(int sc)
{
    NeutralMedia m;
    MediaLimits l = {1024u, 1024u, 1024u * 1024u, 60u, 5000u, 16u * 1024u * 1024u};
    memset(&m, 0, sizeof m);
    m.limits = l;
    m.worker_up = 1u;
    m.enabled = 1u;
    m.set.slot[CUE_SUMMON].find = CUE_FOUND;
    m.set.slot[CUE_ATTACK].find = CUE_FOUND;
    m.data[CUE_SUMMON] = GIF_ANIM;
    m.size[CUE_SUMMON] = sizeof GIF_ANIM;
    m.data[CUE_ATTACK] = PNG_2X3;
    m.size[CUE_ATTACK] = sizeof PNG_2X3;
    switch (sc) {
    case SC_ABSENT:
        memset(&m.set, 0, sizeof m.set);
        break;
    case SC_CORRUPT:
        memcpy(corrupt_gif, GIF_ANIM, sizeof corrupt_gif);
        m.data[CUE_SUMMON] = corrupt_gif;
        m.size[CUE_SUMMON] = sizeof corrupt_gif - 5u;
        m.data[CUE_ATTACK] = corrupt_gif;
        m.size[CUE_ATTACK] = 7u;
        break;
    case SC_OVERSIZED:
        m.limits.max_width = 1u;
        break;
    case SC_VIDEO:
        m.set.slot[CUE_SUMMON].video = 1u;
        m.set.slot[CUE_ATTACK].video = 1u;
        break;
    case SC_AMBIGUOUS:
        m.set.slot[CUE_SUMMON].find = CUE_AMBIGUOUS;
        m.set.slot[CUE_ATTACK].find = CUE_AMBIGUOUS;
        break;
    case SC_WORKER_DOWN:
        m.worker_up = 0u;
        break;
    case SC_DISABLED:
        m.enabled = 0u;
        break;
    default:
        break;
    }
    return m;
}

static int same_journal(const DuelCore *a, const DuelCore *b)
{
    uint32_t i;
    if (a->journal.committed != b->journal.committed || a->revision != b->revision) {
        return 0;
    }
    for (i = 0u; i < a->journal.committed; i++) {
        const JournalEvent *x = &a->journal.events[i];
        const JournalEvent *y = &b->journal.events[i];
        if (x->id.value != y->id.value || x->kind != y->kind || x->actor != y->actor || x->value[0] != y->value[0] ||
            x->value[1] != y->value[1]) {
            return 0;
        }
    }
    return 1;
}

static void test_every_media_condition_gives_the_same_journal_digest_and_rng_events(void)
{
    int sc;
    static const uint64_t seeds[] = {1u, 77u, 123456789u};
    size_t k;
    for (k = 0u; k < sizeof seeds / sizeof seeds[0]; k++) {
        NeutralMedia none = make(SC_DISABLED);
        CHECK(turn_play(seeds[k], 4u, ANSWERS, 5u, &base_core, &base_res) == TURN_OK);
        for (sc = 0; sc < SC_COUNT; sc++) {
            NeutralMedia m = make(sc);
            CHECK(neutral_run(seeds[k], 4u, ANSWERS, 5u, &m, &core, &res, &rep) == NEUTRAL_OK);
            CHECK(res.digest == base_res.digest && res.events == base_res.events && res.turns == base_res.turns);
            CHECK(same_journal(&core, &base_core));
            CHECK(rep.events_seen == core.journal.committed);
        }
        CHECK(neutral_run(seeds[k], 4u, ANSWERS, 5u, &none, &core, &res, &rep) == NEUTRAL_OK && res.digest == base_res.digest);
    }
    PASS("every_media_condition_gives_the_same_journal_digest_and_rng_events");
}

static void test_presenting_does_not_change_a_single_byte_of_the_duel(void)
{
    int sc;
    CHECK(turn_play(5u, 3u, ANSWERS, 5u, &core, &res) == TURN_OK);
    for (sc = 0; sc < SC_COUNT; sc++) {
        NeutralMedia m = make(sc);
        memcpy(&copy, &core, sizeof core);
        CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
        CHECK(memcmp(&copy, &core, sizeof core) == 0);
    }
    PASS("presenting_does_not_change_a_single_byte_of_the_duel");
}

static void count_cues(uint32_t *draws, uint32_t *battles)
{
    uint32_t i;
    *draws = 0u;
    *battles = 0u;
    for (i = 0u; i < core.journal.committed; i++) {
        if (core.journal.events[i].kind == TURN_EVENT_PHASE) {
            uint32_t ph = core.journal.events[i].value[1] & 0xFFu;
            *draws += (ph == (uint32_t)PHASE_DRAW) ? 1u : 0u;
            *battles += (ph == (uint32_t)PHASE_BATTLE) ? 1u : 0u;
        }
    }
}

static void test_the_media_conditions_really_differ_in_what_is_shown(void)
{
    NeutralMedia m;
    uint32_t d;
    uint32_t b;
    uint32_t n;
    CHECK(turn_play(5u, 3u, ANSWERS, 5u, &core, &res) == TURN_OK);
    count_cues(&d, &b);
    n = d + b;
    CHECK(d == 3u && b >= 1u && n >= 4u);
    m = make(SC_VALID);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
    CHECK(rep.cues_planned == n && rep.played == n && rep.skipped == 0u && rep.warned == 0u);
    CHECK(rep.frames_shown == d * 3u + b * 1u);
    m = make(SC_ABSENT);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
    CHECK(rep.cues_planned == n && rep.played == 0u && rep.skipped == n && rep.warned == 0u);
    m = make(SC_CORRUPT);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
    CHECK(rep.played == 0u && rep.warned == n);
    m = make(SC_OVERSIZED);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
    CHECK(rep.played == 0u && rep.warned == n);
    m = make(SC_VIDEO);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
    CHECK(rep.played == 0u && rep.warned == n);
    m = make(SC_AMBIGUOUS);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
    CHECK(rep.played == 0u && rep.warned == n);
    m = make(SC_WORKER_DOWN);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
    CHECK(rep.played == 0u && rep.skipped == n && rep.warned == 0u);
    m = make(SC_DISABLED);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_OK);
    CHECK(rep.cues_planned == 0u && rep.events_seen == core.journal.committed);
    PASS("the_media_conditions_really_differ_in_what_is_shown");
}

static void test_a_failing_decision_script_is_reported_as_a_duel_failure_not_a_media_one(void)
{
    NeutralMedia m = make(SC_VALID);
    CHECK(neutral_run(1u, 0u, ANSWERS, 5u, &m, &core, &res, &rep) == NEUTRAL_DUEL_FAILED);
    PASS("a_failing_decision_script_is_reported_as_a_duel_failure_not_a_media_one");
}

static void test_bad_arguments_and_bad_media_limits_are_refused(void)
{
    NeutralMedia m = make(SC_VALID);
    CHECK(turn_play(5u, 1u, ANSWERS, 5u, &core, &res) == TURN_OK);
    CHECK(neutral_present(NULL, &m, &rep) == NEUTRAL_INVALID_ARGUMENT);
    CHECK(neutral_present(&core, NULL, &rep) == NEUTRAL_INVALID_ARGUMENT);
    CHECK(neutral_present(&core, &m, NULL) == NEUTRAL_INVALID_ARGUMENT);
    CHECK(neutral_run(1u, 1u, ANSWERS, 5u, NULL, &core, &res, &rep) == NEUTRAL_INVALID_ARGUMENT);
    CHECK(neutral_run(1u, 1u, ANSWERS, 5u, &m, NULL, &res, &rep) == NEUTRAL_INVALID_ARGUMENT);
    CHECK(neutral_run(1u, 1u, ANSWERS, 5u, &m, &core, NULL, &rep) == NEUTRAL_INVALID_ARGUMENT);
    CHECK(neutral_run(1u, 1u, ANSWERS, 5u, &m, &core, &res, NULL) == NEUTRAL_INVALID_ARGUMENT);
    memset(&m.limits, 0, sizeof m.limits);
    CHECK(neutral_present(&core, &m, &rep) == NEUTRAL_INVALID_ARGUMENT);
    PASS("bad_arguments_and_bad_media_limits_are_refused");
}

int main(void)
{
    test_every_media_condition_gives_the_same_journal_digest_and_rng_events();
    test_presenting_does_not_change_a_single_byte_of_the_duel();
    test_the_media_conditions_really_differ_in_what_is_shown();
    test_a_failing_decision_script_is_reported_as_a_duel_failure_not_a_media_one();
    test_bad_arguments_and_bad_media_limits_are_refused();
    return 0;
}
