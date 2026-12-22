/* The one path by which a player's choice enters the duel.
 *
 * Everything a player can do arrives as an Action in duel_submit. The path is fixed: validate against the open decision
 * (actor, revision, decision id), open a journal transaction, record the decision as an event, commit, advance the
 * revision, close the decision. Nothing else changes the revision or closes a decision, so a replay that feeds the same
 * actions gets the same journal and the same revisions.
 *
 * "Accepted once": a decision is closed by the commit, so the same submission again finds no open decision and is
 * rejected as stale. A rejected submission changes nothing: not the journal, not the revision, not the open decision.
 *
 * Threading: one duel; not thread safe. No allocation (the journal is inside DuelCore).
 */
#ifndef DUEL_ACTIONS_H
#define DUEL_ACTIONS_H

#include <stdint.h>

#include "../journal/duel_journal.h"
#include "../../state/validate/duel_validate.h"

/* Journal kind code of an accepted decision: "decision" in trace/kinds/kinds.json. */
#define ACTION_EVENT_KIND ((uint16_t)JOURNAL_KIND_DECISION)

typedef struct Action {
    uint16_t kind;          /* what the player chose to do; the meaning is defined by the rules layer */
    uint32_t param[2];      /* chosen tokens, positions or amounts; meaning depends on kind */
} Action;

typedef struct DuelCore {
    Journal journal;
    PendingDecision pending;    /* the decision the duel waits for; inactive when none */
    uint32_t revision;          /* increases by one for every accepted action and every opened decision */
} DuelCore;

typedef enum SubmitStatus {
    SUBMIT_OK = 0,
    SUBMIT_INVALID_ARGUMENT,
    SUBMIT_STALE,           /* DECISION_STALE: see `reason` */
    SUBMIT_JOURNAL_ERROR,   /* the journal refused; nothing changed */
    SUBMIT_REVISION_LIMIT
} SubmitStatus;

/* Empties the core: no events, no decision, revision 0. */
void core_init(DuelCore *core);

/* Check before committing a rule. Include staged events and leave room for the answer. */
SubmitStatus core_check_decision(const DuelCore *core, DecisionId id);

/* Opens a decision for `actor`. The decision id must be valid and no decision may be open. Bumps the revision. */
SubmitStatus core_open_decision(DuelCore *core, DecisionId id, PlayerId actor);

/* The single submit path. `reason` (may be NULL) receives the validation result for stale rejections. */
SubmitStatus duel_submit(DuelCore *core, const SubmittedDecision *who, const Action *action, ValidateStatus *reason);

#endif
