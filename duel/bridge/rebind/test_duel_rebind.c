#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_rebind.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static BindingKey key(uint32_t def)
{
    BindingKey k = {1u, def, 1u};
    return k;
}

static Claim claim(uint32_t who, ClaimOp op, uint32_t def, uint32_t rev)
{
    Claim c;
    memset(&c, 0, sizeof c);
    c.claimant = who;
    c.op = (uint32_t)op;
    c.key = key(def);
    c.expected_revision = rev;
    return c;
}

static Manifest base(void)
{
    Manifest m;
    prov_manifest_init(&m);
    CHECK(prov_manifest_add_original(&m, key(100u)) == PROV_OK);
    CHECK(prov_manifest_add_original(&m, key(200u)) == PROV_OK);
    return m;
}

static int same_manifest(const Manifest *a, const Manifest *b)
{
    uint32_t i;
    if (a->count != b->count) {
        return 0;
    }
    for (i = 0u; i < a->count; i++) {
        if (prov_key_compare(a->item[i].key, b->item[i].key) != 0 || a->item[i].provider != b->item[i].provider ||
            a->item[i].revision != b->item[i].revision) {
            return 0;
        }
    }
    return 1;
}

static const EngineOffer ENGINE = {{1u, 4u}, 7u};
static const ClientNeed GOOD = {{1u, 4u}, {1u, 0u}, 1u, 0u};
static const ClientNeed NEEDS_NEWER = {{1u, 9u}, {1u, 9u}, 0u, 0u};

static void test_a_request_in_any_chain_state_leaves_the_active_manifest_alone(void)
{
    RebindQueue q;
    Manifest m = base();
    Chain chain;
    Claim c1 = claim(1u, CLAIM_REPLACE, 100u, 1u);
    Claim c2 = claim(2u, CLAIM_ADD, 300u, 0u);
    Claim c3 = claim(3u, CLAIM_REPLACE, 200u, 1u);
    PlayerId p = {0u};
    RebindEntry e;
    chain_init(&chain);
    CHECK(rebind_open(&q, &m) == REBIND_OK);
    CHECK(rebind_request(&q, &c1, &chain) == REBIND_OK);                             /* idle */
    CHECK(chain_add_link(&chain, 5u, p, 1u, 1u, NULL) == CHAIN_OK && chain.state == CHAIN_BUILDING);
    CHECK(rebind_request(&q, &c2, &chain) == REBIND_OK && same_manifest(&q.active, &m));
    CHECK(chain_begin_resolution(&chain) == CHAIN_OK && chain.state == CHAIN_RESOLVING);
    CHECK(rebind_request(&q, &c3, &chain) == REBIND_OK && same_manifest(&q.active, &m));
    CHECK(rebind_state(&q, 1u, &e) == REBIND_OK && e.chain_state == CHAIN_IDLE && e.state == REBIND_PENDING);
    CHECK(rebind_state(&q, 2u, &e) == REBIND_OK && e.chain_state == CHAIN_BUILDING);
    CHECK(rebind_state(&q, 3u, &e) == REBIND_OK && e.chain_state == CHAIN_RESOLVING);
    CHECK(rebind_pending_count(&q) == 3u);
    PASS("a_request_in_any_chain_state_leaves_the_active_manifest_alone");
}

static void test_the_next_compatible_duel_applies_the_requests_once(void)
{
    RebindQueue q;
    Manifest m = base();
    Claim c1 = claim(1u, CLAIM_REPLACE, 100u, 1u);
    Claim c2 = claim(2u, CLAIM_ADD, 300u, 0u);
    RebindEntry e;
    CHECK(rebind_open(&q, &m) == REBIND_OK);
    CHECK(rebind_request(&q, &c1, NULL) == REBIND_OK && rebind_request(&q, &c2, NULL) == REBIND_OK);
    CHECK(rebind_start_next(&q, &ENGINE, &GOOD) == REBIND_OK);
    CHECK(q.active.count == 3u && q.active.item[0].provider == PROV_SCRIPT && q.active.item[0].revision == 2u);
    CHECK(q.active.item[2].key.definition == 300u && q.active.item[2].provider == PROV_SCRIPT);
    CHECK(rebind_state(&q, 1u, &e) == REBIND_OK && e.state == REBIND_APPLIED);
    CHECK(rebind_pending_count(&q) == 0u);
    {
        Manifest after = q.active;
        CHECK(rebind_start_next(&q, &ENGINE, &GOOD) == REBIND_OK && same_manifest(&q.active, &after));   /* not applied twice */
    }
    PASS("the_next_compatible_duel_applies_the_requests_once");
}

static void test_an_incompatible_next_duel_keeps_everything_pending(void)
{
    RebindQueue q;
    Manifest m = base();
    Claim c1 = claim(1u, CLAIM_REPLACE, 100u, 1u);
    CHECK(rebind_open(&q, &m) == REBIND_OK && rebind_request(&q, &c1, NULL) == REBIND_OK);
    CHECK(rebind_start_next(&q, &ENGINE, &NEEDS_NEWER) == REBIND_INCOMPATIBLE);
    CHECK(same_manifest(&q.active, &m) && rebind_pending_count(&q) == 1u);
    CHECK(rebind_start_next(&q, &ENGINE, &GOOD) == REBIND_OK && q.active.item[0].provider == PROV_SCRIPT);
    PASS("an_incompatible_next_duel_keeps_everything_pending");
}

