#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_accept.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static AcceptSession s;

static SubmittedDecision who(uint32_t id, uint32_t revision, uint8_t actor)
{
    SubmittedDecision w = {{id}, revision, {actor}};
    return w;
}

static Action act(uint16_t kind, uint32_t p0)
{
    Action a = {kind, {p0, 0u}};
    return a;
}

/* The observable state of a session: counters, the pending decision and every committed event. */
static int same_state(const AcceptSession *a, const AcceptSession *b)
{
    if (a->receipts != b->receipts || a->has_last != b->has_last || a->core.revision != b->core.revision ||
        a->core.pending.active != b->core.pending.active || a->core.pending.id.value != b->core.pending.id.value ||
        a->core.pending.revision != b->core.pending.revision || a->core.pending.actor.value != b->core.pending.actor.value ||
        journal_count(&a->core.journal) != journal_count(&b->core.journal) || a->core.journal.ids.last != b->core.journal.ids.last ||
        a->core.journal.open != b->core.journal.open || a->core.journal.staged != b->core.journal.staged ||
        memcmp(&a->last, &b->last, sizeof a->last) != 0) {
        return 0;
    }
    return 1;
}

static void open(uint32_t id, uint8_t actor)
{
    DecisionId d = {id};
    PlayerId p = {actor};
    CHECK(accept_open_decision(&s, d, p) == SUBMIT_OK);
}

static void test_first_submission_gets_receipt_one(void)
{
    Receipt r;
    accept_init(&s);
    open(5u, 1u);
    SubmittedDecision w = who(5u, 1u, 1u);
    Action a = act(3u, 9u);
    CHECK(accept_submit(&s, &w, &a, &r, NULL) == ACCEPT_OK);
    CHECK(r.number == 1u && r.who.id.value == 5u && r.action.kind == 3u && r.revision_after == 2u && s.receipts == 1u);
    CHECK(journal_count(&s.core.journal) == 1u && !s.core.pending.active && s.core.revision == 2u);
    PASS("an_accepted_decision_gets_the_next_receipt_and_closes_the_decision");
}

static void test_duplicate_returns_the_same_receipt_and_changes_nothing(void)
{
    Receipt r1, r2;
    static AcceptSession before;
    accept_init(&s);
    open(5u, 1u);
    SubmittedDecision w = who(5u, 1u, 1u);
    Action a = act(3u, 9u);
    CHECK(accept_submit(&s, &w, &a, &r1, NULL) == ACCEPT_OK);
    before = s;
    for (int i = 0; i < 3; i++) {
        CHECK(accept_submit(&s, &w, &a, &r2, NULL) == ACCEPT_DUPLICATE);
        CHECK(memcmp(&r1, &r2, sizeof r1) == 0);
        CHECK(same_state(&before, &s));
    }
    PASS("the_same_submission_again_gets_the_original_receipt_and_changes_nothing");
}

static void test_conflicting_late_answer_is_stale_not_duplicate(void)
{
    ValidateStatus why = VALIDATE_OK;
    static AcceptSession before;
    accept_init(&s);
    open(5u, 1u);
    SubmittedDecision w = who(5u, 1u, 1u);
    Action a = act(3u, 9u);
    CHECK(accept_submit(&s, &w, &a, NULL, NULL) == ACCEPT_OK);
    before = s;
    Action other = act(4u, 9u);
    CHECK(accept_submit(&s, &w, &other, NULL, &why) == ACCEPT_STALE && why == VALIDATE_NO_PENDING && same_state(&before, &s));
    Action other_param = act(3u, 10u);
    CHECK(accept_submit(&s, &w, &other_param, NULL, &why) == ACCEPT_STALE && same_state(&before, &s));
    SubmittedDecision other_actor = who(5u, 1u, 0u);
    CHECK(accept_submit(&s, &other_actor, &a, NULL, &why) == ACCEPT_STALE && same_state(&before, &s));
    PASS("a_different_action_for_a_closed_decision_is_stale_and_not_a_duplicate");
}

static void test_wrong_player_revision_and_decision_change_nothing(void)
{
    ValidateStatus why = VALIDATE_OK;
    static AcceptSession before;
    accept_init(&s);
    open(5u, 1u);
    before = s;
    Action a = act(1u, 0u);
    SubmittedDecision wrong_actor = who(5u, 1u, 0u);
    SubmittedDecision wrong_rev = who(5u, 7u, 1u);
    SubmittedDecision wrong_id = who(6u, 1u, 1u);
    CHECK(accept_submit(&s, &wrong_actor, &a, NULL, &why) == ACCEPT_STALE && why == VALIDATE_WRONG_ACTOR && same_state(&before, &s));
    CHECK(accept_submit(&s, &wrong_rev, &a, NULL, &why) == ACCEPT_STALE && why == VALIDATE_WRONG_REVISION && same_state(&before, &s));
    CHECK(accept_submit(&s, &wrong_id, &a, NULL, &why) == ACCEPT_STALE && why == VALIDATE_WRONG_DECISION && same_state(&before, &s));
    SubmittedDecision zero = who(0u, 1u, 1u);
    CHECK(accept_submit(&s, &zero, &a, NULL, &why) == ACCEPT_INVALID_ARGUMENT && same_state(&before, &s));
    CHECK(s.core.pending.active);                       /* still waiting for the right answer */
    SubmittedDecision right = who(5u, 1u, 1u);
    CHECK(accept_submit(&s, &right, &a, NULL, NULL) == ACCEPT_OK && s.receipts == 1u);
    PASS("wrong_player_revision_decision_or_zero_id_change_nothing_and_the_decision_stays_open");
}

