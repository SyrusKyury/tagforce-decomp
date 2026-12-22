#include "duel_journal.h"

#include <stddef.h>

const char *journal_trace_kind(uint16_t kind)
{
    switch (kind) {
    case JOURNAL_KIND_DECISION:
        return "decision";
    case JOURNAL_KIND_RNG:
        return "rng";
    case JOURNAL_KIND_LIFE_POINTS:
    case JOURNAL_KIND_PHASE:
    case JOURNAL_KIND_SUMMON:
    case JOURNAL_KIND_DRAW:
    case JOURNAL_KIND_ATTACK:
    case JOURNAL_KIND_DESTROYED:
    case JOURNAL_KIND_FINISHED:
    case JOURNAL_KIND_POSITION:
    case JOURNAL_KIND_PARTNER:
    case JOURNAL_KIND_MOVED:
    case JOURNAL_KIND_SET:
    case JOURNAL_KIND_ACTIVATED:
    case JOURNAL_KIND_RESOLVED:
    case JOURNAL_KIND_FLIPPED:
        return "event";
    case JOURNAL_KIND_HASH:
    default:
        return NULL;
    }
}

void journal_init(Journal *journal)
{
    if (journal == NULL) {
        return;
    }
    journal->committed = 0u;
    journal->staged = 0u;
    journal->open = false;
    journal->ids_at_begin = 0u;
    idseq_init(&journal->ids);
}

JournalStatus journal_begin(Journal *journal)
{
    if (journal == NULL) {
        return JOURNAL_INVALID_ARGUMENT;
    }
    if (journal->open) {
        return JOURNAL_TRANSACTION_OPEN;
    }
    journal->open = true;
    journal->staged = 0u;
    journal->ids_at_begin = journal->ids.last;
    return JOURNAL_OK;
}

JournalStatus journal_append(Journal *journal, uint16_t kind, uint8_t actor, uint32_t v0, uint32_t v1, EventId *out_id)
{
    if (journal == NULL) {
        return JOURNAL_INVALID_ARGUMENT;
    }
    if (!journal->open) {
        return JOURNAL_NO_TRANSACTION;
    }
    if (journal->committed + journal->staged >= JOURNAL_CAPACITY) {
        return JOURNAL_FULL;
    }
    EventId id = {0u};
    if (event_id_issue(&journal->ids, &id) != IDS2_OK) {
        return JOURNAL_EXHAUSTED;
    }
    JournalEvent *slot = &journal->events[journal->committed + journal->staged];
    slot->id = id;
    slot->kind = kind;
    slot->actor = actor;
    slot->value[0] = v0;
    slot->value[1] = v1;
    journal->staged += 1u;
    if (out_id != NULL) {
        *out_id = id;
    }
    return JOURNAL_OK;
}

JournalStatus journal_commit(Journal *journal)
{
    if (journal == NULL) {
        return JOURNAL_INVALID_ARGUMENT;
    }
    if (!journal->open) {
        return JOURNAL_NO_TRANSACTION;
    }
    journal->committed += journal->staged;
    journal->staged = 0u;
    journal->open = false;
    return JOURNAL_OK;
}

JournalStatus journal_discard(Journal *journal)
{
    if (journal == NULL) {
        return JOURNAL_INVALID_ARGUMENT;
    }
    if (!journal->open) {
        return JOURNAL_NO_TRANSACTION;
    }
    journal->ids.last = journal->ids_at_begin;
    journal->staged = 0u;
    journal->open = false;
    return JOURNAL_OK;
}

uint32_t journal_count(const Journal *journal)
{
    return journal == NULL ? 0u : journal->committed;
}

JournalStatus journal_get(const Journal *journal, uint32_t index, JournalEvent *out)
{
    if (journal == NULL || out == NULL || index >= journal->committed) {
        return JOURNAL_INVALID_ARGUMENT;
    }
    *out = journal->events[index];
    return JOURNAL_OK;
}