static void test_a_stale_or_competing_request_is_rejected_with_the_providers_reason(void)
{
    RebindQueue q;
    Manifest m = base();
    Claim stale = claim(1u, CLAIM_REPLACE, 100u, 7u);
    Claim a = claim(2u, CLAIM_REPLACE, 200u, 1u);
    Claim b = claim(3u, CLAIM_ADD, 200u, 0u);
    RebindEntry e;
    CHECK(rebind_open(&q, &m) == REBIND_OK);
    CHECK(rebind_request(&q, &stale, NULL) == REBIND_OK && rebind_request(&q, &a, NULL) == REBIND_OK && rebind_request(&q, &b, NULL) == REBIND_OK);
    CHECK(rebind_start_next(&q, &ENGINE, &GOOD) == REBIND_OK);
    CHECK(rebind_state(&q, 1u, &e) == REBIND_OK && e.state == REBIND_REJECTED && e.reason == REJECT_WRONG_REVISION);
    CHECK(rebind_state(&q, 2u, &e) == REBIND_OK && e.state == REBIND_REJECTED && e.reason == REJECT_DUPLICATE_CLAIM);
    CHECK(rebind_state(&q, 3u, &e) == REBIND_OK && e.state == REBIND_REJECTED && e.reason == REJECT_DUPLICATE_CLAIM);
    CHECK(same_manifest(&q.active, &m));
    PASS("a_stale_or_competing_request_is_rejected_with_the_providers_reason");
}

static void test_a_claimant_id_is_used_once(void)
{
    RebindQueue q;
    Manifest m = base();
    Claim c1 = claim(1u, CLAIM_REPLACE, 100u, 1u);
    CHECK(rebind_open(&q, &m) == REBIND_OK && rebind_request(&q, &c1, NULL) == REBIND_OK);
    CHECK(rebind_request(&q, &c1, NULL) == REBIND_DUPLICATE_CLAIMANT && q.count == 1u);
    CHECK(rebind_start_next(&q, &ENGINE, &GOOD) == REBIND_OK);
    CHECK(rebind_request(&q, &c1, NULL) == REBIND_DUPLICATE_CLAIMANT);
    PASS("a_claimant_id_is_used_once");
}

static void test_requests_made_after_a_start_wait_for_the_following_one(void)
{
    RebindQueue q;
    Manifest m = base();
    Claim c1 = claim(1u, CLAIM_REPLACE, 100u, 1u);
    Claim c2 = claim(2u, CLAIM_REPLACE, 100u, 2u);
    CHECK(rebind_open(&q, &m) == REBIND_OK && rebind_request(&q, &c1, NULL) == REBIND_OK);
    CHECK(rebind_start_next(&q, &ENGINE, &GOOD) == REBIND_OK && q.active.item[0].revision == 2u);
    CHECK(rebind_request(&q, &c2, NULL) == REBIND_OK && q.active.item[0].revision == 2u);
    CHECK(rebind_start_next(&q, &ENGINE, &GOOD) == REBIND_OK && q.active.item[0].revision == 3u);
    PASS("requests_made_after_a_start_wait_for_the_following_one");
}

static void test_bad_arguments_and_bounds_are_refused(void)
{
    RebindQueue q;
    Manifest m = base();
    Manifest bad = base();
    Claim c = claim(1u, CLAIM_ADD, 300u, 0u);
    Claim zero = claim(0u, CLAIM_ADD, 300u, 0u);
    RebindEntry e;
    uint32_t i;
    bad.item[0].revision = 0u;
    CHECK(rebind_open(NULL, &m) == REBIND_INVALID_ARGUMENT && rebind_open(&q, NULL) == REBIND_INVALID_ARGUMENT);
    CHECK(rebind_open(&q, &bad) == REBIND_INVALID_ARGUMENT);
    CHECK(rebind_open(&q, &m) == REBIND_OK);
    CHECK(rebind_request(&q, &zero, NULL) == REBIND_INVALID_ARGUMENT && rebind_request(&q, NULL, NULL) == REBIND_INVALID_ARGUMENT);
    CHECK(rebind_request(NULL, &c, NULL) == REBIND_INVALID_ARGUMENT);
    CHECK(rebind_start_next(&q, NULL, &GOOD) == REBIND_INVALID_ARGUMENT && rebind_start_next(&q, &ENGINE, NULL) == REBIND_INVALID_ARGUMENT);
    CHECK(rebind_state(&q, 9u, &e) == REBIND_NOT_FOUND && rebind_state(&q, 9u, NULL) == REBIND_INVALID_ARGUMENT);
    CHECK(rebind_pending_count(NULL) == 0u);
    for (i = 1u; i <= PROV_MAX; i++) {
        c = claim(i, CLAIM_ADD, 1000u + i, 0u);
        CHECK(rebind_request(&q, &c, NULL) == REBIND_OK);
    }
    c = claim(PROV_MAX + 1u, CLAIM_ADD, 5000u, 0u);
    CHECK(rebind_request(&q, &c, NULL) == REBIND_FULL);
    PASS("bad_arguments_and_bounds_are_refused");
}

int main(void)
{
    test_a_request_in_any_chain_state_leaves_the_active_manifest_alone();
    test_the_next_compatible_duel_applies_the_requests_once();
    test_an_incompatible_next_duel_keeps_everything_pending();
    test_a_stale_or_competing_request_is_rejected_with_the_providers_reason();
    test_a_claimant_id_is_used_once();
    test_requests_made_after_a_start_wait_for_the_following_one();
    test_bad_arguments_and_bounds_are_refused();
    return 0;
}
