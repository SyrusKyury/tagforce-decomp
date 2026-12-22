#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_shadow.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define HASH "41242b9fae56fad4e6e77dfe33cb18d1c3fc583f988cf25ef9f2d9be0d440bbb"
#define HEADER "{\"kind\":\"header\",\"schema\":1,\"duel\":\"fixture-01\",\"edition\":\"US\",\"rng\":{\"algorithm\":\"lcg32\",\"seed\":\"12345\"}}\n"
#define DEC "{\"kind\":\"decision\",\"seq\":1,\"revision\":1,\"actor\":\"p0\",\"decision\":\"d1\",\"choices\":[\"choice-0\"],\"rng_cursor\":0,\"state_hash\":\"" HASH "\"}\n"
#define EVT "{\"kind\":\"event\",\"seq\":2,\"cause\":1,\"revision\":2,\"event\":\"card_moved\",\"rng_cursor\":0,\"state_hash\":\"" HASH "\"}\n"
#define RNG1 "{\"kind\":\"rng\",\"seq\":3,\"cause\":2,\"revision\":2,\"rng_cursor\":1,\"state_hash\":\"" HASH "\"}\n"
#define RNG2 "{\"kind\":\"rng\",\"seq\":3,\"cause\":2,\"revision\":2,\"rng_cursor\":2,\"state_hash\":\"" HASH "\"}\n"
#define HSH "{\"kind\":\"hash\",\"seq\":4,\"revision\":2,\"state_hash\":\"" HASH "\"}\n"

static ShadowReport rep;

static void test_equal_traces_report_no_difference(void)
{
    char text[256];
    CHECK(shadow_compare(HEADER DEC EVT RNG1 HSH, HEADER DEC EVT RNG1 HSH, &rep) == SHADOW_OK && rep.reason == SHADOW_SAME);
    CHECK(shadow_describe(&rep, text, sizeof text) == strlen("no difference") && strcmp(text, "no difference") == 0);
    CHECK(shadow_compare("", "", &rep) == SHADOW_OK && rep.reason == SHADOW_SAME);
    PASS("equal_traces_report_no_difference");
}

static void test_the_repository_fixture_difference_is_found(void)
{
    char text[256];
    CHECK(shadow_compare(HEADER DEC EVT RNG1 HSH, HEADER DEC EVT RNG2 HSH, &rep) == SHADOW_OK);
    CHECK(rep.reason == SHADOW_FIELD && rep.line == 4u && rep.seq == 3u);
    CHECK(strcmp(rep.path, "rng_cursor") == 0 && strcmp(rep.expected, "1") == 0 && strcmp(rep.actual, "2") == 0);
    shadow_describe(&rep, text, sizeof text);
    CHECK(strcmp(text, "line 4 (seq 3), field rng_cursor: expected 1, got 2") == 0);
    PASS("the_repository_fixture_difference_is_found");
}

static void test_only_the_first_difference_is_reported(void)
{
    CHECK(shadow_compare(HEADER DEC EVT RNG1 HSH, HEADER DEC RNG1 RNG2 HSH, &rep) == SHADOW_OK);
    CHECK(rep.line == 3u && rep.seq == 2u && strcmp(rep.path, "cause") == 0 && strcmp(rep.expected, "1") == 0 &&
          strcmp(rep.actual, "2") == 0);
    PASS("only_the_first_difference_is_reported");
}

static void test_fields_are_walked_in_sorted_order_and_nested_paths_are_named(void)
{
    CHECK(shadow_compare("{\"b\":1,\"a\":2}\n", "{\"a\":3,\"b\":9}\n", &rep) == SHADOW_OK);
    CHECK(strcmp(rep.path, "a") == 0 && strcmp(rep.expected, "2") == 0 && strcmp(rep.actual, "3") == 0);
    CHECK(shadow_compare(HEADER, "{\"kind\":\"header\",\"schema\":1,\"duel\":\"fixture-01\",\"edition\":\"US\",\"rng\":{\"algorithm\":\"lcg32\",\"seed\":\"99\"}}\n",
                         &rep) == SHADOW_OK);
    CHECK(rep.line == 1u && rep.seq == 0u && strcmp(rep.path, "rng.seed") == 0 && strcmp(rep.expected, "\"12345\"") == 0 &&
          strcmp(rep.actual, "\"99\"") == 0);
    CHECK(shadow_compare("{\"c\":[\"x\",\"y\"]}\n", "{\"c\":[\"x\",\"z\"]}\n", &rep) == SHADOW_OK && strcmp(rep.path, "c[1]") == 0);
    CHECK(shadow_compare("{\"c\":[\"x\",\"y\"]}\n", "{\"c\":[\"x\"]}\n", &rep) == SHADOW_OK && strcmp(rep.path, "c[1]") == 0 &&
          strcmp(rep.expected, "\"y\"") == 0 && strcmp(rep.actual, "<absent>") == 0);
    PASS("fields_are_walked_in_sorted_order_and_nested_paths_are_named");
}

