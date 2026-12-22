#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lua_queries.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)
#define RUN(sb, text, res, err) luasb_run((sb), (text), strlen(text), "t", 200000u, (res), (err), sizeof(err))

static ZoneTable table;
static TeamLayout layout;
static ViewEntry view[256];
static size_t view_n;

static void put(uint32_t id, uint8_t player, ZoneKind kind, uint32_t pos)
{
    InstanceId i = {id};
    ZoneId z = {player, (uint8_t)kind};
    CHECK(zones_place(&table, i, z, pos) == ZONES_OK);
}

/* Viewer 0. P0: deck 1,2,3 (hidden)  hand 4,5  monster slot 0 = 6  graveyard 7.  P1: hand 13 (hidden)  monster slot 1 = 14. */
static LuaSandbox *fresh(void)
{
    CHECK(zones_init(&table, 2u) == ZONES_OK && teams_layout_init(&layout, 2u) == TEAMS_OK);
    put(1u, 0u, ZONE_DECK, 0u); put(2u, 0u, ZONE_DECK, 1u); put(3u, 0u, ZONE_DECK, 2u);
    put(4u, 0u, ZONE_HAND, 0u); put(5u, 0u, ZONE_HAND, 1u);
    put(6u, 0u, ZONE_MONSTER, 0u); put(7u, 0u, ZONE_GRAVEYARD, 0u);
    put(13u, 1u, ZONE_HAND, 0u); put(14u, 1u, ZONE_MONSTER, 1u);
    CHECK(view_build(&table, &layout, 0u, view, 256u, &view_n) == VIEW_OK);
    LuaSandbox *sb = luasb_open(2u * 1024u * 1024u);
    CHECK(sb != NULL && qry_install(sb, view, view_n) == QRY_OK);
    return sb;
}

static void test_counts_include_hidden_cards(void)
{
    LuaSandbox *sb = fresh();
    int64_t r = 0;
    char err[160];
    CHECK(RUN(sb, "return View.count(0, 'deck') * 1000 + View.count(0, 'hand') * 100 + View.count(1, 'hand') * 10 + View.count(1, 'deck')", &r, err) == LUASB_OK && r == 3210);
    CHECK(RUN(sb, "return View.count(0, 'extra') + View.count(1, 'graveyard')", &r, err) == LUASB_OK && r == 0);
    luasb_close(sb);
    PASS("count_reports_every_card_of_a_zone_hidden_ones_too");
}

static void test_cards_and_at_never_reveal_hidden_identities(void)
{
    LuaSandbox *sb = fresh();
    int64_t r = 0;
    char err[160];
    CHECK(RUN(sb, "local c = View.cards(0, 'hand') return #c * 100 + c[1] * 10 + c[2]", &r, err) == LUASB_OK && r == 245);
    CHECK(RUN(sb, "return #View.cards(0, 'deck') + #View.cards(1, 'hand')", &r, err) == LUASB_OK && r == 0);
    CHECK(RUN(sb, "return View.at(0, 'hand', 1)", &r, err) == LUASB_OK && r == 5);
    CHECK(RUN(sb, "return View.at(1, 'hand', 0)", &r, err) == LUASB_OK && r == 0);
    CHECK(RUN(sb, "return View.at(0, 'deck', 2)", &r, err) == LUASB_OK && r == 0);
    CHECK(RUN(sb, "return View.at(0, 'hand', 5) == nil and 1 or 0", &r, err) == LUASB_OK && r == 1);
    CHECK(RUN(sb, "return View.at(0, 'monster', 0) * 100 + View.at(1, 'monster', 1)", &r, err) == LUASB_OK && r == 614);
    luasb_close(sb);
    PASS("cards_and_at_return_visible_ids_zero_for_hidden_and_nil_for_empty");
}

