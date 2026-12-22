#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_provider.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static BindingKey key(uint32_t def, uint32_t cap)
{
    BindingKey k = {1u, def, cap};
    return k;
}

static Claim claim(uint32_t who, ClaimOp op, BindingKey k, uint32_t rev)
{
    Claim c;
    memset(&c, 0, sizeof c);
    c.claimant = who;
    c.op = (uint32_t)op;
    c.key = k;
    c.expected_revision = rev;
    return c;
}

static Manifest base_manifest(void)
{
    Manifest m;
    prov_manifest_init(&m);
    CHECK(prov_manifest_add_original(&m, key(300u, 1u)) == PROV_OK);
    CHECK(prov_manifest_add_original(&m, key(100u, 1u)) == PROV_OK);
    CHECK(prov_manifest_add_original(&m, key(200u, 1u)) == PROV_OK);
    return m;
}

static int manifests_equal(const Manifest *a, const Manifest *b)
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

static void test_the_manifest_is_sorted_and_keys_are_unique(void)
{
    Manifest m = base_manifest();
    CHECK(m.count == 3u && m.item[0].key.definition == 100u && m.item[2].key.definition == 300u);
    CHECK(m.item[0].provider == PROV_ORIGINAL && m.item[0].revision == 1u);
    CHECK(prov_manifest_add_original(&m, key(100u, 1u)) == PROV_INVALID_ARGUMENT);
    CHECK(prov_manifest_add_original(NULL, key(1u, 1u)) == PROV_INVALID_ARGUMENT);
    CHECK(prov_key_compare(key(1u, 2u), key(1u, 3u)) < 0 && prov_key_compare(key(2u, 0u), key(1u, 9u)) > 0);
    PASS("the_manifest_is_sorted_and_keys_are_unique");
}

static void test_an_add_in_a_free_slot_and_a_replace_with_the_right_revision_are_accepted(void)
{
    Manifest m = base_manifest();
    Resolution r;
    Claim cs[2];
    cs[0] = claim(1u, CLAIM_ADD, key(150u, 1u), 0u);
    cs[1] = claim(2u, CLAIM_REPLACE, key(200u, 1u), 1u);
    CHECK(prov_resolve(&m, cs, 2u, &r) == PROV_OK && r.reject_count == 0u && r.manifest.count == 4u);
    CHECK(r.manifest.item[1].key.definition == 150u && r.manifest.item[1].provider == PROV_SCRIPT && r.manifest.item[1].revision == 1u);
    CHECK(r.manifest.item[2].key.definition == 200u && r.manifest.item[2].provider == PROV_SCRIPT && r.manifest.item[2].revision == 2u);
    CHECK(r.manifest.item[0].provider == PROV_ORIGINAL && r.manifest.item[3].provider == PROV_ORIGINAL);
    PASS("an_add_in_a_free_slot_and_a_replace_with_the_right_revision_are_accepted");
}

static void test_competing_claims_are_all_rejected_and_the_original_stays(void)
{
    Manifest m = base_manifest();
    Resolution r;
    Claim cs[3];
    cs[0] = claim(7u, CLAIM_REPLACE, key(100u, 1u), 1u);
    cs[1] = claim(3u, CLAIM_REPLACE, key(100u, 1u), 1u);
    cs[2] = claim(5u, CLAIM_ADD, key(100u, 1u), 0u);
    CHECK(prov_resolve(&m, cs, 3u, &r) == PROV_OK);
    CHECK(r.reject_count == 3u && r.reject[0].claimant == 3u && r.reject[1].claimant == 5u && r.reject[2].claimant == 7u);
    CHECK(r.reject[0].reason == REJECT_DUPLICATE_CLAIM && r.reject[1].reason == REJECT_DUPLICATE_CLAIM);
    CHECK(manifests_equal(&r.manifest, &m));
    PASS("competing_claims_are_all_rejected_and_the_original_stays");
}