static void test_a_field_present_on_one_side_only_is_reported_as_absent(void)
{
    CHECK(shadow_compare("{\"a\":1,\"b\":2}\n", "{\"a\":1}\n", &rep) == SHADOW_OK);
    CHECK(strcmp(rep.path, "b") == 0 && strcmp(rep.expected, "2") == 0 && strcmp(rep.actual, "<absent>") == 0);
    CHECK(shadow_compare("{\"a\":1}\n", "{\"a\":1,\"b\":2}\n", &rep) == SHADOW_OK);
    CHECK(strcmp(rep.expected, "<absent>") == 0 && strcmp(rep.actual, "2") == 0);
    PASS("a_field_present_on_one_side_only_is_reported_as_absent");
}

static void test_a_missing_or_extra_record_is_reported_at_the_first_absent_line(void)
{
    char text[400];
    CHECK(shadow_compare(HEADER DEC EVT, HEADER DEC, &rep) == SHADOW_OK);
    CHECK(rep.reason == SHADOW_MISSING && rep.line == 3u && rep.seq == 2u && strcmp(rep.actual, "<absent>") == 0);
    shadow_describe(&rep, text, sizeof text);
    CHECK(strstr(text, "line 3 (seq 2): missing record") == text);
    CHECK(shadow_compare(HEADER DEC, HEADER DEC EVT, &rep) == SHADOW_OK);
    CHECK(rep.reason == SHADOW_EXTRA && rep.line == 3u && rep.seq == 2u && strcmp(rep.expected, "<absent>") == 0);
    shadow_describe(&rep, text, sizeof text);
    CHECK(strstr(text, "extra record") != NULL);
    PASS("a_missing_or_extra_record_is_reported_at_the_first_absent_line");
}

static void test_formatting_that_does_not_change_meaning_is_not_a_difference(void)
{
    CHECK(shadow_compare("{\"a\":1,\"c\":[\"x\",\"y z\"]}\n", "\n  {  \"c\" : [ \"x\" , \"y z\" ] , \"a\" : 1 }  \r\n\n", &rep) == SHADOW_OK &&
          rep.reason == SHADOW_SAME);
    CHECK(shadow_compare("{\"a\":\"y z\"}\n", "{\"a\":\"yz\"}\n", &rep) == SHADOW_OK && rep.reason == SHADOW_FIELD);
    CHECK(shadow_compare("{\"a\":1}\n", "{\"a\":1.0}\n", &rep) == SHADOW_OK && rep.reason == SHADOW_FIELD);
    CHECK(shadow_compare("{\"a\":\"q\\\"uote\"}\n", "{\"a\":\"q\\\"uote\"}\n", &rep) == SHADOW_OK && rep.reason == SHADOW_SAME);
    PASS("formatting_that_does_not_change_meaning_is_not_a_difference");
}

static void test_blank_lines_do_not_shift_the_reported_line(void)
{
    CHECK(shadow_compare("\n" HEADER "\n" DEC, HEADER DEC, &rep) == SHADOW_OK && rep.reason == SHADOW_SAME);
    CHECK(shadow_compare("\n" HEADER "\n" DEC, HEADER "{\"kind\":\"decision\",\"seq\":1}\n", &rep) == SHADOW_OK && rep.line == 2u);
    PASS("blank_lines_do_not_shift_the_reported_line");
}

