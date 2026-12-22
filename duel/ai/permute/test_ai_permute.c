#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ai_permute.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ZoneTable table;
static TeamLayout layout;
static PendingDecision pending;
static DecisionRequest req;

static void put(uint32_t id, uint8_t player, ZoneKind kind, uint32_t pos)
{
    InstanceId i = {id};
    ZoneId z = {player, (uint8_t)kind};
    CHECK(zones_place(&table, i, z, pos) == ZONES_OK);
}

/* The opponent's three hand cards are the same set in every permutation; only their order changes. */
static const uint32_t HAND[3] = {13u, 14u, 16u};

typedef struct Leak {
    uint32_t decision_leak_at;      /* permutation where the legal list is changed by a hidden fact (UINT32_MAX = never) */
    uint32_t probe_leak_at;         /* permutation where a hidden card becomes visible */
} Leak;

static int build(void *user, uint32_t k, AiObservation *out)
{
    const Leak *leak = (const Leak *)user;
    PlayerId me = {0u};
    uint32_t i;
    CHECK(zones_init(&table, 2u) == ZONES_OK && teams_layout_init(&layout, 2u) == TEAMS_OK);
    put(4u, 0u, ZONE_HAND, 0u);
    put(6u, 0u, ZONE_MONSTER, 0u);
    for (i = 0u; i < 3u; i++) {
        put(HAND[(i + k) % 3u], 1u, ZONE_HAND, i);
    }
    put(15u, 1u, ZONE_MONSTER, 1u);
    pending.active = true;
    pending.id.value = 1u;
    pending.revision = 1u;
    pending.actor.value = 0u;
    memset(&req, 0, sizeof req);
    req.id.value = 1u;
    req.revision = 1u;
    req.actor.value = 0u;
    req.optional = true;
    req.choice[0] = (Choice){1u, 4u, 0u};
    req.choice[1] = (Choice){2u, 15u, 0u};
    req.choice[2] = (Choice){2u, 13u, 0u};
    req.choice[3] = (Choice){3u, 0u, 500u};
    req.count = 4u;
    CHECK(ai_observe(&pending, &req, &table, &layout, me, out, NULL) == AIVIEW_OK);
    if (leak != NULL && k == leak->decision_leak_at) {
        out->action[2].kind = 1u;           /* a fact about the hidden card changes what the list offers */
    }
    if (leak != NULL && k == leak->probe_leak_at) {
        for (i = 0u; i < out->view_count; i++) {
            if (out->view[i].instance == 0u) {
                out->view[i].instance = 13u;
                break;
            }
        }
    }
    return 0;
}

static int build_fails(void *user, uint32_t k, AiObservation *out)
{
    (void)user;
    (void)out;
    return k == 2u ? 1 : 0;
}

static ScoreTable weights(void)
{
    ScoreTable t;
    memset(&t, 0, sizeof t);
    t.base[1] = 50;
    t.base[2] = 30;
    t.base[3] = -10;
    t.unknown_kind = -100;
    t.own_card_bonus = 5;
    t.opponent_card_bonus = 20;
    t.amount_weight = -1;
    return t;
}

static const uint32_t PROBES[4] = {13u, 14u, 16u, 4u};
static AiObservation scratch;

static void test_permuting_hidden_cards_changes_neither_decision_nor_answers(void)
{
    Leak none = {UINT32_MAX, UINT32_MAX};
    PermuteReport rep;
    ScoreTable t = weights();
    CHECK(ai_permute_check(build, &none, 3u, &scratch, &t, NULL, 0u, PROBES, 4u, &rep) == PERMUTE_SAME);
    CHECK(rep.what == PW_NONE);
    PASS("permuting_hidden_cards_changes_neither_decision_nor_answers");
}

static void test_hints_do_not_open_a_difference(void)
{
    Leak none = {UINT32_MAX, UINT32_MAX};
    PermuteReport rep;
    ScoreTable t = weights();
    AiHint h = {3u, 25};
    CHECK(ai_permute_check(build, &none, 3u, &scratch, &t, &h, 1u, PROBES, 4u, &rep) == PERMUTE_SAME);
    PASS("hints_do_not_open_a_difference");
}

