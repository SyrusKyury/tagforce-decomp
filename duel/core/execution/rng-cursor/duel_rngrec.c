#include "duel_rngrec.h"

#include <stddef.h>

RngRecStatus rngrec_draw_below(DuelRng *rng, Journal *journal, uint32_t bound, uint32_t *out)
{
    if (rng == NULL || journal == NULL || out == NULL || bound == 0u) {
        return RNGREC_INVALID_ARGUMENT;
    }
    if (!journal->open || journal->committed + journal->staged >= JOURNAL_CAPACITY) {
        return RNGREC_JOURNAL_ERROR;
    }
    uint32_t before = rng->cursor;
    uint32_t value = 0u;
    if (rng_below(rng, bound, &value) != RNG_OK) {
        rng->cursor = before;
        return RNGREC_RNG_ERROR;
    }
    if (journal_append(journal, (uint16_t)RNGREC_KIND, 0u, rng->cursor, value, NULL) != JOURNAL_OK) {
        rng->cursor = before;
        return RNGREC_JOURNAL_ERROR;
    }
    *out = value;
    return RNGREC_OK;
}

uint32_t rngrec_count(const Journal *journal)
{
    uint32_t n = 0u;
    if (journal == NULL) {
        return 0u;
    }
    for (uint32_t i = 0u; i < journal->committed; i++) {
        if (journal->events[i].kind == RNGREC_KIND) {
            n += 1u;
        }
    }
    return n;
}

RngRecStatus rngrec_replay(uint64_t seed, const Journal *journal, const uint32_t *bounds, size_t bound_count,
                           uint32_t *first_bad)
{
    if (journal == NULL || (bounds == NULL && bound_count != 0u)) {
        return RNGREC_INVALID_ARGUMENT;
    }
    DuelRng rng;
    rng_init(&rng, seed);
    size_t used = 0u;
    for (uint32_t i = 0u; i < journal->committed; i++) {
        const JournalEvent *e = &journal->events[i];
        if (e->kind != RNGREC_KIND) {
            continue;
        }
        if (used >= bound_count) {
            if (first_bad != NULL) {
                *first_bad = (uint32_t)used;
            }
            return RNGREC_BOUND_COUNT;
        }
        uint32_t value = 0u;
        if (bounds[used] == 0u || rng_below(&rng, bounds[used], &value) != RNG_OK) {
            if (first_bad != NULL) {
                *first_bad = (uint32_t)used;
            }
            return RNGREC_RNG_ERROR;
        }
        if (value != e->value[1]) {
            if (first_bad != NULL) {
                *first_bad = (uint32_t)used;
            }
            return RNGREC_VALUE_MISMATCH;
        }
        if (rng.cursor != e->value[0]) {
            if (first_bad != NULL) {
                *first_bad = (uint32_t)used;
            }
            return RNGREC_CURSOR_MISMATCH;
        }
        used += 1u;
    }
    if (used != bound_count) {
        if (first_bad != NULL) {
            *first_bad = (uint32_t)used;
        }
        return RNGREC_BOUND_COUNT;
    }
    return RNGREC_OK;
}
