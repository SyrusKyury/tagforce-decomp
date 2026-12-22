#include "duel_rng.h"

#include <stddef.h>

#define RNG_GAMMA UINT64_C(0x9E3779B97F4A7C15)
#define RNG_MAX_REJECTIONS 64u

/* The SplitMix64 output function: three xor-shift-multiply rounds that spread every input bit. */
static uint64_t mix64(uint64_t z)
{
    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31);
}

uint64_t rng_value_at(uint64_t seed, uint32_t index)
{
    /* SplitMix64 adds the gamma before mixing, so draw 0 uses seed + gamma. Unsigned arithmetic wraps by definition. */
    return mix64(seed + ((uint64_t)index + 1u) * RNG_GAMMA);
}

RngStatus rng_init(DuelRng *rng, uint64_t seed)
{
    if (rng == NULL) {
        return RNG_INVALID_ARGUMENT;
    }
    rng->seed = seed;
    rng->cursor = 0u;
    return RNG_OK;
}

RngStatus rng_seek(DuelRng *rng, uint32_t cursor)
{
    if (rng == NULL) {
        return RNG_INVALID_ARGUMENT;
    }
    rng->cursor = cursor;
    return RNG_OK;
}

RngStatus rng_next_u32(DuelRng *rng, uint32_t *out)
{
    if (rng == NULL || out == NULL) {
        return RNG_INVALID_ARGUMENT;
    }
    if (rng->cursor == UINT32_MAX) {
        return RNG_EXHAUSTED;
    }
    *out = (uint32_t)(rng_value_at(rng->seed, rng->cursor) >> 32);
    rng->cursor += 1u;
    return RNG_OK;
}

RngStatus rng_below(DuelRng *rng, uint32_t bound, uint32_t *out)
{
    if (rng == NULL || out == NULL || bound == 0u) {
        return RNG_INVALID_ARGUMENT;
    }
    /* Raw values below `threshold` would make small remainders more likely, so they are discarded. */
    /* Exhaustion rolls back all draws in this call. Hitting the rejection
     * limit instead consumes the attempts, as specified by RNG_REJECTED. */
    const uint32_t initial_cursor = rng->cursor;
    uint32_t threshold = (uint32_t)(0u - bound) % bound;
    for (uint32_t attempt = 0u; attempt < RNG_MAX_REJECTIONS; attempt++) {
        uint32_t raw = 0u;
        RngStatus status = rng_next_u32(rng, &raw);
        if (status != RNG_OK) {
            rng->cursor = initial_cursor;
            return status;
        }
        if (raw >= threshold) {
            *out = raw % bound;
            return RNG_OK;
        }
    }
    return RNG_REJECTED;
}
