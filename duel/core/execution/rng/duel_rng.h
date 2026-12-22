/* Deterministic, replayable random numbers for a duel.
 *
 * The generator is counter based: draw number `i` of a seed is a pure function of (seed, i), the SplitMix64 sequence. So the
 * whole state of the generator is two integers, the seed and the CURSOR (how many raw draws were taken). A replay needs
 * only the seed and the cursor, and can jump to any cursor without replaying the draws before it.
 *
 * Contract: same seed, same sequence of calls, same results on every platform. The cursor counts raw 32-bit draws; a
 * bounded draw may consume more than one raw draw (rejection sampling keeps it unbiased), so code that records cursors
 * must record the cursor after the call, not predict it.
 *
 * Failure effects: on any non-OK status neither the generator nor the output changes, except RNG_REJECTED which has
 * consumed raw draws and says so through the cursor.
 *
 * Threading: a generator belongs to one duel and is not thread safe. No allocation, no global state, no clock.
 */
#ifndef DUEL_RNG_H
#define DUEL_RNG_H

#include <stdint.h>

typedef enum RngStatus {
    RNG_OK = 0,
    RNG_INVALID_ARGUMENT,   /* null pointer or a bound of zero */
    RNG_EXHAUSTED,          /* the cursor is at its maximum; no draw was taken */
    RNG_REJECTED            /* 64 raw draws in a row were rejected (probability below 2^-64); the cursor advanced */
} RngStatus;

typedef struct DuelRng {
    uint64_t seed;
    uint32_t cursor;
} DuelRng;

/* The raw 64-bit value of draw number `index` (0-based) of `seed`. Pure; the reference for the golden vectors. */
uint64_t rng_value_at(uint64_t seed, uint32_t index);

/* Starts a generator at cursor 0. */
RngStatus rng_init(DuelRng *rng, uint64_t seed);

/* Moves the cursor to an earlier or later position, for replay. Never fails except on a null pointer. */
RngStatus rng_seek(DuelRng *rng, uint32_t cursor);

/* One raw 32-bit draw: the high half of draw number `cursor`; the cursor advances by one. */
RngStatus rng_next_u32(DuelRng *rng, uint32_t *out);

/* A value in 0..bound-1 with no modulo bias. `bound` must be nonzero. */
RngStatus rng_below(DuelRng *rng, uint32_t bound, uint32_t *out);

#endif
