/* One summon attempt and how it can be denied.
 *
 * Lifecycle (one terminal state, reached once):
 *   NEW        the attempt is announced; nothing has been paid or moved yet.
 *   ATTEMPTING the procedure has started: materials/tributes are paid (consumed). Responses and negation are possible here.
 *   terminal:  PREVENTED  denied from NEW, before anything was paid: nothing was lost, there is no summon "in progress";
 *              DENIED     negated while ATTEMPTING: the summon does not happen, the monster does not stay, and the paid materials
 *                         are NOT given back (the cost of the route stays spent);
 *              COMPLETED  the summon succeeded: the route's proper-summon fact is true.
 * Windows differ: SW_PRE (before payment, where a summon can be prevented), SW_ATTEMPT (while attempting, where it can be negated)
 * and SW_DONE (after a successful summon, where responses to the completed summon happen). A denial in one window is never
 * reported as in another, and the route window (ordinary, special, contact, fusion) is kept on the attempt.
 * Each terminal call after the first is refused, so no attempt is denied and completed, or denied twice.
 * Unknown U-W08H-1: whether TF1 offers the same windows to every route is not verified.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_DENIED_H
#define DUEL_DENIED_H

#include <stdint.h>

#include "../ordinary/duel_ordinary.h"

typedef enum AttemptState { ATT_NEW = 1, ATT_ATTEMPTING, ATT_PREVENTED, ATT_DENIED, ATT_COMPLETED } AttemptState;
typedef enum SummonWindow { SW_NONE = 0, SW_PRE = 1, SW_ATTEMPT, SW_DONE } SummonWindow;

typedef struct SummonAttempt {
    AttemptState state;
    uint32_t route_window;          /* WINDOW_ORDINARY / SPECIAL / CONTACT / FUSION */
    uint32_t paid;                  /* cards paid as tributes or materials */
    uint32_t denied_by;             /* effect key that prevented or negated, 0 if none */
    uint8_t proper;                 /* 1 only after COMPLETED */
} SummonAttempt;

typedef enum AttemptStatus { ATT_OK = 0, ATT_INVALID_ARGUMENT, ATT_BAD_STATE } AttemptStatus;

AttemptStatus attempt_init(SummonAttempt *a, uint32_t route_window);

/* NEW -> PREVENTED: nothing was paid. */
AttemptStatus attempt_prevent(SummonAttempt *a, uint32_t by_effect);

/* NEW -> ATTEMPTING with `paid` cards consumed. */
AttemptStatus attempt_pay(SummonAttempt *a, uint32_t paid);

/* ATTEMPTING -> DENIED: the paid cards stay spent. */
AttemptStatus attempt_deny(SummonAttempt *a, uint32_t by_effect);

/* ATTEMPTING -> COMPLETED. */
AttemptStatus attempt_complete(SummonAttempt *a);

/* The window that is open for this attempt now (SW_NONE once it is denied or prevented). */
SummonWindow attempt_window(const SummonAttempt *a);

/* The window in which a terminal denial happened: SW_PRE for PREVENTED, SW_ATTEMPT for DENIED, SW_NONE otherwise. */
SummonWindow attempt_denial_window(const SummonAttempt *a);

#endif
