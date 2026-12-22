#include <stdio.h>
#include <stdlib.h>

#include "duel_rng.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static void test_golden_vectors(void)
{
    /* Published SplitMix64 outputs for seed 0 and seed 1234567 (reference implementation by Vigna). */
    CHECK(rng_value_at(0u, 0u) == UINT64_C(0xE220A8397B1DCDAF));
    CHECK(rng_value_at(0u, 1u) == UINT64_C(0x6E789E6AA1B965F4));
    CHECK(rng_value_at(0u, 2u) == UINT64_C(0x06C45D188009454F));
    CHECK(rng_value_at(1234567u, 0u) == UINT64_C(0x599ED017FB08FC85));
    CHECK(rng_value_at(1234567u, 1u) == UINT64_C(0x2C73F08458540FA5));
    PASS("splitmix64_golden_vectors");
}

static void test_value_at_is_pure_and_order_free(void)
{
    uint64_t a = rng_value_at(42u, 1000u);
    (void)rng_value_at(42u, 3u);
    CHECK(rng_value_at(42u, 1000u) == a);
    CHECK(rng_value_at(42u, 1000u) != rng_value_at(43u, 1000u));
    CHECK(rng_value_at(UINT64_MAX, UINT32_MAX) == rng_value_at(UINT64_MAX, UINT32_MAX));
    PASS("value_at_is_a_pure_function_of_seed_and_index");
}

static void test_init_and_next(void)
{
    DuelRng r;
    uint32_t v = 0;
    CHECK(rng_init(NULL, 1u) == RNG_INVALID_ARGUMENT);
    CHECK(rng_init(&r, 0u) == RNG_OK && r.cursor == 0u && r.seed == 0u);
    CHECK(rng_next_u32(&r, &v) == RNG_OK && v == 0xE220A839u && r.cursor == 1u);
    CHECK(rng_next_u32(&r, &v) == RNG_OK && v == 0x6E789E6Au && r.cursor == 2u);
    PASS("next_takes_the_high_half_and_advances_the_cursor");
}

static void test_next_errors_change_nothing(void)
{
    DuelRng r = {5u, UINT32_MAX};
    uint32_t v = 77u;
    CHECK(rng_next_u32(&r, &v) == RNG_EXHAUSTED && v == 77u && r.cursor == UINT32_MAX);
    CHECK(rng_next_u32(NULL, &v) == RNG_INVALID_ARGUMENT);
    CHECK(rng_next_u32(&r, NULL) == RNG_INVALID_ARGUMENT);
    PASS("exhaustion_and_null_change_nothing");
}

static void test_seek_replays_exactly(void)
{
    DuelRng a, b;
    uint32_t va[10], vb[10];
    rng_init(&a, 99u);
    for (int i = 0; i < 10; i++) {
        rng_next_u32(&a, &va[i]);
    }
    rng_init(&b, 99u);
    CHECK(rng_seek(&b, 6u) == RNG_OK);
    for (int i = 6; i < 10; i++) {
        CHECK(rng_next_u32(&b, &vb[i]) == RNG_OK && vb[i] == va[i]);
    }
    CHECK(rng_seek(&b, 0u) == RNG_OK && rng_next_u32(&b, &vb[0]) == RNG_OK && vb[0] == va[0]);
    CHECK(rng_seek(NULL, 1u) == RNG_INVALID_ARGUMENT);
    PASS("seek_to_a_recorded_cursor_reproduces_the_draws");
}

static void test_below_range_and_arguments(void)
{
    DuelRng r;
    uint32_t v = 99u;
    rng_init(&r, 7u);
    CHECK(rng_below(&r, 0u, &v) == RNG_INVALID_ARGUMENT && v == 99u && r.cursor == 0u);
    CHECK(rng_below(NULL, 6u, &v) == RNG_INVALID_ARGUMENT);
    CHECK(rng_below(&r, 6u, NULL) == RNG_INVALID_ARGUMENT);
    for (int i = 0; i < 2000; i++) {
        CHECK(rng_below(&r, 6u, &v) == RNG_OK && v < 6u);
    }
    CHECK(rng_below(&r, 1u, &v) == RNG_OK && v == 0u);
    PASS("below_stays_in_range_and_checks_arguments");
}

static void test_below_is_unbiased_enough(void)
{
    DuelRng r;
    uint32_t v = 0, counts[6] = {0, 0, 0, 0, 0, 0};
    rng_init(&r, 2024u);
    for (int i = 0; i < 60000; i++) {
        rng_below(&r, 6u, &v);
        counts[v]++;
    }
    for (int k = 0; k < 6; k++) {
        CHECK(counts[k] > 9500u && counts[k] < 10500u);
    }
    PASS("below_six_is_uniform_within_five_percent");
}

static void test_below_rejection_is_replayable(void)
{
    /* A bound just above 2^31 rejects about half the raw draws; the cursor must still replay the result. */
    DuelRng a, b;
    uint32_t va = 0, vb = 0;
    rng_init(&a, 31337u);
    CHECK(rng_below(&a, 0x80000001u, &va) == RNG_OK);
    rng_init(&b, 31337u);
    CHECK(rng_below(&b, 0x80000001u, &vb) == RNG_OK && va == vb && a.cursor == b.cursor && a.cursor >= 1u);
    PASS("rejection_sampling_is_deterministic_and_reports_its_cursor");
}

static void test_below_exhaustion(void)
{
    DuelRng r = {1u, UINT32_MAX};
    uint32_t v = 5u;
    CHECK(rng_below(&r, 10u, &v) == RNG_EXHAUSTED && v == 5u && r.cursor == UINT32_MAX);
    PASS("below_reports_exhaustion");
}

static void test_exhaustion_after_rejection(void)
{
    DuelRng rng = {1u, UINT32_MAX - 1u};
    uint32_t value = 42u;

    /* The only remaining draw is below the rejection threshold for this bound. */
    CHECK(rng_below(&rng, 0x80000001u, &value) == RNG_EXHAUSTED);
    CHECK(rng.seed == 1u && rng.cursor == UINT32_MAX - 1u && value == 42u);

    /* A retry with a power-of-two bound can still consume that last draw. */
    CHECK(rng_below(&rng, 8u, &value) == RNG_OK);
    CHECK(rng.cursor == UINT32_MAX && value < 8u);
    PASS("exhaustion_after_rejection_preserves_last_draw");
}

int main(void)
{
    test_golden_vectors();
    test_value_at_is_pure_and_order_free();
    test_init_and_next();
    test_next_errors_change_nothing();
    test_seek_replays_exactly();
    test_below_range_and_arguments();
    test_below_is_unbiased_enough();
    test_below_rejection_is_replayable();
    test_below_exhaustion();
    test_exhaustion_after_rejection();
    return 0;
}
