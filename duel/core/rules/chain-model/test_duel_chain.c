#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_chain.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static Chain c;

static PlayerId pl(uint8_t v)
{
    PlayerId p = {v};
    return p;
}

static void test_links_stack_and_resolve_last_in_first_out(void)
{
    ChainLinkId a, b, d;
    ChainLink out;
    chain_init(&c);
    CHECK(c.state == CHAIN_IDLE && c.count == 0u);
    CHECK(chain_add_link(&c, 10u, pl(0u), 1u, 0u, &a) == CHAIN_OK && c.state == CHAIN_BUILDING);
    CHECK(chain_add_link(&c, 11u, pl(1u), 2u, 3u, &b) == CHAIN_OK);
    CHECK(chain_add_link(&c, 12u, pl(0u), 2u, 1u, &d) == CHAIN_OK);
    CHECK(a.value == 1u && b.value == 2u && d.value == 3u && c.count == 3u);
    CHECK(chain_top(&c, &out) == CHAIN_OK && out.source == 12u && out.effect_key == 1u && out.controller.value == 0u);
    CHECK(chain_begin_resolution(&c) == CHAIN_OK && c.state == CHAIN_RESOLVING);
    CHECK(chain_resolve_next(&c, &out) == CHAIN_OK && out.id.value == 3u && out.source == 12u && c.state == CHAIN_RESOLVING);
    CHECK(chain_resolve_next(&c, &out) == CHAIN_OK && out.id.value == 2u && out.spell_speed == 2u && out.effect_key == 3u);
    CHECK(chain_resolve_next(&c, &out) == CHAIN_OK && out.id.value == 1u && c.state == CHAIN_IDLE && c.count == 0u);
    CHECK(chain_resolve_next(&c, &out) == CHAIN_BAD_STATE && chain_top(&c, &out) == CHAIN_BAD_STATE);
    PASS("links_resolve_last_in_first_out_and_the_chain_returns_to_idle");
}

static void test_spell_speed_rules(void)
{
    chain_init(&c);
    CHECK(chain_add_link(&c, 1u, pl(0u), 1u, 0u, NULL) == CHAIN_OK);                  /* speed 1 may start a chain */
    CHECK(chain_add_link(&c, 2u, pl(1u), 1u, 0u, NULL) == CHAIN_SPEED_REFUSED);       /* but nothing of speed 1 may respond */
    CHECK(chain_can_respond(&c, 2u) && !chain_can_respond(&c, 1u) && chain_can_respond(&c, 3u));
    CHECK(chain_add_link(&c, 2u, pl(1u), 2u, 0u, NULL) == CHAIN_OK);
    CHECK(chain_add_link(&c, 3u, pl(0u), 1u, 0u, NULL) == CHAIN_SPEED_REFUSED);       /* lower than the link it answers */
    CHECK(chain_add_link(&c, 3u, pl(0u), 2u, 0u, NULL) == CHAIN_OK);                  /* equal speed 2 answers speed 2 */
    CHECK(chain_add_link(&c, 4u, pl(1u), 3u, 0u, NULL) == CHAIN_OK);                  /* a counter */
    CHECK(!chain_can_respond(&c, 2u) && !chain_can_respond(&c, 1u) && chain_can_respond(&c, 3u));
    CHECK(chain_add_link(&c, 5u, pl(0u), 2u, 0u, NULL) == CHAIN_SPEED_REFUSED);       /* only a counter answers a counter */
    CHECK(chain_add_link(&c, 5u, pl(0u), 3u, 0u, NULL) == CHAIN_OK && c.count == 5u);
    chain_init(&c);
    CHECK(chain_add_link(&c, 1u, pl(0u), 3u, 0u, NULL) == CHAIN_OK);                  /* a counter may start a chain too */
    CHECK(chain_add_link(&c, 2u, pl(1u), 3u, 0u, NULL) == CHAIN_OK);
    PASS("spell_speed_one_only_starts_chains_and_a_counter_is_answered_only_by_a_counter");
}

static void test_a_refused_link_changes_nothing_and_consumes_no_id(void)
{
    ChainLinkId id = {99u};
    Chain before;
    chain_init(&c);
    CHECK(chain_add_link(&c, 1u, pl(0u), 3u, 0u, NULL) == CHAIN_OK);
    before = c;
    CHECK(chain_add_link(&c, 2u, pl(1u), 2u, 0u, &id) == CHAIN_SPEED_REFUSED && id.value == 99u);
    CHECK(memcmp(&before, &c, sizeof c) == 0);
    CHECK(chain_add_link(&c, 0u, pl(1u), 3u, 0u, &id) == CHAIN_INVALID_ARGUMENT);
    CHECK(chain_add_link(&c, 2u, pl(4u), 3u, 0u, &id) == CHAIN_INVALID_ARGUMENT);
    CHECK(chain_add_link(&c, 2u, pl(1u), 0u, 0u, &id) == CHAIN_INVALID_ARGUMENT);
    CHECK(chain_add_link(&c, 2u, pl(1u), 4u, 0u, &id) == CHAIN_INVALID_ARGUMENT);
    CHECK(memcmp(&before, &c, sizeof c) == 0);
    CHECK(chain_add_link(&c, 2u, pl(1u), 3u, 0u, &id) == CHAIN_OK && id.value == 2u);      /* the next id is still 2 */
    PASS("a_refused_link_leaves_the_chain_and_the_id_sequence_unchanged");
}

