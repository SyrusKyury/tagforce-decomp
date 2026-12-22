#include <stdio.h>
#include <stdlib.h>

#include "duel_ids2.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static void test_init_and_first_ids(void)
{
    IdSequence s = {123u};
    EventId e;
    idseq_init(NULL);
    idseq_init(&s);
    CHECK(s.last == 0u);
    CHECK(event_id_issue(&s, &e) == IDS2_OK && e.value == 1u && s.last == 1u);
    PASS("init_restarts_and_first_id_is_one");
}

static void test_each_kind_counts_up(void)
{
    IdSequence s;
    EventId e1, e2;
    GroupId g1, g2;
    ChainLinkId c1, c2;
    DecisionId d1, d2;
    idseq_init(&s);
    CHECK(event_id_issue(&s, &e1) == IDS2_OK && event_id_issue(&s, &e2) == IDS2_OK && e2.value == e1.value + 1u);
    idseq_init(&s);
    CHECK(group_id_issue(&s, &g1) == IDS2_OK && group_id_issue(&s, &g2) == IDS2_OK && g1.value == 1u && g2.value == 2u);
    idseq_init(&s);
    CHECK(chain_link_id_issue(&s, &c1) == IDS2_OK && chain_link_id_issue(&s, &c2) == IDS2_OK && c2.value == 2u);
    idseq_init(&s);
    CHECK(decision_id_issue(&s, &d1) == IDS2_OK && decision_id_issue(&s, &d2) == IDS2_OK && d2.value == 2u);
    PASS("each_kind_issues_increasing_ids");
}

static void test_separate_sequences_do_not_shift(void)
{
    IdSequence events, decisions;
    EventId e;
    DecisionId d;
    idseq_init(&events);
    idseq_init(&decisions);
    CHECK(event_id_issue(&events, &e) == IDS2_OK && e.value == 1u);
    CHECK(decision_id_issue(&decisions, &d) == IDS2_OK && d.value == 1u);
    CHECK(decision_id_issue(&decisions, &d) == IDS2_OK);
    CHECK(event_id_issue(&events, &e) == IDS2_OK && e.value == 2u);
    PASS("issuing_another_kind_does_not_shift_event_numbers");
}

static void test_invalid_arguments_change_nothing(void)
{
    IdSequence s = {5u};
    EventId e = {77u};
    GroupId g = {77u};
    ChainLinkId c = {77u};
    DecisionId d = {77u};
    CHECK(event_id_issue(NULL, &e) == IDS2_INVALID_ARGUMENT && e.value == 77u);
    CHECK(event_id_issue(&s, NULL) == IDS2_INVALID_ARGUMENT && s.last == 5u);
    CHECK(group_id_issue(NULL, &g) == IDS2_INVALID_ARGUMENT && g.value == 77u);
    CHECK(group_id_issue(&s, NULL) == IDS2_INVALID_ARGUMENT && s.last == 5u);
    CHECK(chain_link_id_issue(NULL, &c) == IDS2_INVALID_ARGUMENT && c.value == 77u);
    CHECK(chain_link_id_issue(&s, NULL) == IDS2_INVALID_ARGUMENT && s.last == 5u);
    CHECK(decision_id_issue(NULL, &d) == IDS2_INVALID_ARGUMENT && d.value == 77u);
    CHECK(decision_id_issue(&s, NULL) == IDS2_INVALID_ARGUMENT && s.last == 5u);
    PASS("null_arguments_change_nothing");
}

static void test_exhaustion_does_not_wrap(void)
{
    IdSequence s = {UINT32_MAX};
    EventId e = {9u};
    GroupId g = {9u};
    ChainLinkId c = {9u};
    DecisionId d = {9u};
    CHECK(event_id_issue(&s, &e) == IDS2_EXHAUSTED && e.value == 9u && s.last == UINT32_MAX);
    CHECK(group_id_issue(&s, &g) == IDS2_EXHAUSTED && g.value == 9u);
    CHECK(chain_link_id_issue(&s, &c) == IDS2_EXHAUSTED && c.value == 9u);
    CHECK(decision_id_issue(&s, &d) == IDS2_EXHAUSTED && d.value == 9u);
    s.last = UINT32_MAX - 1u;
    CHECK(event_id_issue(&s, &e) == IDS2_OK && e.value == UINT32_MAX);
    PASS("exhaustion_is_reported_not_wrapped");
}

static void test_valid_and_equal(void)
{
    CHECK(!event_id_valid((EventId){0u}) && event_id_valid((EventId){1u}));
    CHECK(!group_id_valid((GroupId){0u}) && group_id_valid((GroupId){1u}));
    CHECK(!chain_link_id_valid((ChainLinkId){0u}) && chain_link_id_valid((ChainLinkId){1u}));
    CHECK(!decision_id_valid((DecisionId){0u}) && decision_id_valid((DecisionId){1u}));
    CHECK(event_id_equal((EventId){3u}, (EventId){3u}) && !event_id_equal((EventId){3u}, (EventId){4u}));
    CHECK(group_id_equal((GroupId){3u}, (GroupId){3u}) && !group_id_equal((GroupId){3u}, (GroupId){4u}));
    CHECK(chain_link_id_equal((ChainLinkId){3u}, (ChainLinkId){3u}) && !chain_link_id_equal((ChainLinkId){3u}, (ChainLinkId){4u}));
    CHECK(decision_id_equal((DecisionId){3u}, (DecisionId){3u}) && !decision_id_equal((DecisionId){3u}, (DecisionId){4u}));
    PASS("zero_is_invalid_and_equality_compares_values");
}

int main(void)
{
    test_init_and_first_ids();
    test_each_kind_counts_up();
    test_separate_sequences_do_not_shift();
    test_invalid_arguments_change_nothing();
    test_exhaustion_does_not_wrap();
    test_valid_and_equal();
    return 0;
}