static void test_a_decision_that_depends_on_a_hidden_fact_is_reported_with_its_permutation(void)
{
    Leak leak = {2u, UINT32_MAX};
    PermuteReport rep;
    ScoreTable t = weights();
    CHECK(ai_permute_check(build, &leak, 3u, &scratch, &t, NULL, 0u, PROBES, 4u, &rep) == PERMUTE_DIFFERS);
    CHECK(rep.permutation == 2u && rep.what == PW_DECISION);
    PASS("a_decision_that_depends_on_a_hidden_fact_is_reported_with_its_permutation");
}

static void test_a_hidden_card_that_becomes_readable_is_reported_as_a_probe_difference(void)
{
    Leak leak = {UINT32_MAX, 1u};
    PermuteReport rep;
    ScoreTable t = weights();
    CHECK(ai_permute_check(build, &leak, 3u, &scratch, &t, NULL, 0u, PROBES, 4u, &rep) == PERMUTE_DIFFERS);
    CHECK(rep.permutation == 1u && rep.what == PW_PROBE && rep.probe == 0u);
    PASS("a_hidden_card_that_becomes_readable_is_reported_as_a_probe_difference");
}

static void test_the_first_differing_permutation_is_the_one_reported(void)
{
    Leak leak = {2u, 1u};
    PermuteReport rep;
    ScoreTable t = weights();
    CHECK(ai_permute_check(build, &leak, 3u, &scratch, &t, NULL, 0u, PROBES, 4u, &rep) == PERMUTE_DIFFERS);
    CHECK(rep.permutation == 1u && rep.what == PW_PROBE);
    PASS("the_first_differing_permutation_is_the_one_reported");
}

static void test_a_builder_failure_stops_the_probe(void)
{
    PermuteReport rep;
    ScoreTable t = weights();
    CHECK(ai_permute_check(build_fails, NULL, 4u, &scratch, &t, NULL, 0u, NULL, 0u, &rep) == PERMUTE_BUILD_FAILED);
    CHECK(rep.permutation == 2u);
    PASS("a_builder_failure_stops_the_probe");
}

static void test_bad_arguments_are_refused(void)
{
    Leak none = {UINT32_MAX, UINT32_MAX};
    PermuteReport rep;
    ScoreTable t = weights();
    CHECK(ai_permute_check(NULL, &none, 3u, &scratch, &t, NULL, 0u, NULL, 0u, &rep) == PERMUTE_INVALID_ARGUMENT);
    CHECK(ai_permute_check(build, &none, 0u, &scratch, &t, NULL, 0u, NULL, 0u, &rep) == PERMUTE_INVALID_ARGUMENT);
    CHECK(ai_permute_check(build, &none, PERMUTE_MAX + 1u, &scratch, &t, NULL, 0u, NULL, 0u, &rep) == PERMUTE_INVALID_ARGUMENT);
    CHECK(ai_permute_check(build, &none, 3u, &scratch, &t, NULL, 0u, PROBES, PERMUTE_PROBES_MAX + 1u, &rep) ==
          PERMUTE_INVALID_ARGUMENT);
    CHECK(ai_permute_check(build, &none, 3u, &scratch, &t, NULL, 0u, NULL, 1u, &rep) == PERMUTE_INVALID_ARGUMENT);
    CHECK(ai_permute_check(build, &none, 3u, &scratch, &t, NULL, 2u, NULL, 0u, &rep) == PERMUTE_INVALID_ARGUMENT);
    CHECK(ai_permute_check(build, &none, 3u, NULL, &t, NULL, 0u, NULL, 0u, &rep) == PERMUTE_INVALID_ARGUMENT);
    CHECK(ai_permute_check(build, &none, 3u, &scratch, &t, NULL, 0u, NULL, 0u, NULL) == PERMUTE_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused");
}

int main(void)
{
    test_permuting_hidden_cards_changes_neither_decision_nor_answers();
    test_hints_do_not_open_a_difference();
    test_a_decision_that_depends_on_a_hidden_fact_is_reported_with_its_permutation();
    test_a_hidden_card_that_becomes_readable_is_reported_as_a_probe_difference();
    test_the_first_differing_permutation_is_the_one_reported();
    test_a_builder_failure_stops_the_probe();
    test_bad_arguments_are_refused();
    return 0;
}
