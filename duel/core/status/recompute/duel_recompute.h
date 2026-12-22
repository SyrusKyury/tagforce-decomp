/* Effective value of a card statistic, recomputed from scratch.
 *
 * effective = clamp(base + sum of the values of the ACTIVE contributions of that kind whose beneficiary is exactly this card
 * incarnation, 0, STATUS_VALUE_MAX). Suspended and expired contributions add nothing, so suspension and resume change the result
 * without any saved "old value" to restore. The sum is taken in 64 bits, so many large contributions cannot wrap.
 * The result does not depend on the order contributions were created in (addition commutes); the number of contributions
 * considered is reported so a caller can show what produced the number.
 * Pure read: the store is not modified. Dependencies between contributions (a value that reads another statistic) and cycles are
 * later parts (W07-H); here a contribution value is a plain integer.
 *
 * Threading: reads only; safe for concurrent readers of an unchanging store. No allocation.
 */
#ifndef DUEL_RECOMPUTE_H
#define DUEL_RECOMPUTE_H

#include <stdint.h>

#include "../model/duel_status.h"

#define STATUS_VALUE_MAX 1000000000

typedef struct Effective {
    int32_t value;
    uint32_t contributions;     /* active contributions that were added */
    uint8_t clamped;            /* 1 when the sum was outside 0..STATUS_VALUE_MAX and was clamped */
} Effective;

typedef enum RecomputeStatus { RECOMPUTE_OK = 0, RECOMPUTE_INVALID_ARGUMENT } RecomputeStatus;

/* `base` must be within 0..STATUS_VALUE_MAX. `out` is zeroed on a non-OK status. */
RecomputeStatus status_effective(const StatusStore *store, CardRef card, StatusKind kind, int32_t base, Effective *out);

#endif
