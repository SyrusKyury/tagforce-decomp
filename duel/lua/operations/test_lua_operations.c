#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lua_operations.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)
#define RESOLVE(sb, ctxp, text, list, st, err) \
    ops_resolve((sb), (ctxp), (text), strlen(text), 100000u, (list), (st), (err), sizeof(err))

static const OpContext ctx2 = {0u, 2u, OPCAP_LIFE_POINTS};
static OpList list;
static Journal journal;

static LuaSandbox *fresh(void)
{
    LuaSandbox *sb = luasb_open(2u * 1024u * 1024u);
    CHECK(sb != NULL && ops_install(sb) == OPS_OK);
    return sb;
}

static void test_a_resolve_proposes_typed_operations(void)
{
    LuaSandbox *sb = fresh();
    LuaSbStatus st;
    char err[160];
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(ctx.controller, 300) ctx:lose_lp(1, 500)", &list, &st, err) == OPS_OK && st == LUASB_OK);
    CHECK(list.count == 2u);
    CHECK(list.op[0].kind == OP_GAIN_LP && list.op[0].player == 0u && list.op[0].amount == 300);
    CHECK(list.op[1].kind == OP_LOSE_LP && list.op[1].player == 1u && list.op[1].amount == 500);
    CHECK(RESOLVE(sb, &ctx2, "local x = 1", &list, &st, err) == OPS_OK && list.count == 0u);
    CHECK(RESOLVE(sb, &ctx2, "return 12", &list, &st, err) == OPS_OK && list.count == 0u);
    luasb_close(sb);
    PASS("a_resolve_script_only_proposes_typed_operations");
}

static void test_each_call_is_validated_when_made(void)
{
    LuaSandbox *sb = fresh();
    LuaSbStatus st;
    char err[160];
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 5) ctx:gain_lp(0, '300')", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(st == LUASB_SCRIPT_ERROR && list.count == 0u);
    CHECK(RESOLVE(sb, &ctx2, "ctx:lose_lp('1', 50)", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 300.0)", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(2, 100)", &list, &st, err) == OPS_SCRIPT_FAILED && st == LUASB_SCRIPT_ERROR && list.count == 0u);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(-1, 100)", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 0)", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, -5)", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 1000001)", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 1.5)", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 'x')", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(RESOLVE(sb, &ctx2, "ctx.gain_lp(0, 100)", &list, &st, err) == OPS_SCRIPT_FAILED);        /* not called as a method */
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 1000000)", &list, &st, err) == OPS_OK && list.count == 1u);
    luasb_close(sb);
    PASS("a_bad_recipient_amount_or_call_style_is_a_script_error");
}

static void test_failure_discards_everything_proposed(void)
{
    LuaSandbox *sb = fresh();
    LuaSbStatus st;
    char err[160];
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 100) ctx:gain_lp(1, 200) error('boom')", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(list.count == 0u && st == LUASB_SCRIPT_ERROR);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(0, 100) while true do end", &list, &st, err) == OPS_SCRIPT_FAILED && st == LUASB_BUDGET_EXCEEDED && list.count == 0u);
    CHECK(RESOLVE(sb, &ctx2, "ctx:gain_lp(1, 7)", &list, &st, err) == OPS_OK && list.count == 1u && list.op[0].amount == 7);   /* no leftovers */
    luasb_close(sb);
    PASS("a_failed_resolve_returns_no_operations_and_leaves_no_leftovers");
}

static void test_capabilities_and_list_size(void)
{
    LuaSandbox *sb = fresh();
    LuaSbStatus st;
    char err[160];
    OpContext none = {0u, 2u, 0u};
    CHECK(RESOLVE(sb, &none, "ctx:gain_lp(0, 100)", &list, &st, err) == OPS_SCRIPT_FAILED);
    CHECK(strstr(err, "capability") != NULL);
    CHECK(RESOLVE(sb, &ctx2, "for i = 1, 64 do ctx:gain_lp(0, 1) end", &list, &st, err) == OPS_OK && list.count == 64u);
    CHECK(RESOLVE(sb, &ctx2, "for i = 1, 65 do ctx:gain_lp(0, 1) end", &list, &st, err) == OPS_SCRIPT_FAILED);
    OpContext tag = {3u, 4u, OPCAP_LIFE_POINTS};
    CHECK(RESOLVE(sb, &tag, "ctx:lose_lp(3, 10) return ctx.controller", &list, &st, err) == OPS_OK && list.count == 1u && list.op[0].player == 3u);
    luasb_close(sb);
    PASS("capabilities_the_player_count_and_the_list_limit_are_enforced");
}

