#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_actions.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static DuelCore core;
#define P(n) ((PlayerId){(n)})

static SubmittedDecision sub(uint32_t id, uint32_t rev, uint8_t actor)
{
    SubmittedDecision s = {{id}, rev, {actor}};
    return s;
}

static void test_init_and_open(void)
{
    core_init(NULL);
    core_init(&core);
    CHECK(core.revision == 0u && !core.pending.active && journal_count(&core.journal) == 0u);
    CHECK(core_open_decision(&core, (DecisionId){5u}, P(1u)) == SUBMIT_OK);
    CHECK(core.pending.active && core.pending.id.value == 5u && core.pending.revision == 1u && core.revision == 1u);
    CHECK(core_open_decision(&core, (DecisionId){6u}, P(0u)) == SUBMIT_INVALID_ARGUMENT);
    core_init(&core);
    CHECK(core_open_decision(&core, (DecisionId){0u}, P(0u)) == SUBMIT_INVALID_ARGUMENT);
    CHECK(core_open_decision(NULL, (DecisionId){1u}, P(0u)) == SUBMIT_INVALID_ARGUMENT);
    core.journal.committed = JOURNAL_CAPACITY;
    CHECK(core_open_decision(&core, (DecisionId){1u}, P(0u)) == SUBMIT_JOURNAL_ERROR);
    core_init(&core);
    core.journal.ids.last = UINT32_MAX;
    CHECK(core_open_decision(&core, (DecisionId){1u}, P(0u)) == SUBMIT_JOURNAL_ERROR);
    CHECK(!core.pending.active && core.revision == 0u);
    core_init(&core);
    core.revision = UINT32_MAX - 1u;
    CHECK(core_open_decision(&core, (DecisionId){1u}, P(0u)) == SUBMIT_REVISION_LIMIT && !core.pending.active);
    core.revision = UINT32_MAX;
    CHECK(core_open_decision(&core, (DecisionId){1u}, P(0u)) == SUBMIT_REVISION_LIMIT && !core.pending.active);
    PASS("a_decision_is_opened_once_with_the_next_revision");
}

static void test_accepted_action_is_journaled_and_closes_the_decision(void)
{
    Action a = {7u, {1u, 2u}};
    JournalEvent e;
    ValidateStatus why = VALIDATE_INVALID_ARGUMENT;
    core_init(&core);
    core_open_decision(&core, (DecisionId){5u}, P(1u));
    SubmittedDecision s = sub(5u, 1u, 1u);
    CHECK(duel_submit(&core, &s, &a, &why) == SUBMIT_OK && why == VALIDATE_OK);
    CHECK(journal_count(&core.journal) == 1u && journal_get(&core.journal, 0u, &e) == JOURNAL_OK);
    CHECK(e.kind == ACTION_EVENT_KIND && e.actor == 1u && e.value[0] == 5u && e.value[1] == 7u);
    CHECK(core.revision == 2u && !core.pending.active);
    CHECK(core.pending.id.value == 0u && core.pending.revision == 0u && core.pending.actor.value == 0u);   /* all zero when inactive */
    PASS("an_accepted_action_is_one_event_and_closes_the_decision");
}

static void test_the_same_submission_is_accepted_once(void)
{
    Action a = {7u, {0u, 0u}};
    ValidateStatus why;
    core_init(&core);
    core_open_decision(&core, (DecisionId){5u}, P(1u));
    SubmittedDecision s = sub(5u, 1u, 1u);
    CHECK(duel_submit(&core, &s, &a, NULL) == SUBMIT_OK);
    CHECK(duel_submit(&core, &s, &a, &why) == SUBMIT_STALE && why == VALIDATE_NO_PENDING);
    CHECK(journal_count(&core.journal) == 1u && core.revision == 2u);
    PASS("a_repeated_submission_is_stale_and_changes_nothing");
}

