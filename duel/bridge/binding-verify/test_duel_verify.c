#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_verify.h"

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

static const char *TRACE_A = "{\"kind\":\"decision\",\"seq\":1,\"actor\":\"p0\"}\n{\"kind\":\"event\",\"seq\":2,\"cause\":1,\"event\":\"card_moved\"}\n";
static const char *TRACE_B = "{\"kind\":\"decision\",\"seq\":1,\"actor\":\"p0\"}\n{\"kind\":\"event\",\"seq\":2,\"cause\":1,\"event\":\"card_sent\"}\n";

static void run_all(VerifyBook *b, BindingKey k, const char *produced)
{
    uint32_t s;
    for (s = 0u; s < VERIFY_SCENARIOS; s++) {
        CHECK(verify_run(b, k, (VerifyScenario)s, TRACE_A, produced) == VERIFY_OK);
    }
}

static void test_a_binding_is_qualified_only_when_all_four_scenarios_match(void)
{
    VerifyBook b;
    verify_init(&b);
    CHECK(verify_state(&b, key(100u)) == VERIFY_UNQUALIFIED);
    run_all(&b, key(100u), TRACE_A);
    CHECK(verify_state(&b, key(100u)) == VERIFY_QUALIFIED);
    PASS("a_binding_is_qualified_only_when_all_four_scenarios_match");
}

static void test_a_missed_scenario_stays_unqualified(void)
{
    VerifyBook b;
    verify_init(&b);
    CHECK(verify_run(&b, key(100u), SC_SOLO_ALLOWED, TRACE_A, TRACE_A) == VERIFY_OK);
    CHECK(verify_run(&b, key(100u), SC_SOLO_DENIED, TRACE_A, TRACE_A) == VERIFY_OK);
    CHECK(verify_run(&b, key(100u), SC_TAG_ALLOWED, TRACE_A, TRACE_A) == VERIFY_OK);
    CHECK(verify_state(&b, key(100u)) == VERIFY_UNQUALIFIED);       /* tag/denied never ran */
    PASS("a_missed_scenario_stays_unqualified");
}

static void test_one_difference_diverges_and_keeps_the_first_report(void)
{
    VerifyBook b;
    VerifyScenario sc = SC_SOLO_ALLOWED;
    ShadowReport rep;
    verify_init(&b);
    CHECK(verify_run(&b, key(100u), SC_SOLO_ALLOWED, TRACE_A, TRACE_A) == VERIFY_OK);
    CHECK(verify_run(&b, key(100u), SC_TAG_DENIED, TRACE_A, TRACE_B) == VERIFY_OK);
    CHECK(verify_run(&b, key(100u), SC_SOLO_DENIED, TRACE_A, TRACE_B) == VERIFY_OK);
    CHECK(verify_state(&b, key(100u)) == VERIFY_DIVERGED);
    CHECK(verify_first_difference(&b, key(100u), &sc, &rep) == VERIFY_OK);
    CHECK(sc == SC_SOLO_DENIED && rep.line == 2u && rep.seq == 2u && strcmp(rep.path, "event") == 0);
    CHECK(strcmp(rep.expected, "\"card_moved\"") == 0 && strcmp(rep.actual, "\"card_sent\"") == 0);
    PASS("one_difference_diverges_and_keeps_the_first_report");
}

static void test_a_later_matching_run_replaces_the_failed_one(void)
{
    VerifyBook b;
    VerifyScenario sc;
    ShadowReport rep;
    verify_init(&b);
    run_all(&b, key(100u), TRACE_B);
    CHECK(verify_state(&b, key(100u)) == VERIFY_DIVERGED);
    run_all(&b, key(100u), TRACE_A);
    CHECK(verify_state(&b, key(100u)) == VERIFY_QUALIFIED);
    CHECK(verify_first_difference(&b, key(100u), &sc, &rep) == VERIFY_NOT_FOUND);
    PASS("a_later_matching_run_replaces_the_failed_one");
}

static void test_keys_are_verified_independently(void)
{
    VerifyBook b;
    verify_init(&b);
    run_all(&b, key(100u), TRACE_A);
    run_all(&b, key(200u), TRACE_B);
    CHECK(verify_state(&b, key(100u)) == VERIFY_QUALIFIED && verify_state(&b, key(200u)) == VERIFY_DIVERGED);
    CHECK(verify_state(&b, key(300u)) == VERIFY_UNQUALIFIED);
    PASS("keys_are_verified_independently");
}

