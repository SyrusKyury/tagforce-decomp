#include <stdio.h>
#include <stdlib.h>

#include "duel_negotiate.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

enum { CAP_A = 1u, CAP_B = 2u, CAP_C = 4u };

static void test_compare(void)
{
    ApiVersion a = {1u, 2u}, b = {1u, 3u}, c = {2u, 0u};
    CHECK(version_compare(a, a) == 0);
    CHECK(version_compare(a, b) < 0 && version_compare(b, a) > 0);
    CHECK(version_compare(b, c) < 0 && version_compare(c, a) > 0);
    PASS("versions_compare_by_major_then_minor");
}

static void test_equal_versions_agree(void)
{
    EngineOffer e = {{1u, 4u}, CAP_A | CAP_B | CAP_C};
    ClientNeed c = {{1u, 4u}, {1u, 2u}, CAP_A, CAP_B};
    Agreement g;
    CHECK(negotiate(&e, &c, &g) == NEGOTIATE_OK);
    CHECK(g.version.major == 1u && g.version.minor == 4u && g.capabilities == (CAP_A | CAP_B) && g.missing == 0u);
    PASS("compatible_versions_agree_on_the_capability_intersection");
}

static void test_newer_engine_older_client(void)
{
    EngineOffer e = {{1u, 9u}, CAP_A | CAP_B};
    ClientNeed c = {{1u, 3u}, {1u, 1u}, CAP_A, 0u};
    Agreement g;
    CHECK(negotiate(&e, &c, &g) == NEGOTIATE_OK && g.version.minor == 3u);
    PASS("a_newer_engine_serves_an_older_client_at_the_clients_minor");
}

static void test_older_engine_newer_client(void)
{
    EngineOffer e = {{1u, 2u}, CAP_A};
    ClientNeed c = {{1u, 5u}, {1u, 2u}, CAP_A, CAP_B};
    Agreement g;
    CHECK(negotiate(&e, &c, &g) == NEGOTIATE_OK && g.version.minor == 2u && g.capabilities == CAP_A);
    c.minimum.minor = 3u;
    CHECK(negotiate(&e, &c, &g) == NEGOTIATE_ENGINE_TOO_OLD && g.capabilities == 0u && g.version.major == 0u);
    PASS("an_engine_below_the_client_minimum_is_refused");
}

static void test_major_mismatch(void)
{
    EngineOffer e = {{2u, 0u}, CAP_A};
    ClientNeed c = {{1u, 9u}, {1u, 0u}, 0u, 0u};
    Agreement g = {{7u, 7u}, 7u, 7u};
    CHECK(negotiate(&e, &c, &g) == NEGOTIATE_MAJOR_MISMATCH);
    CHECK(g.version.major == 0u && g.capabilities == 0u && g.missing == 0u);
    PASS("a_different_major_is_incompatible_and_clears_the_output");
}

static void test_missing_capability(void)
{
    EngineOffer e = {{1u, 4u}, CAP_A};
    ClientNeed c = {{1u, 4u}, {1u, 0u}, CAP_A | CAP_B | CAP_C, 0u};
    Agreement g;
    CHECK(negotiate(&e, &c, &g) == NEGOTIATE_MISSING_CAPABILITY && g.missing == (CAP_B | CAP_C) && g.capabilities == 0u);
    PASS("missing_required_capabilities_are_named");
}

static void test_invalid_arguments(void)
{
    EngineOffer e = {{1u, 4u}, 0u};
    ClientNeed c = {{1u, 4u}, {1u, 0u}, 0u, 0u};
    Agreement g;
    CHECK(negotiate(NULL, &c, &g) == NEGOTIATE_INVALID_ARGUMENT);
    CHECK(negotiate(&e, NULL, &g) == NEGOTIATE_INVALID_ARGUMENT);
    CHECK(negotiate(&e, &c, NULL) == NEGOTIATE_INVALID_ARGUMENT);
    c.minimum.minor = 5u;
    CHECK(negotiate(&e, &c, &g) == NEGOTIATE_INVALID_ARGUMENT);
    c.minimum.minor = 0u;
    c.minimum.major = 2u;
    CHECK(negotiate(&e, &c, &g) == NEGOTIATE_INVALID_ARGUMENT);
    PASS("null_and_inconsistent_client_declarations_are_invalid");
}

static void test_repeatable(void)
{
    EngineOffer e = {{1u, 4u}, CAP_A | CAP_B};
    ClientNeed c = {{1u, 4u}, {1u, 0u}, CAP_A, CAP_B};
    Agreement g1, g2;
    CHECK(negotiate(&e, &c, &g1) == NEGOTIATE_OK && negotiate(&e, &c, &g2) == NEGOTIATE_OK);
    CHECK(g1.version.minor == g2.version.minor && g1.capabilities == g2.capabilities);
    PASS("negotiation_has_no_side_effects");
}

int main(void)
{
    test_compare();
    test_equal_versions_agree();
    test_newer_engine_older_client();
    test_older_engine_newer_client();
    test_major_mismatch();
    test_missing_capability();
    test_invalid_arguments();
    test_repeatable();
    return 0;
}
