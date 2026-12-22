/* Accept-once submission with a session receipt (DUEL-C-API.md: "each accepted command gets a session-scoped receipt").
 *
 * AcceptSession wraps a DuelCore and numbers every accepted decision: receipt 1, 2, 3... A client that did not see the answer
 * may send the same submission again. The session answers it with the same receipt and ACCEPT_DUPLICATE, without touching the
 * duel: the journal, the revision, the pending decision and the receipt counter stay exactly as they were. Only the most
 * recent accepted submission is remembered; anything older that is no longer pending is reported as stale.
 *
 * "The same submission" is the same decision id, revision seen, actor and action. The same decision id and revision with a
 * different action is NOT a duplicate: it is stale (the decision is closed), so a late conflicting answer cannot be mistaken for
 * the earlier one.
 *
 * A rejected submission (stale, wrong player, invalid) changes nothing. The receipt is stored with checkpoints by the caller
 * (the struct is plain data).
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_ACCEPT_H
#define DUEL_ACCEPT_H

#include <stdbool.h>
#include <stdint.h>

#include "../actions/duel_actions.h"

typedef struct Receipt {
    uint32_t number;            /* 1-based, increases by one per accepted decision */
    SubmittedDecision who;      /* what was accepted */
    Action action;
    uint32_t revision_after;    /* the duel revision once the decision was applied */
} Receipt;

typedef struct AcceptSession {
    DuelCore core;
    uint32_t receipts;          /* receipts issued so far */
    bool has_last;
    Receipt last;
} AcceptSession;

typedef enum AcceptStatus {
    ACCEPT_OK = 0,              /* applied; `receipt` is new */
    ACCEPT_DUPLICATE,           /* the previous accepted submission again; `receipt` is the original; nothing changed */
    ACCEPT_STALE,               /* see `reason`; nothing changed */
    ACCEPT_INVALID_ARGUMENT,
    ACCEPT_JOURNAL_ERROR,       /* nothing changed */
    ACCEPT_LIMIT                /* revision or receipt counter exhausted; nothing changed */
} AcceptStatus;

void accept_init(AcceptSession *session);

/* Opens a decision on the wrapped core (same rules as core_open_decision). */
SubmitStatus accept_open_decision(AcceptSession *session, DecisionId id, PlayerId actor);

/* `receipt` and `reason` may be NULL. `receipt` is written for ACCEPT_OK and ACCEPT_DUPLICATE only. */
AcceptStatus accept_submit(AcceptSession *session, const SubmittedDecision *who, const Action *action, Receipt *receipt,
                           ValidateStatus *reason);

#endif
