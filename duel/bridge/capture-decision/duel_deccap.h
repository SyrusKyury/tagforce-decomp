/* Capture of decisions without changing them.
 *
 * A decision is a request to a chooser (a player or an AI): who chooses, the list of legal choice tokens, and the answer, an ordered
 * list of tokens taken from that list. The host supplies the chooser as a callback. deccap_ask calls it exactly once with the request
 * exactly as given, checks the answer against the legal list, records the decision, and returns the answer unchanged.
 *
 * What is checked, and what is not: the answer must have 1..DECCAP_ANSWER_MAX tokens, each token in the legal list, none twice.
 * An answer that breaks this is reported (DECCAP_ILLEGAL_ANSWER) and NOT recorded as a decision and not returned: the engine
 * never sees an illegal answer through this path. (Whether the original game would accept a smaller or empty answer for an optional
 * decision is not known: unknown U-W12D-1.) A chooser failure is reported (DECCAP_CHOOSER_FAILED) and records nothing.
 * Capture off (cap == NULL) calls the chooser the same way and returns its answer after the same legality check.
 * The buffer is bounded (DECCAP_MAX); a full buffer drops the record and counts it, the decision itself still goes through.
 * deccap_format writes one record as a trace-envelope line (kind "decision"); the caller supplies seq, cause, revision, the rng cursor
 * and the state hash (64 lowercase hex digits). Tokens are written as "choice-<token>", the actor as "p<chooser>", the decision
 * id as "d<id>".
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_DECCAP_H
#define DUEL_DECCAP_H

#include <stddef.h>
#include <stdint.h>

#define DECCAP_MAX 64u
#define DECCAP_CHOICES_MAX 16u
#define DECCAP_ANSWER_MAX 8u

typedef struct CapturedRequest {
    uint32_t decision;          /* decision id */
    uint32_t chooser;           /* player 0..9 */
    uint32_t choice_count;
    uint32_t choice[DECCAP_CHOICES_MAX];     /* legal tokens */
} CapturedRequest;

typedef struct DecisionAnswer {
    uint32_t count;
    uint32_t token[DECCAP_ANSWER_MAX];
} DecisionAnswer;

typedef int (*HostChooser)(void *user, const CapturedRequest *request, DecisionAnswer *answer);   /* 0 = ok */

typedef struct DecisionRecord {
    CapturedRequest request;
    DecisionAnswer answer;
} DecisionRecord;

typedef struct DecisionCapture {
    uint32_t count;
    uint32_t dropped;
    DecisionRecord rec[DECCAP_MAX];
} DecisionCapture;

typedef enum DeccapStatus {
    DECCAP_OK = 0,
    DECCAP_INVALID_ARGUMENT,
    DECCAP_CHOOSER_FAILED,
    DECCAP_ILLEGAL_ANSWER,
    DECCAP_BUFFER_TOO_SMALL,
    DECCAP_NO_SUCH_RECORD
} DeccapStatus;

void deccap_init(DecisionCapture *cap);

/* `cap` may be NULL: capture off. */
DeccapStatus deccap_ask(DecisionCapture *cap, HostChooser chooser, void *user, const CapturedRequest *request,
                        DecisionAnswer *answer);

DeccapStatus deccap_format(const DecisionCapture *cap, uint32_t index, uint32_t seq, uint32_t cause, uint32_t revision, uint32_t rng_cursor,
                           const char *state_hash, char *buf, size_t buf_size);

#endif
