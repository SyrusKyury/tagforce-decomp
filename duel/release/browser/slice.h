/* The card-engine slice: one scripted scenario that runs the parts of the custom card engine built so far, end to end, in one
 * process. It exists to prove that they work together and that the result is the same on every platform (native, wasm under
 * node, wasm in a browser), not to be the duel rules, which do not exist yet.
 *
 * Scenario (all data synthetic, no game data):
 *   1. a sandbox with the library guards, deterministic pairs and duel.random, effect registration, typed operations and queries;
 *   2. an effect file "welcome" is registered from Lua text ("Effect.trigger{...}"), validated by the host;
 *   3. player 0 normal-summons card 4 from the hand: the zone move and the journal event;
 *   4. the registered trigger (event normal_summon, scope "other", source card 6 on the field) fires: its resolve body proposes
 *      ctx:gain_lp(controller, 300); the cost-then-resolve runner applies it to the journal and the life points;
 *   5. scripts query the player's masked view (View.count / View.cards): the opponent's hand is counted, never named;
 *   6. player 1 (CPU) gets a decision: the legal list, the AI observation, a seeded baseline choice, the submission through the
 *      accept-once path and a duplicate submission answered with the same receipt;
 *   7. three bounded steps of a rule that draws a recorded die from the duel generator, advanced in chunks of two;
 *   8. a checkpoint is encoded and its state hash is the last line.
 * Glue that stands in for rules not written yet is marked "glue" in slice.c: the trigger match, the stored resolve body and the
 * decision request.
 *
 * Threading: one scenario at a time; static storage inside, so not reentrant.
 */
#ifndef SLICE_H
#define SLICE_H

#include <stddef.h>

typedef enum SliceStatus {
    SLICE_OK = 0,
    SLICE_INVALID_ARGUMENT,     /* null buffer or a buffer smaller than SLICE_MIN_OUTPUT */
    SLICE_STEP_FAILED           /* a step failed; the transcript ends with "FAILED step N: ..." */
} SliceStatus;

#define SLICE_MIN_OUTPUT 2048u

/* Runs the scenario and writes the transcript (text, newline separated, terminated) to `out`. The same seed always gives the same
 * transcript, byte for byte, on every platform. */
SliceStatus slice_run(unsigned long long seed, char *out, size_t capacity);

#endif
