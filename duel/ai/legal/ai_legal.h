/* The legal actions a deciding player may take, as the AI and a human UI see them.
 *
 * The rules layer states a DecisionRequest: the choices that are legal for the open decision (each names a kind, optionally a card
 * and an amount) and whether declining is allowed. legal_build turns it into a LegalList for one viewer:
 *   - only the actor of the pending decision gets a list, and only for the pending decision id and revision (a partner, a
 *     spectator or a stale request gets an error and no choices);
 *   - a card in a choice is replaced by an opaque `token` that encodes where it is (player, zone, position), never its instance
 *     id, so a hidden card in a legal choice reveals only that "a card at this place" can be chosen. `visible_instance` is the
 *     id only when the viewer may see that card (zones/views rule), else 0;
 *   - the list is sorted by (kind, token, amount) with exact duplicates removed, so the order in which the rules layer
 *     enumerated the choices cannot be read from it; a decline action (LEGAL_KIND_DECLINE) closes the list when allowed.
 * The AI chooses by `index`. legal_to_action maps the chosen index back to the Action for duel_submit (real instance id in
 * param[0]) using the private source index kept beside the public list.
 *
 * Threading: pure functions on their arguments; no allocation.
 */
#ifndef AI_LEGAL_H
#define AI_LEGAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../../core/execution/actions/duel_actions.h"
#include "../../core/state/zones/duel_zones.h"
#include "../../core/state/teams/duel_teams.h"

#define LEGAL_MAX_CHOICES 64u
#define LEGAL_KIND_DECLINE 0xFFFFu

typedef struct Choice {
    uint16_t kind;          /* meaning defined by the rules layer; below LEGAL_KIND_DECLINE */
    uint32_t instance;      /* the card the choice is about, 0 for none */
    uint32_t amount;        /* a number the choice carries (a position, a count), 0 for none */
} Choice;

typedef struct DecisionRequest {
    DecisionId id;
    PlayerId actor;
    uint32_t revision;
    bool optional;          /* declining is allowed */
    uint32_t count;
    Choice choice[LEGAL_MAX_CHOICES];
} DecisionRequest;

typedef struct LegalAction {
    uint32_t index;             /* position in the list; what the chooser answers with */
    uint16_t kind;
    uint32_t token;             /* 0 when the choice names no card; otherwise opaque and stable within one revision */
    uint32_t visible_instance;  /* the card's instance id when the viewer may see it, else 0 */
    uint32_t amount;
} LegalAction;

typedef struct LegalList {
    uint32_t count;
    LegalAction action[LEGAL_MAX_CHOICES + 1u];
    uint32_t source[LEGAL_MAX_CHOICES + 1u];    /* index into the request's choices; LEGAL_NO_SOURCE for decline. Not for the AI. */
} LegalList;

#define LEGAL_NO_SOURCE 0xFFFFFFFFu

typedef enum LegalStatus {
    LEGAL_OK = 0,
    LEGAL_INVALID_ARGUMENT,     /* null pointer, too many choices, a choice of kind LEGAL_KIND_DECLINE */
    LEGAL_NOT_ACTOR,            /* the viewer is not the actor of the pending decision */
    LEGAL_STALE,                /* no pending decision, or the request is for another id or revision */
    LEGAL_UNKNOWN_CARD,         /* a choice names a card that is in no zone: the rules layer is inconsistent */
    LEGAL_NO_ACTIONS            /* nothing to choose and declining is not allowed: the duel cannot proceed */
} LegalStatus;

/* Builds the list for `viewer`. On any non-OK status `list->count` is 0. */
LegalStatus legal_build(const PendingDecision *pending, const DecisionRequest *request, const ZoneTable *table,
                        PlayerId viewer, LegalList *list);

/* The Action to submit for the chosen `index`. LEGAL_INVALID_ARGUMENT when the index is out of range. Decline gives
 * Action{LEGAL_KIND_DECLINE, {0, 0}}; others Action{kind, {instance, amount}}. */
LegalStatus legal_to_action(const DecisionRequest *request, const LegalList *list, uint32_t index, Action *out);

#endif
