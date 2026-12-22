/* What the AI is allowed to know: an observation made only of the deciding player's masked view and legal actions.
 *
 * ai_observe is the one place where duel state is turned into AI input. It builds the viewer's view (zones/views: hidden cards
 * keep their place and lose their identity) and the legal list (ai/legal: opaque tokens), and copies both into an
 * AiObservation. The chooser functions take the observation and nothing else, so no code path hands the AI a ZoneTable, a
 * journal, an RNG cursor or an instance id of a hidden card. The observation is plain data with all padding zeroed: two duels that
 * differ only in invisible identities (a swapped opponent hand, a reordered deck) give byte-identical observations and so
 * identical decisions (scenario T25).
 *
 * Threading: pure; no allocation.
 */
#ifndef AI_VIEW_H
#define AI_VIEW_H

#include <stddef.h>
#include <stdint.h>

#include "../baseline/ai_baseline.h"
#include "../../core/state/views/duel_views.h"

#define AI_VIEW_MAX_ENTRIES 512u

typedef struct AiObservation {
    uint8_t self;                           /* the deciding player */
    uint32_t revision;                      /* of the pending decision */
    uint32_t view_count;
    ViewEntry view[AI_VIEW_MAX_ENTRIES];
    uint32_t action_count;
    LegalAction action[LEGAL_MAX_CHOICES + 1u];     /* the public part of the legal list; no source indexes */
} AiObservation;

typedef enum AiViewStatus {
    AIVIEW_OK = 0,
    AIVIEW_INVALID_ARGUMENT,    /* null pointer, or the view does not fit AI_VIEW_MAX_ENTRIES */
    AIVIEW_NOT_ACTOR,           /* the viewer is not the actor of the pending decision */
    AIVIEW_STALE,               /* the request does not match the pending decision */
    AIVIEW_NO_ACTIONS,          /* nothing legal: the duel cannot proceed */
    AIVIEW_BAD_STATE            /* the request names a card in no zone, or the view cannot be built */
} AiViewStatus;

/* Builds the observation of `viewer`. `host_list` (may be NULL) receives the full legal list including the private source
 * indexes, which stay with the host for legal_to_action; the observation never holds them (they would show which request
 * choice each sorted action came from). On failure `obs->action_count` and `obs->view_count` are 0. */
AiViewStatus ai_observe(const PendingDecision *pending, const DecisionRequest *request, const ZoneTable *table,
                        const TeamLayout *layout, PlayerId viewer, AiObservation *obs, LegalList *host_list);

/* The baseline decision on an observation: the index into obs->action. */
AiStatus ai_decide_first(const AiObservation *obs, uint32_t *index);
AiStatus ai_decide_seeded(const AiObservation *obs, DuelRng *ai_rng, uint32_t *index);

#endif