static void test_no_link_during_resolution_and_state_errors(void)
{
    ChainLink out;
    chain_init(&c);
    CHECK(chain_begin_resolution(&c) == CHAIN_BAD_STATE);                              /* nothing to resolve */
    CHECK(chain_resolve_next(&c, &out) == CHAIN_BAD_STATE);
    CHECK(chain_add_link(&c, 1u, pl(0u), 2u, 0u, NULL) == CHAIN_OK && chain_add_link(&c, 2u, pl(1u), 2u, 0u, NULL) == CHAIN_OK);
    CHECK(chain_resolve_next(&c, &out) == CHAIN_BAD_STATE && c.count == 2u);           /* not resolving yet */
    CHECK(chain_begin_resolution(&c) == CHAIN_OK && chain_begin_resolution(&c) == CHAIN_BAD_STATE);
    CHECK(chain_add_link(&c, 3u, pl(0u), 3u, 0u, NULL) == CHAIN_BAD_STATE && c.count == 2u);
    CHECK(!chain_can_respond(&c, 3u));
    CHECK(chain_resolve_next(&c, &out) == CHAIN_OK && chain_resolve_next(&c, &out) == CHAIN_OK && c.state == CHAIN_IDLE);
    CHECK(chain_add_link(&c, 9u, pl(1u), 1u, 0u, &(ChainLinkId){0u}) == CHAIN_OK);      /* a new chain starts fresh */
    PASS("no_link_can_be_added_while_resolving_and_each_call_checks_the_state");
}

static void test_ids_keep_increasing_across_chains(void)
{
    ChainLinkId id;
    ChainLink out;
    chain_init(&c);
    for (int round = 0; round < 3; round++) {
        CHECK(chain_add_link(&c, 1u, pl(0u), 2u, 0u, &id) == CHAIN_OK && id.value == (uint32_t)(2 * round + 1));
        CHECK(chain_add_link(&c, 2u, pl(1u), 2u, 0u, &id) == CHAIN_OK && id.value == (uint32_t)(2 * round + 2));
        CHECK(chain_begin_resolution(&c) == CHAIN_OK);
        CHECK(chain_resolve_next(&c, &out) == CHAIN_OK && chain_resolve_next(&c, &out) == CHAIN_OK && c.state == CHAIN_IDLE);
    }
    PASS("link_ids_keep_increasing_across_chains");
}

static void test_capacity_and_exhausted_ids(void)
{
    chain_init(&c);
    CHECK(chain_add_link(&c, 1u, pl(0u), 2u, 0u, NULL) == CHAIN_OK);
    for (uint32_t i = 1u; i < CHAIN_MAX_LINKS; i++) {
        CHECK(chain_add_link(&c, i + 1u, pl(0u), 2u, 0u, NULL) == CHAIN_OK);
    }
    CHECK(c.count == CHAIN_MAX_LINKS);
    CHECK(chain_add_link(&c, 99u, pl(0u), 2u, 0u, NULL) == CHAIN_FULL && c.count == CHAIN_MAX_LINKS);
    chain_init(&c);
    c.ids.last = UINT32_MAX;
    CHECK(chain_add_link(&c, 1u, pl(0u), 2u, 0u, NULL) == CHAIN_IDS_EXHAUSTED && c.count == 0u && c.state == CHAIN_IDLE);
    PASS("a_full_chain_and_an_exhausted_id_sequence_refuse_new_links_without_changes");
}

static void test_null_arguments(void)
{
    ChainLink out;
    chain_init(NULL);
    CHECK(chain_add_link(NULL, 1u, pl(0u), 1u, 0u, NULL) == CHAIN_INVALID_ARGUMENT);
    CHECK(chain_begin_resolution(NULL) == CHAIN_INVALID_ARGUMENT);
    CHECK(chain_resolve_next(NULL, &out) == CHAIN_INVALID_ARGUMENT);
    chain_init(&c);
    CHECK(chain_resolve_next(&c, NULL) == CHAIN_INVALID_ARGUMENT);
    CHECK(chain_top(NULL, &out) == CHAIN_INVALID_ARGUMENT && chain_top(&c, NULL) == CHAIN_INVALID_ARGUMENT);
    CHECK(!chain_can_respond(NULL, 2u) && !chain_can_respond(&c, 2u));
    PASS("null_arguments_are_refused");
}

int main(void)
{
    test_links_stack_and_resolve_last_in_first_out();
    test_spell_speed_rules();
    test_a_refused_link_changes_nothing_and_consumes_no_id();
    test_no_link_during_resolution_and_state_errors();
    test_ids_keep_increasing_across_chains();
    test_capacity_and_exhausted_ids();
    test_null_arguments();
    return 0;
}