static void test_malformed_json_is_refused_with_the_line_and_the_side(void)
{
    CHECK(shadow_compare(HEADER "not json\n", HEADER DEC, &rep) == SHADOW_BAD_JSON && rep.bad_line == 2u && rep.bad_side == 1u);
    CHECK(shadow_compare(HEADER DEC, HEADER "{\"a\":\n", &rep) == SHADOW_BAD_JSON && rep.bad_line == 2u && rep.bad_side == 2u);
    CHECK(shadow_compare("[1,2]\n", "[1,2]\n", &rep) == SHADOW_BAD_JSON);
    CHECK(shadow_compare("{\"a\":1} extra\n", "{\"a\":1}\n", &rep) == SHADOW_BAD_JSON);
    CHECK(shadow_compare("{\"a\":{\"b\":{\"c\":{\"d\":{\"e\":{\"f\":{\"g\":1}}}}}}}\n", "{\"a\":1}\n", &rep) == SHADOW_BAD_JSON);
    CHECK(rep.reason == SHADOW_SAME && rep.path[0] == '\0');
    const char *invalid[] = {
        "{\"a\":1,}\n", "{,\"a\":1}\n", "{\"a\":1 \"b\":2}\n",
        "{\"a\":[1,,2]}\n", "{\"a\":wat}\n", "{\"a\":01}\n",
        "{\"a\":1e}\n", "{\"a\":\"\\q\"}\n", "{\"a\":\"\\u12ZZ\"}\n",
        "{\"a\":\"\t\"}\n"
    };
    for (size_t i = 0u; i < sizeof invalid / sizeof invalid[0]; i++) {
        CHECK(shadow_compare(invalid[i], invalid[i], &rep) == SHADOW_BAD_JSON);
        CHECK(rep.bad_line == 1u && rep.bad_side == 1u);
    }
    CHECK(shadow_compare("{\"a\":[1,-2,3.0,4e+2,true,false,null,\"\\u0041\"]}\n",
                         "{\"a\":[1,-2,3.0,4e+2,true,false,null,\"\\u0041\"]}\n", &rep) == SHADOW_OK);
    PASS("malformed_json_is_refused_with_the_line_and_the_side");
}

static void test_long_values_are_cut_in_the_report_and_bad_arguments_refused(void)
{
    char a[600];
    char b[600];
    size_t i;
    char text[8];
    strcpy(a, "{\"k\":\"");
    strcpy(b, "{\"k\":\"");
    for (i = 0u; i < 400u; i++) {
        strcat(a, "x");
        strcat(b, "x");
    }
    strcat(a, "1\"}\n");
    strcat(b, "2\"}\n");
    CHECK(shadow_compare(a, b, &rep) == SHADOW_OK && rep.reason == SHADOW_FIELD && strlen(rep.expected) < SHADOW_TEXT_MAX);
    CHECK(shadow_compare(NULL, "", &rep) == SHADOW_INVALID_ARGUMENT);
    CHECK(shadow_compare("", NULL, &rep) == SHADOW_INVALID_ARGUMENT);
    CHECK(shadow_compare("", "", NULL) == SHADOW_INVALID_ARGUMENT);
    CHECK(shadow_describe(NULL, text, sizeof text) == 0u && shadow_describe(&rep, NULL, 5u) == 0u && shadow_describe(&rep, text, 0u) == 0u);
    CHECK(shadow_describe(&rep, text, sizeof text) == sizeof text - 1u);
    PASS("long_values_are_cut_in_the_report_and_bad_arguments_refused");
}

static void test_long_values_that_differ_at_the_end(void)
{
    static char a[6000];
    static char b[6000];
    static const size_t LENGTHS[] = {1270u, 1276u, 1277u, 1278u, 1279u, 1280u, 1281u, 5000u};
    for (size_t k = 0u; k < sizeof LENGTHS / sizeof LENGTHS[0]; k++) {
        size_t fill = LENGTHS[k] - 3u;          /* two quotes and the last character */
        int n = snprintf(a, sizeof a, "{\"k\":\"%0*d1\"}\n", (int)fill, 0);
        CHECK(n > 0 && (size_t)n < sizeof a);
        (void)snprintf(b, sizeof b, "{ \"k\" : \"%0*d2\" }\n", (int)fill, 0);
        CHECK(shadow_compare(a, b, &rep) == SHADOW_OK && rep.reason == SHADOW_FIELD);
        (void)snprintf(b, sizeof b, "{ \"k\" : \"%0*d1\" }\n", (int)fill, 0);
        CHECK(shadow_compare(a, b, &rep) == SHADOW_OK && rep.reason == SHADOW_SAME);
    }
    CHECK(shadow_compare("{\"k\":\"a \\\" b\"}\n", "{\"k\":\"a \\\"b\"}\n", &rep) == SHADOW_OK && rep.reason == SHADOW_FIELD);
    PASS("a_difference_at_the_end_of_a_long_value_is_found_at_every_length");
}

int main(void)
{
    test_equal_traces_report_no_difference();
    test_the_repository_fixture_difference_is_found();
    test_only_the_first_difference_is_reported();
    test_fields_are_walked_in_sorted_order_and_nested_paths_are_named();
    test_a_field_present_on_one_side_only_is_reported_as_absent();
    test_a_missing_or_extra_record_is_reported_at_the_first_absent_line();
    test_formatting_that_does_not_change_meaning_is_not_a_difference();
    test_blank_lines_do_not_shift_the_reported_line();
    test_malformed_json_is_refused_with_the_line_and_the_side();
    test_long_values_are_cut_in_the_report_and_bad_arguments_refused();
    test_long_values_that_differ_at_the_end();
    return 0;
}