static void test_the_result_does_not_depend_on_the_order_of_the_claims(void)
{
    Manifest m = base_manifest();
    Resolution a, b;
    Claim x[4], y[4];
    x[0] = claim(1u, CLAIM_ADD, key(150u, 1u), 0u);
    x[1] = claim(2u, CLAIM_REPLACE, key(200u, 1u), 1u);
    x[2] = claim(3u, CLAIM_REPLACE, key(300u, 1u), 9u);
    x[3] = claim(4u, CLAIM_ADD, key(100u, 1u), 0u);
    y[0] = x[3];
    y[1] = x[1];
    y[2] = x[0];
    y[3] = x[2];
    CHECK(prov_resolve(&m, x, 4u, &a) == PROV_OK && prov_resolve(&m, y, 4u, &b) == PROV_OK);
    CHECK(manifests_equal(&a.manifest, &b.manifest) && a.reject_count == b.reject_count && a.reject_count == 2u);
    CHECK(a.reject[0].claimant == b.reject[0].claimant && a.reject[1].claimant == b.reject[1].claimant);
    CHECK(a.reject[0].claimant == 3u && a.reject[0].reason == REJECT_WRONG_REVISION);
    CHECK(a.reject[1].claimant == 4u && a.reject[1].reason == REJECT_OCCUPIED);
    PASS("the_result_does_not_depend_on_the_order_of_the_claims");
}

static void test_a_replace_without_a_target_and_malformed_claims_are_rejected(void)
{
    Manifest m = base_manifest();
    Resolution r;
    Claim cs[4];
    cs[0] = claim(1u, CLAIM_REPLACE, key(999u, 1u), 1u);
    cs[1] = claim(0u, CLAIM_ADD, key(150u, 1u), 0u);
    cs[2] = claim(3u, 9u, key(160u, 1u), 0u);
    cs[3] = claim(1u, CLAIM_ADD, key(170u, 1u), 0u);      /* claimant 1 again */
    CHECK(prov_resolve(&m, cs, 4u, &r) == PROV_OK);
    CHECK(r.reject_count == 4u && r.manifest.count == 3u);
    CHECK(r.reject[0].claimant == 0u && r.reject[0].reason == REJECT_BAD_CLAIM);
    CHECK(r.reject[1].reason == REJECT_BAD_CLAIM && r.reject[2].reason == REJECT_BAD_CLAIM && r.reject[3].claimant == 3u);
    cs[0] = claim(1u, CLAIM_REPLACE, key(999u, 1u), 1u);
    CHECK(prov_resolve(&m, cs, 1u, &r) == PROV_OK && r.reject_count == 1u && r.reject[0].reason == REJECT_MISSING_TARGET);
    PASS("a_replace_without_a_target_and_malformed_claims_are_rejected");
}

static void test_only_the_active_provider_commits_and_an_occurrence_commits_once(void)
{
    Manifest m = base_manifest();
    Resolution r;
    ProviderSession s;
    Claim c = claim(1u, CLAIM_REPLACE, key(200u, 1u), 1u);
    CHECK(prov_resolve(&m, &c, 1u, &r) == PROV_OK && r.reject_count == 0u);
    CHECK(prov_session_open(&s, &r.manifest) == PROV_OK);
    CHECK(prov_commit(&s, key(200u, 1u), PROV_ORIGINAL, 1u) == PROV_NOT_ACTIVE);   /* the replaced original is only a candidate */
    CHECK(prov_commit(&s, key(200u, 1u), PROV_SCRIPT, 1u) == PROV_OK);
    CHECK(prov_commit(&s, key(200u, 1u), PROV_SCRIPT, 1u) == PROV_DUPLICATE);
    CHECK(prov_commit(&s, key(200u, 1u), PROV_SCRIPT, 2u) == PROV_OK);
    CHECK(prov_commit(&s, key(100u, 1u), PROV_ORIGINAL, 1u) == PROV_OK);           /* same occurrence id, other behavior */
    CHECK(prov_commit(&s, key(100u, 1u), PROV_SCRIPT, 5u) == PROV_NOT_ACTIVE);
    CHECK(prov_commit(&s, key(555u, 1u), PROV_SCRIPT, 1u) == PROV_NOT_FOUND);
    PASS("only_the_active_provider_commits_and_an_occurrence_commits_once");
}

static void test_a_rebind_request_waits_for_the_next_duel(void)
{
    Manifest m = base_manifest();
    ProviderSession s;
    Resolution next;
    Claim c = claim(1u, CLAIM_REPLACE, key(100u, 1u), 1u);
    CHECK(prov_session_open(&s, &m) == PROV_OK);
    CHECK(prov_request_rebind(&s, &c) == PROV_OK);
    CHECK(manifests_equal(&s.frozen, &m));
    CHECK(prov_commit(&s, key(100u, 1u), PROV_ORIGINAL, 1u) == PROV_OK);          /* the original still commits this duel */
    CHECK(prov_commit(&s, key(100u, 1u), PROV_SCRIPT, 2u) == PROV_NOT_ACTIVE);
    CHECK(prov_next(&s, &next) == PROV_OK && next.reject_count == 0u);
    CHECK(next.manifest.item[0].provider == PROV_SCRIPT && next.manifest.item[0].revision == 2u);
    CHECK(manifests_equal(&s.frozen, &m));
    PASS("a_rebind_request_waits_for_the_next_duel");
}