static void test_only_the_last_accepted_submission_is_remembered(void)
{
    ValidateStatus why = VALIDATE_OK;
    Receipt r;
    accept_init(&s);
    open(5u, 1u);
    SubmittedDecision w1 = who(5u, 1u, 1u);
    Action a1 = act(3u, 9u);
    CHECK(accept_submit(&s, &w1, &a1, NULL, NULL) == ACCEPT_OK);
    open(6u, 0u);
    SubmittedDecision w2 = who(6u, 3u, 0u);
    Action a2 = act(2u, 0u);
    CHECK(accept_submit(&s, &w2, &a2, &r, NULL) == ACCEPT_OK && r.number == 2u);
    CHECK(accept_submit(&s, &w2, &a2, &r, NULL) == ACCEPT_DUPLICATE && r.number == 2u);
    CHECK(accept_submit(&s, &w1, &a1, NULL, &why) == ACCEPT_STALE);           /* the first one is forgotten */
    CHECK(s.receipts == 2u);
    PASS("only_the_most_recent_accepted_submission_counts_as_a_duplicate");
}

static void test_a_new_pending_decision_with_the_same_ids_is_not_a_duplicate(void)
{
    accept_init(&s);
    open(5u, 1u);
    SubmittedDecision w = who(5u, 1u, 1u);
    Action a = act(3u, 9u);
    CHECK(accept_submit(&s, &w, &a, NULL, NULL) == ACCEPT_OK);
    open(5u, 1u);                                   /* the same id reopened at revision 3 */
    Receipt r;
    CHECK(accept_submit(&s, &w, &a, &r, NULL) == ACCEPT_STALE);       /* old revision seen: stale, not a duplicate */
    SubmittedDecision fresh = who(5u, 3u, 1u);
    CHECK(accept_submit(&s, &fresh, &a, &r, NULL) == ACCEPT_OK && r.number == 2u);
    PASS("a_reopened_decision_is_answered_afresh");
}

static void test_limits_and_arguments(void)
{
    Receipt r;
    accept_init(&s);
    open(5u, 1u);
    SubmittedDecision w = who(5u, 1u, 1u);
    Action a = act(1u, 0u);
    s.receipts = UINT32_MAX;
    static AcceptSession before;
    before = s;
    CHECK(accept_submit(&s, &w, &a, &r, NULL) == ACCEPT_LIMIT && same_state(&before, &s));
    s.receipts = 0u;
    CHECK(accept_submit(NULL, &w, &a, &r, NULL) == ACCEPT_INVALID_ARGUMENT);
    CHECK(accept_submit(&s, NULL, &a, &r, NULL) == ACCEPT_INVALID_ARGUMENT);
    CHECK(accept_submit(&s, &w, NULL, &r, NULL) == ACCEPT_INVALID_ARGUMENT);
    CHECK(accept_open_decision(NULL, (DecisionId){1u}, (PlayerId){0u}) == SUBMIT_INVALID_ARGUMENT);
    accept_init(NULL);
    /* A separate writer fills the journal after the decision opens. */
    accept_init(&s);
    open(5u, 1u);
    for (uint32_t i = 0u; i < JOURNAL_CAPACITY; i++) {
        CHECK(journal_begin(&s.core.journal) == JOURNAL_OK && journal_append(&s.core.journal, 9u, 0u, 0u, 0u, NULL) == JOURNAL_OK &&
              journal_commit(&s.core.journal) == JOURNAL_OK);
    }
    before = s;
    CHECK(accept_submit(&s, &w, &a, &r, NULL) == ACCEPT_JOURNAL_ERROR && same_state(&before, &s));

    /* A journal that is already full must prevent opening in the first place. */
    accept_init(&s);
    s.core.journal = before.core.journal;
    before = s;
    CHECK(accept_open_decision(&s, (DecisionId){5u}, (PlayerId){1u}) == SUBMIT_JOURNAL_ERROR);
    CHECK(same_state(&before, &s));
    PASS("an_exhausted_counter_a_full_journal_and_null_arguments_change_nothing");
}

int main(void)
{
    test_first_submission_gets_receipt_one();
    test_duplicate_returns_the_same_receipt_and_changes_nothing();
    test_conflicting_late_answer_is_stale_not_duplicate();
    test_wrong_player_revision_and_decision_change_nothing();
    test_only_the_last_accepted_submission_is_remembered();
    test_a_new_pending_decision_with_the_same_ids_is_not_a_duplicate();
    test_limits_and_arguments();
    return 0;
}