static void test_each_stale_reason_changes_nothing(void)
{
    Action a = {1u, {0u, 0u}};
    ValidateStatus why;
    DuelCore before;
    core_init(&core);
    core_open_decision(&core, (DecisionId){5u}, P(1u));
    memcpy(&before, &core, sizeof core);
    SubmittedDecision wrong_actor = sub(5u, 1u, 0u), wrong_rev = sub(5u, 9u, 1u), wrong_id = sub(6u, 1u, 1u);
    CHECK(duel_submit(&core, &wrong_actor, &a, &why) == SUBMIT_STALE && why == VALIDATE_WRONG_ACTOR);
    CHECK(duel_submit(&core, &wrong_rev, &a, &why) == SUBMIT_STALE && why == VALIDATE_WRONG_REVISION);
    CHECK(duel_submit(&core, &wrong_id, &a, &why) == SUBMIT_STALE && why == VALIDATE_WRONG_DECISION);
    CHECK(memcmp(&before, &core, sizeof core) == 0);
    PASS("rejected_submissions_leave_the_core_byte_for_byte_unchanged");
}

static void test_invalid_arguments(void)
{
    Action a = {1u, {0u, 0u}};
    SubmittedDecision s = sub(5u, 1u, 1u), zero = sub(0u, 1u, 1u);
    ValidateStatus why = VALIDATE_OK;
    core_init(&core);
    core_open_decision(&core, (DecisionId){5u}, P(1u));
    CHECK(duel_submit(NULL, &s, &a, NULL) == SUBMIT_INVALID_ARGUMENT);
    CHECK(duel_submit(&core, NULL, &a, NULL) == SUBMIT_INVALID_ARGUMENT);
    CHECK(duel_submit(&core, &s, NULL, NULL) == SUBMIT_INVALID_ARGUMENT);
    CHECK(duel_submit(&core, &zero, &a, &why) == SUBMIT_INVALID_ARGUMENT && why == VALIDATE_INVALID_ARGUMENT);
    CHECK(core.pending.active && core.revision == 1u);
    PASS("null_pointers_and_a_zero_decision_id_are_invalid");
}

static void test_journal_failures_and_revision_limit(void)
{
    Action a = {1u, {0u, 0u}};
    SubmittedDecision s = sub(5u, 1u, 1u);
    core_init(&core);
    core_open_decision(&core, (DecisionId){5u}, P(1u));
    journal_begin(&core.journal);                 /* a transaction left open elsewhere */
    CHECK(duel_submit(&core, &s, &a, NULL) == SUBMIT_JOURNAL_ERROR && core.pending.active && core.revision == 1u);
    journal_discard(&core.journal);
    for (uint32_t i = 0; i < JOURNAL_CAPACITY; i++) {
        journal_begin(&core.journal);
        journal_append(&core.journal, 9u, 0u, 0u, 0u, NULL);
        journal_commit(&core.journal);
    }
    CHECK(duel_submit(&core, &s, &a, NULL) == SUBMIT_JOURNAL_ERROR && core.pending.active && journal_count(&core.journal) == JOURNAL_CAPACITY);
    core_init(&core);
    core_open_decision(&core, (DecisionId){5u}, P(1u));
    core.revision = UINT32_MAX;
    core.pending.revision = UINT32_MAX;
    SubmittedDecision late = sub(5u, UINT32_MAX, 1u);
    CHECK(duel_submit(&core, &late, &a, NULL) == SUBMIT_REVISION_LIMIT && core.pending.active);
    PASS("journal_refusal_and_revision_exhaustion_leave_the_decision_open");
}

static void test_two_decisions_in_a_row(void)
{
    Action a = {1u, {0u, 0u}}, b = {2u, {0u, 0u}};
    core_init(&core);
    core_open_decision(&core, (DecisionId){1u}, P(0u));
    SubmittedDecision s1 = sub(1u, 1u, 0u);
    CHECK(duel_submit(&core, &s1, &a, NULL) == SUBMIT_OK);
    core_open_decision(&core, (DecisionId){2u}, P(1u));
    SubmittedDecision old = sub(1u, 1u, 0u), s2 = sub(2u, 3u, 1u);
    CHECK(duel_submit(&core, &old, &a, NULL) == SUBMIT_STALE);
    CHECK(duel_submit(&core, &s2, &b, NULL) == SUBMIT_OK);
    CHECK(journal_count(&core.journal) == 2u && core.revision == 4u);
    PASS("a_second_decision_has_its_own_revision_and_rejects_the_old_answer");
}

int main(void)
{
    test_init_and_open();
    test_accepted_action_is_journaled_and_closes_the_decision();
    test_the_same_submission_is_accepted_once();
    test_each_stale_reason_changes_nothing();
    test_invalid_arguments();
    test_journal_failures_and_revision_limit();
    test_two_decisions_in_a_row();
    return 0;
}
