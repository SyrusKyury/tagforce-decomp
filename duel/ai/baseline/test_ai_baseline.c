#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ai_baseline.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static LegalList make(uint32_t normal, int with_decline)
{
    LegalList l;
    memset(&l, 0, sizeof l);
    for (uint32_t i = 0u; i < normal; i++) {
        l.action[i].index = i;
        l.action[i].kind = (uint16_t)(i + 1u);
        l.source[i] = i;
    }
    l.count = normal;
    if (with_decline) {
        l.action[normal].index = normal;
        l.action[normal].kind = LEGAL_KIND_DECLINE;
        l.source[normal] = LEGAL_NO_SOURCE;
        l.count = normal + 1u;
    }
    return l;
}

static void test_first_picks_the_first_real_action(void)
{
    uint32_t idx = 99u;
    LegalList l = make(3u, 1);
    CHECK(ai_choose_first(&l, &idx) == AI_OK && idx == 0u);
    LegalList d = make(0u, 1);
    CHECK(ai_choose_first(&d, &idx) == AI_OK && idx == 0u && d.action[idx].kind == LEGAL_KIND_DECLINE);
    LegalList one = make(1u, 0);
    CHECK(ai_choose_first(&one, &idx) == AI_OK && idx == 0u);
    PASS("first_chooses_the_first_non_decline_action_and_declines_only_when_forced");
}

static void test_seeded_always_returns_a_legal_non_decline_index(void)
{
    DuelRng r;
    uint32_t idx = 0u;
    CHECK(rng_init(&r, 77u) == RNG_OK);
    LegalList l = make(5u, 1);
    uint32_t seen[6] = {0u, 0u, 0u, 0u, 0u, 0u};
    for (int i = 0; i < 300; i++) {
        CHECK(ai_choose_seeded(&l, &r, &idx) == AI_OK && idx < l.count && l.action[idx].kind != LEGAL_KIND_DECLINE);
        seen[idx]++;
    }
    for (int i = 0; i < 5; i++) {
        CHECK(seen[i] > 20u);
    }
    CHECK(seen[5] == 0u);
    LegalList d = make(0u, 1);
    CHECK(ai_choose_seeded(&d, &r, &idx) == AI_OK && idx == 0u);
    PASS("seeded_picks_among_the_real_actions_and_never_the_decline_unless_alone");
}

static void test_seeded_is_reproducible_and_uses_only_its_own_generator(void)
{
    DuelRng a, b, duel;
    uint32_t ia[40], ib[40];
    LegalList l = make(4u, 0);
    CHECK(rng_init(&a, 5u) == RNG_OK && rng_init(&b, 5u) == RNG_OK && rng_init(&duel, 9u) == RNG_OK);
    DuelRng duel_before = duel;
    for (int i = 0; i < 40; i++) {
        CHECK(ai_choose_seeded(&l, &a, &ia[i]) == AI_OK && ai_choose_seeded(&l, &b, &ib[i]) == AI_OK);
    }
    CHECK(memcmp(ia, ib, sizeof ia) == 0);
    CHECK(memcmp(&duel, &duel_before, sizeof duel) == 0);
    PASS("the_same_seed_gives_the_same_picks_and_the_duel_generator_is_untouched");
}

static void test_a_single_option_takes_no_draw(void)
{
    DuelRng r;
    uint32_t idx = 0u;
    CHECK(rng_init(&r, 1u) == RNG_OK);
    DuelRng before = r;
    LegalList l = make(1u, 1);
    CHECK(ai_choose_seeded(&l, &r, &idx) == AI_OK && idx == 0u && memcmp(&r, &before, sizeof r) == 0);
    PASS("with_one_real_action_the_seeded_chooser_consumes_nothing");
}

static void test_rng_failure_and_bad_arguments(void)
{
    DuelRng r;
    uint32_t idx = 7u;
    LegalList l = make(3u, 0);
    LegalList empty = make(0u, 0);
    CHECK(rng_init(&r, 1u) == RNG_OK && rng_seek(&r, UINT32_MAX) == RNG_OK);
    CHECK(ai_choose_seeded(&l, &r, &idx) == AI_RNG_ERROR && idx == 7u);
    CHECK(rng_init(&r, 1u) == RNG_OK);
    CHECK(ai_choose_first(NULL, &idx) == AI_INVALID_ARGUMENT);
    CHECK(ai_choose_first(&l, NULL) == AI_INVALID_ARGUMENT);
    CHECK(ai_choose_first(&empty, &idx) == AI_INVALID_ARGUMENT);
    CHECK(ai_choose_seeded(NULL, &r, &idx) == AI_INVALID_ARGUMENT);
    CHECK(ai_choose_seeded(&l, NULL, &idx) == AI_INVALID_ARGUMENT);
    CHECK(ai_choose_seeded(&l, &r, NULL) == AI_INVALID_ARGUMENT);
    CHECK(ai_choose_seeded(&empty, &r, &idx) == AI_INVALID_ARGUMENT);
    l.count = LEGAL_MAX_CHOICES + 2u;
    CHECK(ai_choose_first(&l, &idx) == AI_INVALID_ARGUMENT && ai_choose_seeded(&l, &r, &idx) == AI_INVALID_ARGUMENT);
    PASS("an_exhausted_generator_and_bad_arguments_choose_nothing");
}

int main(void)
{
    test_first_picks_the_first_real_action();
    test_seeded_always_returns_a_legal_non_decline_index();
    test_seeded_is_reproducible_and_uses_only_its_own_generator();
    test_a_single_option_takes_no_draw();
    test_rng_failure_and_bad_arguments();
    return 0;
}
