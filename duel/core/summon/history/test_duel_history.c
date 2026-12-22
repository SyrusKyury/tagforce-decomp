#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_history.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static Journal j;
static SummonHistory h;

static SummonAttempt completed(uint32_t route)
{
    SummonAttempt a;
    CHECK(attempt_init(&a, route) == ATT_OK && attempt_pay(&a, 2u) == ATT_OK && attempt_complete(&a) == ATT_OK);
    return a;
}

static SummonAttempt denied(uint32_t route)
{
    SummonAttempt a;
    CHECK(attempt_init(&a, route) == ATT_OK && attempt_pay(&a, 2u) == ATT_OK && attempt_deny(&a, 5u) == ATT_OK);
    return a;
}

static void setup(void)
{
    journal_init(&j);
    history_init(&h);
    CHECK(journal_begin(&j) == JOURNAL_OK);
}

static void test_direct_and_effect_driven_summons_are_told_apart(void)
{
    SummonAttempt a = completed(WINDOW_SPECIAL), b = completed(WINDOW_FUSION);
    const SummonRecord *r;
    setup();
    CHECK(history_record(&h, &j, &a, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_OK);
    CHECK(history_record(&h, &j, &b, 11u, 1u, 1u, ORIGIN_BY_EFFECT, 77u) == HISTORY_OK);
    r = history_latest(&h, 10u, 1u);
    CHECK(r != NULL && r->origin == ORIGIN_DIRECT && r->responsible_effect == 0u && r->route_window == WINDOW_SPECIAL && r->completed && r->proper);
    r = history_latest(&h, 11u, 1u);
    CHECK(r != NULL && r->origin == ORIGIN_BY_EFFECT && r->responsible_effect == 77u && r->route_window == WINDOW_FUSION && r->player == 1u);
    PASS("a_direct_procedure_and_an_effect_driven_invocation_are_recorded_with_their_route_and_effect");
}

static void test_the_journal_event_carries_the_packed_fact(void)
{
    SummonAttempt a = completed(WINDOW_CONTACT);
    JournalEvent e;
    setup();
    CHECK(history_record(&h, &j, &a, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_OK);
    CHECK(journal_commit(&j) == JOURNAL_OK && journal_get(&j, 0u, &e) == JOURNAL_OK);
    CHECK(e.kind == SUMMON_EVENT_KIND && e.actor == 0u && e.value[0] == 10u);
    CHECK((e.value[1] & 0xFFu) == WINDOW_CONTACT && ((e.value[1] >> 8) & 0xFFu) == ORIGIN_DIRECT && ((e.value[1] >> 16) & 0xFFu) == 1u && ((e.value[1] >> 24) & 0xFFu) == 1u);
    PASS("each_record_appends_one_journal_event_with_route_origin_completion_and_proper_packed");
}

static void test_revival_needs_a_proper_summon_not_a_direct_transfer(void)
{
    SummonAttempt ok = completed(WINDOW_FUSION), no = denied(WINDOW_FUSION);
    setup();
    CHECK(history_record(&h, &j, &ok, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_OK);
    CHECK(history_record(&h, &j, &no, 11u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_OK);
    CHECK(history_revival_allowed(&h, 10u) == 1);                          /* properly summoned */
    CHECK(history_revival_allowed(&h, 11u) == 0);                          /* the summon was negated: not proper */
    CHECK(history_revival_allowed(&h, 12u) == 0 && history_latest(&h, 12u, 1u) == NULL);   /* sent to the graveyard directly: no record */
    ok.proper = 0u;                                                        /* completed, but without its procedure */
    CHECK(history_record(&h, &j, &ok, 13u, 1u, 0u, ORIGIN_BY_EFFECT, 9u) == HISTORY_OK);
    CHECK(history_latest(&h, 13u, 1u)->completed == 1u && history_revival_allowed(&h, 13u) == 0);
    PASS("revival_is_allowed_after_a_proper_summon_and_refused_after_a_negation_or_a_direct_transfer");
}

static void test_the_history_follows_the_card_to_the_graveyard(void)
{
    SummonAttempt ok = completed(WINDOW_FUSION), no = denied(WINDOW_FUSION);
    setup();
    CHECK(history_record(&h, &j, &ok, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_OK);
    CHECK(history_latest(&h, 10u, 1u) != NULL && history_latest(&h, 10u, 2u) == NULL);     /* in the graveyard it is incarnation 2 */
    CHECK(history_revival_allowed(&h, 10u) == 1);
    CHECK(history_record(&h, &j, &ok, 10u, 3u, 0u, ORIGIN_BY_EFFECT, 9u) == HISTORY_OK && history_revival_allowed(&h, 10u) == 1);
    CHECK(history_record(&h, &j, &no, 10u, 5u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_OK);      /* the latest summon was negated */
    CHECK(history_revival_allowed(&h, 10u) == 0);
    PASS("a_properly_summoned_card_can_be_revived_after_it_went_to_the_graveyard");
}

static void test_a_refused_record_changes_nothing(void)
{
    SummonAttempt ok = completed(WINDOW_SPECIAL), pre, prevented;
    SummonHistory before;
    Journal closed;
    setup();
    before = h;
    CHECK(attempt_init(&pre, WINDOW_SPECIAL) == ATT_OK);
    CHECK(attempt_init(&prevented, WINDOW_SPECIAL) == ATT_OK && attempt_prevent(&prevented, 1u) == ATT_OK);
    CHECK(history_record(&h, &j, &pre, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_INVALID_ARGUMENT);          /* not terminal */
    CHECK(history_record(&h, &j, &prevented, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_INVALID_ARGUMENT);    /* prevented: no summon to record */
    CHECK(history_record(&h, &j, &ok, 10u, 1u, 0u, ORIGIN_BY_EFFECT, 0u) == HISTORY_INVALID_ARGUMENT);        /* effect origin without effect */
    CHECK(history_record(&h, &j, &ok, 10u, 1u, 0u, ORIGIN_DIRECT, 4u) == HISTORY_INVALID_ARGUMENT);           /* direct with an effect */
    CHECK(history_record(&h, &j, &ok, 0u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_INVALID_ARGUMENT);
    CHECK(history_record(&h, &j, &ok, 10u, 0u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_INVALID_ARGUMENT);
    CHECK(history_record(&h, &j, &ok, 10u, 1u, 2u, ORIGIN_DIRECT, 0u) == HISTORY_INVALID_ARGUMENT);
    CHECK(history_record(&h, &j, &ok, 10u, 1u, 0u, (SummonOrigin)9, 0u) == HISTORY_INVALID_ARGUMENT);
    CHECK(history_record(NULL, &j, &ok, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_INVALID_ARGUMENT);
    CHECK(history_record(&h, NULL, &ok, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_INVALID_ARGUMENT);
    CHECK(history_record(&h, &j, NULL, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_INVALID_ARGUMENT);
    CHECK(memcmp(&h, &before, sizeof h) == 0 && j.staged == 0u);
    journal_init(&closed);                                                                                    /* no open transaction */
    CHECK(history_record(&h, &closed, &ok, 10u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_JOURNAL_ERROR && h.count == 0u);
    PASS("a_refused_record_changes_neither_the_history_nor_the_journal");
}

static void test_full_history_and_queries_on_null(void)
{
    SummonAttempt ok = completed(WINDOW_SPECIAL);
    setup();
    for (uint32_t i = 0u; i < HISTORY_MAX; i++) {
        if (j.staged >= 4000u) {
            CHECK(journal_commit(&j) == JOURNAL_OK && journal_begin(&j) == JOURNAL_OK);
        }
        CHECK(history_record(&h, &j, &ok, i + 1u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_OK);
    }
    CHECK(history_record(&h, &j, &ok, 999u, 1u, 0u, ORIGIN_DIRECT, 0u) == HISTORY_FULL && h.count == HISTORY_MAX);
    CHECK(history_latest(NULL, 1u, 1u) == NULL && history_revival_allowed(NULL, 1u) == 0);
    history_init(NULL);
    PASS("a_full_history_refuses_and_queries_on_nothing_answer_no");
}

int main(void)
{
    test_direct_and_effect_driven_summons_are_told_apart();
    test_the_journal_event_carries_the_packed_fact();
    test_revival_needs_a_proper_summon_not_a_direct_transfer();
    test_the_history_follows_the_card_to_the_graveyard();
    test_a_refused_record_changes_nothing();
    test_full_history_and_queries_on_null();
    return 0;
}