static void test_locate(void)
{
    LuaSandbox *sb = fresh();
    int64_t r = 0;
    char err[160];
    CHECK(RUN(sb, "local p, z, pos = View.locate(5) return p * 100 + pos * 10 + #z", &r, err) == LUASB_OK && r == 14);
    CHECK(RUN(sb, "local p, z = View.locate(14) return p * 100 + (z == 'monster' and 1 or 0)", &r, err) == LUASB_OK && r == 101);
    CHECK(RUN(sb, "return View.locate(2) == nil and 1 or 0", &r, err) == LUASB_OK && r == 1);       /* a hidden card cannot be found */
    CHECK(RUN(sb, "return View.locate(0) == nil and View.locate(-3) == nil and 1 or 0", &r, err) == LUASB_OK && r == 1);
    luasb_close(sb);
    PASS("locate_finds_only_visible_cards");
}

static void test_queries_are_pure_and_the_host_view_is_untouched(void)
{
    LuaSandbox *sb = fresh();
    static ViewEntry copy[256];
    int64_t r = 0;
    char err[160];
    memcpy(copy, view, sizeof view);
    const char *q = "local t = View.cards(0, 'hand') t[1] = 99 t[3] = 77 return View.count(0, 'hand') * 1000 + View.cards(0, 'hand')[1]";
    CHECK(RUN(sb, q, &r, err) == LUASB_OK && r == 2004);
    CHECK(RUN(sb, q, &r, err) == LUASB_OK && r == 2004);
    CHECK(RUN(sb, "View.count = nil return 1", &r, err) == LUASB_OK);          /* a script may break its own copy of the table ... */
    luasb_close(sb);
    CHECK(memcmp(copy, view, sizeof view) == 0);                                /* ... never the host's view */
    sb = fresh();
    CHECK(RUN(sb, "return View.count(0, 'hand')", &r, err) == LUASB_OK && r == 2);
    luasb_close(sb);
    PASS("repeating_a_query_gives_the_same_answer_and_cannot_change_the_view");
}

static void test_bad_arguments_are_script_errors(void)
{
    LuaSandbox *sb = fresh();
    int64_t r = 0;
    char err[160];
    CHECK(RUN(sb, "return View.count(0, 'hand\\0extra')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.cards(0, 'deck\\0')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.at(0, 'hand\\0extra', 0)", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.count('0', 'hand')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.count(7, 'hand')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.count(-1, 'hand')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.count(0, 'sideboard')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.count(0)", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.count('x', 'hand')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.at(0, 'hand', 'x')", &r, err) == LUASB_SCRIPT_ERROR);
    CHECK(RUN(sb, "return View.count(0, 'hand')", &r, err) == LUASB_OK && r == 2);   /* still usable */
    luasb_close(sb);
    PASS("bad_player_or_zone_arguments_raise_errors_and_leave_the_sandbox_usable");
}

static void test_install_replaces_the_copy_and_checks_arguments(void)
{
    LuaSandbox *sb = fresh();
    int64_t r = 0;
    char err[160];
    ViewEntry one[1] = {{99u, 0u, ZONE_HAND, 0u}};
    CHECK(qry_install(sb, one, 1u) == QRY_OK);
    CHECK(RUN(sb, "return View.count(0, 'hand') * 100 + View.at(0, 'hand', 0)", &r, err) == LUASB_OK && r == 199);
    CHECK(qry_install(sb, NULL, 0u) == QRY_OK);
    CHECK(RUN(sb, "return View.count(0, 'hand')", &r, err) == LUASB_OK && r == 0);
    CHECK(qry_install(NULL, one, 1u) == QRY_INVALID_ARGUMENT);
    CHECK(qry_install(sb, NULL, 1u) == QRY_INVALID_ARGUMENT);
    CHECK(qry_install(sb, one, QRY_MAX_ENTRIES + 1u) == QRY_INVALID_ARGUMENT);
    luasb_close(sb);
    LuaSandbox *tiny = luasb_open(20u * 1024u);
    if (tiny != NULL) {
        (void)qry_install(tiny, view, view_n);      /* may fail for lack of memory; it must not crash */
        luasb_close(tiny);
    }
    PASS("installing_again_replaces_the_copy_and_arguments_are_checked");
}

int main(void)
{
    test_counts_include_hidden_cards();
    test_cards_and_at_never_reveal_hidden_identities();
    test_locate();
    test_queries_are_pure_and_the_host_view_is_untouched();
    test_bad_arguments_are_script_errors();
    test_install_replaces_the_copy_and_checks_arguments();
    return 0;
}
