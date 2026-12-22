#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_journal.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static Journal j;

static void test_commit_keeps_order_and_numbers(void)
{
    EventId a, b;
    JournalEvent e;
    journal_init(&j);
    CHECK(journal_count(&j) == 0u);
    CHECK(journal_begin(&j) == JOURNAL_OK);
    CHECK(journal_append(&j, 5u, 1u, 10u, 20u, &a) == JOURNAL_OK && a.value == 1u);
    CHECK(journal_append(&j, 6u, 2u, 0u, 0u, &b) == JOURNAL_OK && b.value == 2u);
    CHECK(journal_count(&j) == 0u);
    CHECK(journal_commit(&j) == JOURNAL_OK && journal_count(&j) == 2u);
    CHECK(journal_get(&j, 0u, &e) == JOURNAL_OK && e.kind == 5u && e.actor == 1u && e.value[0] == 10u && e.value[1] == 20u && e.id.value == 1u);
    CHECK(journal_get(&j, 1u, &e) == JOURNAL_OK && e.kind == 6u && e.id.value == 2u);
    PASS("commit_keeps_order_and_event_numbers");
}

static void test_discard_restores_numbering(void)
{
    EventId a, b;
    journal_init(&j);
    journal_begin(&j);
    journal_append(&j, 1u, 0u, 0u, 0u, &a);
    journal_commit(&j);
    journal_begin(&j);
    journal_append(&j, 2u, 0u, 0u, 0u, NULL);
    journal_append(&j, 3u, 0u, 0u, 0u, NULL);
    CHECK(journal_discard(&j) == JOURNAL_OK);
    CHECK(journal_count(&j) == 1u);
    journal_begin(&j);
    CHECK(journal_append(&j, 4u, 0u, 0u, 0u, &b) == JOURNAL_OK && b.value == 2u);
    journal_commit(&j);
    PASS("discard_drops_events_and_returns_their_ids");
}

static void test_transaction_state_errors(void)
{
    journal_init(&j);
    CHECK(journal_append(&j, 1u, 0u, 0u, 0u, NULL) == JOURNAL_NO_TRANSACTION);
    CHECK(journal_commit(&j) == JOURNAL_NO_TRANSACTION);
    CHECK(journal_discard(&j) == JOURNAL_NO_TRANSACTION);
    CHECK(journal_begin(&j) == JOURNAL_OK);
    CHECK(journal_begin(&j) == JOURNAL_TRANSACTION_OPEN);
    CHECK(journal_commit(&j) == JOURNAL_OK && journal_commit(&j) == JOURNAL_NO_TRANSACTION);
    PASS("transaction_calls_out_of_order_are_rejected");
}

static void test_null_and_bad_index(void)
{
    JournalEvent e;
    journal_init(NULL);
    journal_init(&j);
    CHECK(journal_begin(NULL) == JOURNAL_INVALID_ARGUMENT);
    CHECK(journal_append(NULL, 1u, 0u, 0u, 0u, NULL) == JOURNAL_INVALID_ARGUMENT);
    CHECK(journal_commit(NULL) == JOURNAL_INVALID_ARGUMENT);
    CHECK(journal_discard(NULL) == JOURNAL_INVALID_ARGUMENT);
    CHECK(journal_count(NULL) == 0u);
    CHECK(journal_get(NULL, 0u, &e) == JOURNAL_INVALID_ARGUMENT);
    CHECK(journal_get(&j, 0u, NULL) == JOURNAL_INVALID_ARGUMENT);
    CHECK(journal_get(&j, 0u, &e) == JOURNAL_INVALID_ARGUMENT);
    PASS("null_and_out_of_range_are_invalid_arguments");
}

static void test_staged_events_are_not_readable(void)
{
    JournalEvent e;
    journal_init(&j);
    journal_begin(&j);
    journal_append(&j, 1u, 0u, 0u, 0u, NULL);
    CHECK(journal_get(&j, 0u, &e) == JOURNAL_INVALID_ARGUMENT);
    PASS("staged_events_are_invisible_until_commit");
}

static void test_full_changes_nothing(void)
{
    EventId id = {0u};
    journal_init(&j);
    journal_begin(&j);
    for (uint32_t i = 0; i < JOURNAL_CAPACITY; i++) {
        CHECK(journal_append(&j, 1u, 0u, i, 0u, NULL) == JOURNAL_OK);
    }
    CHECK(journal_append(&j, 1u, 0u, 0u, 0u, &id) == JOURNAL_FULL && id.value == 0u && j.ids.last == JOURNAL_CAPACITY);
    CHECK(journal_commit(&j) == JOURNAL_OK && journal_count(&j) == JOURNAL_CAPACITY);
    journal_begin(&j);
    CHECK(journal_append(&j, 1u, 0u, 0u, 0u, NULL) == JOURNAL_FULL);
    PASS("full_journal_reports_full_and_changes_nothing");
}

static void test_exhausted_ids(void)
{
    journal_init(&j);
    j.ids.last = UINT32_MAX;
    journal_begin(&j);
    CHECK(journal_append(&j, 1u, 0u, 0u, 0u, NULL) == JOURNAL_EXHAUSTED && j.staged == 0u);
    PASS("exhausted_event_ids_are_reported");
}

static void test_every_kind_maps_to_one_trace_kind(void)
{
    CHECK(strcmp(journal_trace_kind(JOURNAL_KIND_DECISION), "decision") == 0 && strcmp(journal_trace_kind(JOURNAL_KIND_RNG), "rng") == 0);
    CHECK(strcmp(journal_trace_kind(JOURNAL_KIND_LIFE_POINTS), "event") == 0);
    for (uint16_t k = JOURNAL_KIND_PHASE; k <= JOURNAL_KIND_FINISHED; k++) {
        CHECK(journal_trace_kind(k) != NULL && strcmp(journal_trace_kind(k), "event") == 0);
    }
    CHECK(journal_trace_kind(JOURNAL_KIND_HASH) == NULL && journal_trace_kind(15u) == NULL && journal_trace_kind(65535u) == NULL);
    PASS("every_event_kind_has_one_trace_kind_and_unknown_codes_have_none");
}

int main(void)
{
    test_commit_keeps_order_and_numbers();
    test_discard_restores_numbering();
    test_transaction_state_errors();
    test_null_and_bad_index();
    test_staged_events_are_not_readable();
    test_full_changes_nothing();
    test_exhausted_ids();
    test_every_kind_maps_to_one_trace_kind();
    return 0;
}
