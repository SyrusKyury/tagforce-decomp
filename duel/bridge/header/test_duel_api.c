#include <stdio.h>
#include <stdlib.h>

#include "duel_api.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static int token;
static DuelStatus sink(void *user, const void *data, size_t length)
{
    (void)user;
    (void)data;
    (void)length;
    return DUEL_OK;
}

static DuelCreateParams good_create(void)
{
    static const DuelDeckList decks = {NULL, NULL, 0u, 0u};
    DuelCreateParams p = {sizeof(DuelCreateParams), DUEL_API_VERSION_MAJOR, DUEL_API_VERSION_MINOR, 2u, 1u, &token, NULL, 0u, 0u, &decks, 0, 0u, 0u, 0u};
    return p;
}

static void test_create_checks_arguments_then_version(void)
{
    DuelSession *s = (DuelSession *)&token;
    DuelCreateParams p = good_create();
    CHECK(duel_session_create(NULL, &s) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_create(&p, NULL) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_create(&p, &s) == DUEL_NOT_IMPLEMENTED && s == NULL);
    s = (DuelSession *)&token;
    p.struct_size = 4u;
    CHECK(duel_session_create(&p, &s) == DUEL_INVALID_ARGUMENT && s == NULL);
    p = good_create();
    p.player_count = 3u;
    CHECK(duel_session_create(&p, &s) == DUEL_INVALID_ARGUMENT);
    p = good_create();
    p.catalog = NULL;
    CHECK(duel_session_create(&p, &s) == DUEL_INVALID_ARGUMENT);
    p = good_create();
    p.decks = NULL;
    CHECK(duel_session_create(&p, &s) == DUEL_INVALID_ARGUMENT);
    p = good_create();
    p.first_side = 2u;
    CHECK(duel_session_create(&p, &s) == DUEL_INVALID_ARGUMENT);
    p = good_create();
    p.reserved = 1u;
    CHECK(duel_session_create(&p, &s) == DUEL_INVALID_ARGUMENT);
    p = good_create();
    p.api_major = 2u;
    CHECK(duel_session_create(&p, &s) == DUEL_UNSUPPORTED_VERSION);
    p = good_create();
    p.api_major = 70000u;
    CHECK(duel_session_create(&p, &s) == DUEL_UNSUPPORTED_VERSION);
    p = good_create();
    p.struct_size = (uint32_t)sizeof p + 16u;      /* a newer caller with a longer structure is accepted */
    CHECK(duel_session_create(&p, &s) == DUEL_NOT_IMPLEMENTED);
    PASS("create_validates_arguments_before_the_version");
}

static void test_older_minor_is_accepted_newer_is_not(void)
{
    DuelSession *s = NULL;
    DuelCreateParams p = good_create();
    p.api_minor = 0u;
    CHECK(duel_session_create(&p, &s) == DUEL_NOT_IMPLEMENTED);
    p.api_minor = 5u;
    CHECK(duel_session_create(&p, &s) == DUEL_NOT_IMPLEMENTED);   /* the minimum the client declares equals its major.0 */
    PASS("compatible_minors_pass_the_version_gate");
}

static void test_step_and_answer_arguments(void)
{
    DuelStepResult r = {sizeof r, 0u, 0u, 0u, 0u, 0u};
    DuelReceipt rc = {sizeof rc, 0u, 0u, 0u};
    uint32_t c[1] = {7u};
    DuelAnswer a = {sizeof a, 0u, 1u, 1u, c, 1u, 0u};
    DuelSession *s = (DuelSession *)&token;
    CHECK(duel_session_step(NULL, 0u, &r) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_step(s, 0u, NULL) == DUEL_INVALID_ARGUMENT);
    r.struct_size = 8u;
    CHECK(duel_session_step(s, 0u, &r) == DUEL_INVALID_ARGUMENT);
    r.struct_size = sizeof r;
    CHECK(duel_session_step(s, 0u, &r) == DUEL_NOT_IMPLEMENTED);
    CHECK(duel_session_answer(NULL, &a, &rc) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_answer(s, NULL, &rc) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_answer(s, &a, NULL) == DUEL_INVALID_ARGUMENT);
    a.choices = NULL;
    CHECK(duel_session_answer(s, &a, &rc) == DUEL_INVALID_ARGUMENT);
    a.choice_count = 0u;
    CHECK(duel_session_answer(s, &a, &rc) == DUEL_NOT_IMPLEMENTED);
    a.struct_size = 4u;
    CHECK(duel_session_answer(s, &a, &rc) == DUEL_INVALID_ARGUMENT);
    a.struct_size = sizeof a;
    rc.struct_size = 4u;
    CHECK(duel_session_answer(s, &a, &rc) == DUEL_INVALID_ARGUMENT);
    PASS("step_and_answer_reject_bad_arguments");
}

