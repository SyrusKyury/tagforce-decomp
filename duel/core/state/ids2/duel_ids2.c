#include "duel_ids2.h"

#include <stddef.h>

/* Shared by the four issue functions: writes the next value to `value_out`. */
static Ids2Status next_value(IdSequence *sequence, uint32_t *value_out)
{
    if (sequence == NULL || value_out == NULL) {
        return IDS2_INVALID_ARGUMENT;
    }
    if (sequence->last == UINT32_MAX) {
        return IDS2_EXHAUSTED;
    }
    sequence->last += 1u;
    *value_out = sequence->last;
    return IDS2_OK;
}

void idseq_init(IdSequence *sequence)
{
    if (sequence != NULL) {
        sequence->last = 0u;
    }
}

Ids2Status event_id_issue(IdSequence *sequence, EventId *out)
{
    uint32_t v = 0u;
    if (out == NULL) {
        return IDS2_INVALID_ARGUMENT;
    }
    Ids2Status s = next_value(sequence, &v);
    if (s == IDS2_OK) {
        out->value = v;
    }
    return s;
}

Ids2Status group_id_issue(IdSequence *sequence, GroupId *out)
{
    uint32_t v = 0u;
    if (out == NULL) {
        return IDS2_INVALID_ARGUMENT;
    }
    Ids2Status s = next_value(sequence, &v);
    if (s == IDS2_OK) {
        out->value = v;
    }
    return s;
}

Ids2Status chain_link_id_issue(IdSequence *sequence, ChainLinkId *out)
{
    uint32_t v = 0u;
    if (out == NULL) {
        return IDS2_INVALID_ARGUMENT;
    }
    Ids2Status s = next_value(sequence, &v);
    if (s == IDS2_OK) {
        out->value = v;
    }
    return s;
}

Ids2Status decision_id_issue(IdSequence *sequence, DecisionId *out)
{
    uint32_t v = 0u;
    if (out == NULL) {
        return IDS2_INVALID_ARGUMENT;
    }
    Ids2Status s = next_value(sequence, &v);
    if (s == IDS2_OK) {
        out->value = v;
    }
    return s;
}

bool event_id_valid(EventId id) { return id.value != 0u; }
bool group_id_valid(GroupId id) { return id.value != 0u; }
bool chain_link_id_valid(ChainLinkId id) { return id.value != 0u; }
bool decision_id_valid(DecisionId id) { return id.value != 0u; }

bool event_id_equal(EventId a, EventId b) { return a.value == b.value; }
bool group_id_equal(GroupId a, GroupId b) { return a.value == b.value; }
bool chain_link_id_equal(ChainLinkId a, ChainLinkId b) { return a.value == b.value; }
bool decision_id_equal(DecisionId a, DecisionId b) { return a.value == b.value; }