static void test_the_gate_lists_only_unqualified_script_bindings(void)
{
    VerifyBook b;
    Manifest m;
    Resolution r;
    Claim cs[3];
    BindingKey out[4];
    uint32_t total = 99u;
    verify_init(&b);
    prov_manifest_init(&m);
    CHECK(prov_manifest_add_original(&m, key(100u)) == PROV_OK && prov_manifest_add_original(&m, key(200u)) == PROV_OK);
    memset(cs, 0, sizeof cs);
    cs[0].claimant = 1u; cs[0].op = CLAIM_REPLACE; cs[0].key = key(100u); cs[0].expected_revision = 1u;
    cs[1].claimant = 2u; cs[1].op = CLAIM_ADD; cs[1].key = key(300u);
    CHECK(prov_resolve(&m, cs, 2u, &r) == PROV_OK && r.reject_count == 0u);
    CHECK(verify_gate(&b, &r.manifest, out, 4u, &total) == VERIFY_OK && total == 2u);
    CHECK(out[0].definition == 100u && out[1].definition == 300u);
    run_all(&b, key(100u), TRACE_A);
    CHECK(verify_gate(&b, &r.manifest, out, 4u, &total) == VERIFY_OK && total == 1u && out[0].definition == 300u);
    run_all(&b, key(300u), TRACE_A);
    CHECK(verify_gate(&b, &r.manifest, out, 4u, &total) == VERIFY_OK && total == 0u);       /* the original 200 is never listed */
    CHECK(verify_gate(&b, &r.manifest, NULL, 0u, &total) == VERIFY_OK && total == 0u);
    PASS("the_gate_lists_only_unqualified_script_bindings");
}

static void test_a_short_gate_buffer_still_reports_the_full_count(void)
{
    VerifyBook b;
    Manifest m;
    Resolution r;
    Claim cs[2];
    BindingKey out[1];
    uint32_t total = 0u;
    verify_init(&b);
    prov_manifest_init(&m);
    memset(cs, 0, sizeof cs);
    cs[0].claimant = 1u; cs[0].op = CLAIM_ADD; cs[0].key = key(100u);
    cs[1].claimant = 2u; cs[1].op = CLAIM_ADD; cs[1].key = key(200u);
    CHECK(prov_resolve(&m, cs, 2u, &r) == PROV_OK);
    CHECK(verify_gate(&b, &r.manifest, out, 1u, &total) == VERIFY_OK && total == 2u && out[0].definition == 100u);
    PASS("a_short_gate_buffer_still_reports_the_full_count");
}

static void test_a_malformed_trace_records_nothing(void)
{
    VerifyBook b;
    verify_init(&b);
    CHECK(verify_run(&b, key(100u), SC_SOLO_ALLOWED, TRACE_A, "not json\n") == VERIFY_BAD_TRACE);
    CHECK(verify_run(&b, key(100u), SC_SOLO_ALLOWED, "{\"a\":\n", TRACE_A) == VERIFY_BAD_TRACE);
    CHECK(b.count == 0u && verify_state(&b, key(100u)) == VERIFY_UNQUALIFIED);
    PASS("a_malformed_trace_records_nothing");
}

static void test_bad_arguments_and_bounds_are_refused(void)
{
    VerifyBook b;
    VerifyScenario sc;
    ShadowReport rep;
    uint32_t i;
    verify_init(&b);
    verify_init(NULL);
    CHECK(verify_run(NULL, key(1u), SC_SOLO_ALLOWED, TRACE_A, TRACE_A) == VERIFY_INVALID_ARGUMENT);
    CHECK(verify_run(&b, key(1u), (VerifyScenario)4, TRACE_A, TRACE_A) == VERIFY_INVALID_ARGUMENT);
    CHECK(verify_run(&b, key(1u), SC_SOLO_ALLOWED, NULL, TRACE_A) == VERIFY_INVALID_ARGUMENT);
    CHECK(verify_run(&b, key(1u), SC_SOLO_ALLOWED, TRACE_A, NULL) == VERIFY_INVALID_ARGUMENT);
    CHECK(verify_state(NULL, key(1u)) == VERIFY_UNQUALIFIED);
    CHECK(verify_first_difference(&b, key(1u), &sc, &rep) == VERIFY_NOT_FOUND);
    CHECK(verify_first_difference(NULL, key(1u), &sc, &rep) == VERIFY_INVALID_ARGUMENT && verify_first_difference(&b, key(1u), NULL, &rep) == VERIFY_INVALID_ARGUMENT);
    CHECK(verify_gate(NULL, NULL, NULL, 0u, NULL) == VERIFY_INVALID_ARGUMENT);
    for (i = 1u; i <= VERIFY_KEYS_MAX; i++) {
        CHECK(verify_run(&b, key(i), SC_SOLO_ALLOWED, TRACE_A, TRACE_A) == VERIFY_OK);
    }
    CHECK(verify_run(&b, key(VERIFY_KEYS_MAX + 1u), SC_SOLO_ALLOWED, TRACE_A, TRACE_A) == VERIFY_FULL);
    CHECK(verify_run(&b, key(1u), SC_SOLO_DENIED, TRACE_A, TRACE_A) == VERIFY_OK);      /* an existing key still accepts runs */
    PASS("bad_arguments_and_bounds_are_refused");
}

int main(void)
{
    test_a_binding_is_qualified_only_when_all_four_scenarios_match();
    test_a_missed_scenario_stays_unqualified();
    test_one_difference_diverges_and_keeps_the_first_report();
    test_a_later_matching_run_replaces_the_failed_one();
    test_keys_are_verified_independently();
    test_the_gate_lists_only_unqualified_script_bindings();
    test_a_short_gate_buffer_still_reports_the_full_count();
    test_a_malformed_trace_records_nothing();
    test_bad_arguments_and_bounds_are_refused();
    return 0;
}