static void test_view_reports_a_required_size(void)
{
    DuelSession *s = (DuelSession *)&token;
    char buf[4];
    size_t need = 99u;
    CHECK(duel_session_view(NULL, 0u, buf, sizeof buf, &need) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_view(s, 0u, buf, sizeof buf, NULL) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_view(s, 0u, NULL, 4u, &need) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_view(s, 0u, NULL, 0u, &need) == DUEL_NOT_IMPLEMENTED && need == 0u);
    PASS("view_needs_a_destination_unless_it_only_asks_the_size");
}

static void test_checkpoint_and_restore_arguments(void)
{
    DuelSession *s = (DuelSession *)&token, *out = (DuelSession *)&token;
    DuelWriter w = {sizeof w, 0u, NULL, sink};
    DuelRestoreParams p = {sizeof p, DUEL_API_VERSION_MAJOR, 0u, 0u, &token, "x", 1u, 0u, 0u};
    CHECK(duel_session_checkpoint(NULL, &w) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_checkpoint(s, NULL) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_checkpoint(s, &w) == DUEL_NOT_IMPLEMENTED);
    w.write = NULL;
    CHECK(duel_session_checkpoint(s, &w) == DUEL_INVALID_ARGUMENT);
    w.write = sink;
    w.reserved = 1u;
    CHECK(duel_session_checkpoint(s, &w) == DUEL_INVALID_ARGUMENT);
    w.reserved = 0u;
    w.struct_size = 4u;
    CHECK(duel_session_checkpoint(s, &w) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_restore(NULL, &out) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_restore(&p, NULL) == DUEL_INVALID_ARGUMENT);
    CHECK(duel_session_restore(&p, &out) == DUEL_NOT_IMPLEMENTED && out == NULL);
    out = (DuelSession *)&token;
    p.manifest = NULL;
    CHECK(duel_session_restore(&p, &out) == DUEL_INVALID_ARGUMENT && out == NULL);
    p.manifest = &token;
    p.input = NULL;
    CHECK(duel_session_restore(&p, &out) == DUEL_INVALID_ARGUMENT);
    p.input_length = 0u;
    CHECK(duel_session_restore(&p, &out) == DUEL_NOT_IMPLEMENTED);
    p.reserved2 = 1u;
    CHECK(duel_session_restore(&p, &out) == DUEL_INVALID_ARGUMENT);
    p.reserved2 = 0u;
    p.api_major = 3u;
    CHECK(duel_session_restore(&p, &out) == DUEL_UNSUPPORTED_VERSION);
    p.api_major = 1u;
    p.struct_size = 1u;
    CHECK(duel_session_restore(&p, &out) == DUEL_INVALID_ARGUMENT);
    PASS("checkpoint_and_restore_validate_before_acting");
}

static void test_destroy_clears_the_handle(void)
{
    DuelSession *s = (DuelSession *)&token;
    CHECK(duel_session_destroy(&s) == DUEL_OK && s == NULL);
    CHECK(duel_session_destroy(&s) == DUEL_OK && s == NULL);
    CHECK(duel_session_destroy(NULL) == DUEL_INVALID_ARGUMENT);
    PASS("destroy_clears_the_callers_handle_and_accepts_an_empty_one");
}

static void test_header_contract_values(void)
{
    CHECK(DUEL_API_VERSION_MAJOR == 1u && DUEL_API_VERSION_MINOR == 1u);
    CHECK((DUEL_CAP_CHECKPOINT & DUEL_CAP_LUA_EXTENSIONS) == 0u && (DUEL_CAP_LUA_EXTENSIONS & DUEL_CAP_CPU_ASSIST) == 0u);
    CHECK(sizeof(DuelStepResult) == 32u && sizeof(DuelReceipt) == 24u);
    PASS("header_constants_and_struct_sizes_are_fixed");
}

int main(void)
{
    test_create_checks_arguments_then_version();
    test_older_minor_is_accepted_newer_is_not();
    test_step_and_answer_arguments();
    test_view_reports_a_required_size();
    test_checkpoint_and_restore_arguments();
    test_destroy_clears_the_handle();
    test_header_contract_values();
    return 0;
}