static void test_apply_is_all_or_nothing(void)
{
    int32_t lp[2] = {8000, 8000};
    int32_t before[2];
    journal_init(&journal);
    list.count = 3u;
    list.op[0] = (Op){OP_GAIN_LP, 0u, 300};
    list.op[1] = (Op){OP_LOSE_LP, 1u, 9000};
    list.op[2] = (Op){OP_LOSE_LP, 0u, 100};
    CHECK(ops_apply(&list, &journal, lp, 2u) == OPS_OK);
    CHECK(lp[0] == 8200 && lp[1] == 0);                 /* losses stop at zero */
    CHECK(journal_count(&journal) == 3u);
    JournalEvent e;
    CHECK(journal_get(&journal, 1u, &e) == JOURNAL_OK && e.kind == OPS_EVENT_KIND && e.actor == 1u && e.value[0] == OP_LOSE_LP && e.value[1] == 9000u);

    memcpy(before, lp, sizeof lp);
    list.count = 2u;
    list.op[0] = (Op){OP_GAIN_LP, 0u, 100};
    list.op[1] = (Op){OP_GAIN_LP, 5u, 100};              /* the second operation is invalid */
    CHECK(ops_apply(&list, &journal, lp, 2u) == OPS_INVALID_ARGUMENT);
    CHECK(memcmp(before, lp, sizeof lp) == 0 && journal_count(&journal) == 3u && !journal.open);
    lp[0] = OPS_LP_MAX - 5;
    list.count = 1u;
    list.op[0] = (Op){OP_GAIN_LP, 0u, 10};
    CHECK(ops_apply(&list, &journal, lp, 2u) == OPS_INVALID_ARGUMENT && lp[0] == OPS_LP_MAX - 5);
    PASS("apply_changes_life_points_and_journal_only_for_a_fully_valid_list");
}

static void test_apply_survives_a_journal_that_cannot_take_it(void)
{
    int32_t lp[2] = {1000, 1000};
    journal_init(&journal);
    for (uint32_t i = 0u; i < JOURNAL_CAPACITY - 1u; i++) {
        CHECK(journal_begin(&journal) == JOURNAL_OK && journal_append(&journal, 9u, 0u, 0u, 0u, NULL) == JOURNAL_OK && journal_commit(&journal) == JOURNAL_OK);
    }
    list.count = 2u;
    list.op[0] = (Op){OP_GAIN_LP, 0u, 100};
    list.op[1] = (Op){OP_GAIN_LP, 1u, 100};
    CHECK(ops_apply(&list, &journal, lp, 2u) == OPS_JOURNAL_ERROR);
    CHECK(lp[0] == 1000 && lp[1] == 1000 && journal_count(&journal) == JOURNAL_CAPACITY - 1u && !journal.open && journal.staged == 0u);
    CHECK(journal_begin(&journal) == JOURNAL_OK);          /* a transaction is already open: apply must refuse and not touch it */
    CHECK(ops_apply(&list, &journal, lp, 2u) == OPS_JOURNAL_ERROR && lp[0] == 1000 && journal.open);
    CHECK(journal_discard(&journal) == JOURNAL_OK);
    PASS("a_journal_error_leaves_life_points_and_journal_unchanged");
}

static void test_arguments(void)
{
    LuaSandbox *sb = fresh();
    LuaSbStatus st = LUASB_SCRIPT_ERROR;
    char err[160];
    int32_t lp[2] = {1, 1};
    OpContext bad_players = {0u, 3u, OPCAP_LIFE_POINTS};
    OpContext bad_controller = {2u, 2u, OPCAP_LIFE_POINTS};
    CHECK(ops_install(NULL) == OPS_INVALID_ARGUMENT);
    CHECK(RESOLVE(NULL, &ctx2, "x=1", &list, &st, err) == OPS_INVALID_ARGUMENT && st == LUASB_OK);
    CHECK(RESOLVE(sb, NULL, "x=1", &list, &st, err) == OPS_INVALID_ARGUMENT);
    CHECK(RESOLVE(sb, &ctx2, "x=1", NULL, &st, err) == OPS_INVALID_ARGUMENT);
    CHECK(RESOLVE(sb, &bad_players, "x=1", &list, &st, err) == OPS_INVALID_ARGUMENT);
    CHECK(RESOLVE(sb, &bad_controller, "x=1", &list, &st, err) == OPS_INVALID_ARGUMENT);
    CHECK(ops_apply(NULL, &journal, lp, 2u) == OPS_INVALID_ARGUMENT);
    CHECK(ops_apply(&list, NULL, lp, 2u) == OPS_INVALID_ARGUMENT);
    CHECK(ops_apply(&list, &journal, NULL, 2u) == OPS_INVALID_ARGUMENT);
    CHECK(ops_apply(&list, &journal, lp, 0u) == OPS_INVALID_ARGUMENT);
    CHECK(ops_apply(&list, &journal, lp, 5u) == OPS_INVALID_ARGUMENT);
    luasb_close(sb);
    LuaSandbox *plain = luasb_open(2u * 1024u * 1024u);
    CHECK(plain != NULL && RESOLVE(plain, &ctx2, "x=1", &list, &st, err) == OPS_INSTALL_FAILED);   /* not installed */
    luasb_close(plain);
    LuaSandbox *tiny = luasb_open(20u * 1024u);
    if (tiny != NULL) {
        (void)ops_install(tiny);        /* may fail for lack of memory; it must not crash */
        luasb_close(tiny);
    }
    PASS("arguments_are_checked_and_an_uninstalled_sandbox_is_refused");
}

int main(void)
{
    test_a_resolve_proposes_typed_operations();
    test_each_call_is_validated_when_made();
    test_failure_discards_everything_proposed();
    test_capabilities_and_list_size();
    test_apply_is_all_or_nothing();
    test_apply_survives_a_journal_that_cannot_take_it();
    test_arguments();
    return 0;
}
