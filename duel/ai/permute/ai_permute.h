/* Probe: the AI decides the same whatever the hidden cards are.
 *
 * The caller supplies a builder that fills an observation for permutation number k (k = 0..count-1), where the permutations only
 * rearrange cards the AI cannot see (the opponent's hand, the decks, face-down cards). ai_permute_check runs ai_decide on every
 * observation with the same score table and hints, and asks the same list of questions through the hidden-card gate
 * (ai_ask_instance) for each probe id. It reports the first permutation whose decision, source, diagnostic or any probe answer
 * differs from permutation 0, and what differed. No generator is used by the decision, so "the same seed" holds trivially:
 * the probe also fails if a decision depends on anything but the observation.
 *
 * Threading: pure; no allocation (the observation is built into one caller buffer reused for every permutation).
 */
#ifndef AI_PERMUTE_H
#define AI_PERMUTE_H

#include <stdint.h>

#include "../fallback/ai_fallback.h"
#include "../hidden/ai_hidden.h"

#define PERMUTE_MAX 24u
#define PERMUTE_PROBES_MAX 16u

/* Fills `obs` for permutation `k`. Returns 0 on success, nonzero to abort the probe. */
typedef int (*PermuteBuild)(void *user, uint32_t k, AiObservation *obs);

typedef enum PermuteStatus {
    PERMUTE_SAME = 0,           /* every permutation gave the same decision and the same answers */
    PERMUTE_DIFFERS,            /* `where` says which permutation and what */
    PERMUTE_INVALID_ARGUMENT,   /* null pointer, count outside 1..PERMUTE_MAX, too many probes, or a builder/decision failure */
    PERMUTE_BUILD_FAILED
} PermuteStatus;

typedef enum PermuteWhat {
    PW_NONE = 0,
    PW_DECISION,        /* the chosen action index, source or diagnostic differs */
    PW_PROBE            /* the answer to a hidden-card question differs */
} PermuteWhat;

typedef struct PermuteReport {
    uint32_t permutation;       /* the first permutation that differs from permutation 0 */
    PermuteWhat what;
    uint32_t probe;             /* index into `probes` when what is PW_PROBE */
} PermuteReport;

PermuteStatus ai_permute_check(PermuteBuild build, void *user, uint32_t count, AiObservation *scratch, const ScoreTable *table,
                               const AiHint *hints, uint32_t hint_count, const uint32_t *probes, uint32_t probe_count,
                               PermuteReport *report);

#endif