static void test_a_stale_rebind_is_rejected_against_the_frozen_revision(void)
{
    Manifest m = base_manifest();
    ProviderSession s;
    Resolution next;
    Claim c = claim(1u, CLAIM_REPLACE, key(100u, 1u), 4u);
    CHECK(prov_session_open(&s, &m) == PROV_OK && prov_request_rebind(&s, &c) == PROV_OK);
    CHECK(prov_next(&s, &next) == PROV_OK && next.reject_count == 1u && next.reject[0].reason == REJECT_WRONG_REVISION);
    CHECK(manifests_equal(&next.manifest, &m));
    PASS("a_stale_rebind_is_rejected_against_the_frozen_revision");
}

static void test_bounds_and_bad_arguments_are_refused(void)
{
    Manifest m = base_manifest();
    Manifest bad = base_manifest();
    Resolution r;
    ProviderSession s;
    Claim c = claim(1u, CLAIM_ADD, key(150u, 1u), 0u);
    uint32_t i;
    CHECK(prov_resolve(NULL, &c, 1u, &r) == PROV_INVALID_ARGUMENT);
    CHECK(prov_resolve(&m, NULL, 1u, &r) == PROV_INVALID_ARGUMENT);
    CHECK(prov_resolve(&m, &c, 1u, NULL) == PROV_INVALID_ARGUMENT);
    CHECK(prov_resolve(&m, &c, PROV_MAX + 1u, &r) == PROV_INVALID_ARGUMENT);
    bad.item[1].revision = 0u;
    CHECK(prov_resolve(&bad, &c, 1u, &r) == PROV_INVALID_ARGUMENT);
    CHECK(prov_session_open(&s, &bad) == PROV_INVALID_ARGUMENT && prov_session_open(NULL, &m) == PROV_INVALID_ARGUMENT);
    CHECK(prov_session_open(&s, &m) == PROV_OK);
    CHECK(prov_commit(&s, key(100u, 1u), PROV_ORIGINAL, 0u) == PROV_INVALID_ARGUMENT);
    CHECK(prov_commit(NULL, key(100u, 1u), PROV_ORIGINAL, 1u) == PROV_INVALID_ARGUMENT);
    for (i = 1u; i <= PROV_OCCURRENCE_MAX; i++) {
        CHECK(prov_commit(&s, key(100u, 1u), PROV_ORIGINAL, i) == PROV_OK);
    }
    CHECK(prov_commit(&s, key(100u, 1u), PROV_ORIGINAL, 1000u) == PROV_FULL);
    for (i = 0u; i < PROV_MAX; i++) {
        CHECK(prov_request_rebind(&s, &c) == PROV_OK);
    }
    CHECK(prov_request_rebind(&s, &c) == PROV_FULL && prov_request_rebind(&s, NULL) == PROV_INVALID_ARGUMENT);
    CHECK(prov_next(NULL, &r) == PROV_INVALID_ARGUMENT);
    /* a full manifest refuses another add and leaves nothing half done */
    prov_manifest_init(&m);
    for (i = 0u; i < PROV_MAX; i++) {
        CHECK(prov_manifest_add_original(&m, key(i + 1u, 1u)) == PROV_OK);
    }
    CHECK(prov_manifest_add_original(&m, key(999u, 1u)) == PROV_FULL);
    CHECK(prov_resolve(&m, &c, 1u, &r) == PROV_FULL && r.manifest.count == 0u);
    PASS("bounds_and_bad_arguments_are_refused");
}

int main(void)
{
    test_the_manifest_is_sorted_and_keys_are_unique();
    test_an_add_in_a_free_slot_and_a_replace_with_the_right_revision_are_accepted();
    test_competing_claims_are_all_rejected_and_the_original_stays();
    test_the_result_does_not_depend_on_the_order_of_the_claims();
    test_a_replace_without_a_target_and_malformed_claims_are_rejected();
    test_only_the_active_provider_commits_and_an_occurrence_commits_once();
    test_a_rebind_request_waits_for_the_next_duel();
    test_a_stale_rebind_is_rejected_against_the_frozen_revision();
    test_bounds_and_bad_arguments_are_refused();
    return 0;
}
