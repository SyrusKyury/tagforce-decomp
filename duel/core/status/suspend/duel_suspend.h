/* Suspending and resuming every contribution of one source effect.
 *
 * When a continuous source loses eligibility (for example it is turned face down) all its contributions are withdrawn at once and
 * come back together when eligibility returns. Only ACTIVE contributions are suspended and only SUSPENDED ones resumed; an
 * EXPIRED one is never touched, so a status that expired while suspended is not resurrected by the resume and nothing expires
 * twice. Both calls are idempotent (a second call finds nothing to change and reports 0).
 * Deadlines are not touched here: a suspended status keeps ageing (see duel_time).
 * Unknown U-W07D-1: a contribution suspended for a different reason than its source (a single Suspended state, no reason code)
 * would be resumed together with its source; the spec's single lifecycle has no reason field.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_SUSPEND_H
#define DUEL_SUSPEND_H

#include <stdint.h>

#include "../model/duel_status.h"

typedef enum SuspendStatus { SUSPEND_OK = 0, SUSPEND_INVALID_ARGUMENT } SuspendStatus;

/* `changed` receives the number of contributions that changed state; may not be NULL. */
SuspendStatus status_suspend_source(StatusStore *store, uint32_t source_effect, uint32_t *changed);
SuspendStatus status_resume_source(StatusStore *store, uint32_t source_effect, uint32_t *changed);

#endif
