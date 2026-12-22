#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_custom.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static CustomDuel duel;
static CustomTable table;
static CustomTable other;
static LocalResult ra;
static LocalResult rb;

static const char *TEXT = "# name-less: atk def level\n1800 1200 4\n\n2400 1000 4   \n  1000 2000 3\r\n100 100 1";

static void test_parse_reads_cards_and_ignores_blanks_and_comments(void)
{
    uint32_t line = 99u;
    CHECK(custom_table_parse(TEXT, &table, &line) == CUSTOM_OK && line == 0u);
    CHECK(table.count == 4u);
    CHECK(table.card[0].atk == 1800 && table.card[0].def == 1200 && table.card[0].level == 4u);
    CHECK(table.card[2].atk == 1000 && table.card[2].level == 3u && table.card[3].level == 1u);
    PASS("a_table_text_is_parsed_ignoring_blank_lines_and_comments");
}

static void test_bad_text_names_the_first_bad_line_and_leaves_an_empty_table(void)
{
    static const char *const BAD[] = {"1800 1200\n", "1800 1200 4 9\n", "x 1 4\n", "1800 1200 0\n", "1800 1200 13\n",
                                      "-1 1200 4\n", "1000001 1 4\n", "1 1 4\n9999999999999999999999 1 4\n", "", "# only a comment\n"};
    static const uint32_t LINE[] = {1u, 1u, 1u, 1u, 1u, 1u, 1u, 2u, 1u, 1u};
    for (size_t i = 0u; i < sizeof BAD / sizeof BAD[0]; i++) {
        uint32_t line = 0u;
        CHECK(custom_table_parse(BAD[i], &table, &line) == CUSTOM_BAD_TEXT);
        CHECK(line == LINE[i] && table.count == 0u);
    }
    CHECK(custom_table_parse(NULL, &table, NULL) == CUSTOM_INVALID_ARGUMENT);
    CHECK(custom_table_parse("1 1 1", NULL, NULL) == CUSTOM_INVALID_ARGUMENT);
    PASS("malformed_tables_are_refused_with_the_line_number");
}

static void test_the_table_size_limit(void)
{
    static char big[CUSTOM_MAX_CARDS * 16u + 64u];
    size_t n = 0u;
    for (uint32_t i = 0u; i < CUSTOM_MAX_CARDS; i++) {
        n += (size_t)snprintf(big + n, sizeof big - n, "%u 100 4\n", 500u + i);
    }
    CHECK(custom_table_parse(big, &table, NULL) == CUSTOM_OK && table.count == CUSTOM_MAX_CARDS);
    (void)snprintf(big + n, sizeof big - n, "1 1 1\n");
    uint32_t line = 0u;
    CHECK(custom_table_parse(big, &table, &line) == CUSTOM_BAD_TEXT && line == CUSTOM_MAX_CARDS + 1u);
    PASS("more_cards_than_the_limit_are_refused");
}

static void test_identity_depends_on_the_numbers(void)
{
    CHECK(custom_table_parse(TEXT, &table, NULL) == CUSTOM_OK && custom_table_parse(TEXT, &other, NULL) == CUSTOM_OK);
    CHECK(custom_table_identity(&table) == custom_table_identity(&other));
    other.card[1].atk++;
    CHECK(custom_table_identity(&table) != custom_table_identity(&other));
    other = table;
    other.count--;
    CHECK(custom_table_identity(&table) != custom_table_identity(&other));
    CHECK(custom_table_identity(NULL) != 0u);
    PASS("the_catalog_identity_follows_the_numbers_and_the_count");
}

static void test_a_duel_with_custom_cards_finishes_cleanly_in_both_modes(void)
{
    CHECK(custom_table_parse("1800 1200 4\n2400 1000 4\n1000 2000 3\n500 500 2\n", &table, NULL) == CUSTOM_OK);
    for (uint64_t seed = 1u; seed <= 12u; seed++) {
        for (uint8_t seats = 2u; seats <= 4u; seats = (uint8_t)(seats + 2u)) {
            CHECK(custom_play(&duel, &table, seed, seats, &ra) == CUSTOM_OK);
            CHECK(ra.winner <= 2u && ra.foreign_hand_choices == 0u && ra.role_errors == 0u && ra.events > 0u);
            CHECK(seats == 4u || ra.rotations == 0u);
        }
    }
    PASS("duels_with_table_cards_finish_in_solo_and_tag_without_violations");
}

static void test_the_numbers_of_the_cards_decide_the_duel(void)
{
    CHECK(custom_table_parse("2400 1000 4\n", &table, NULL) == CUSTOM_OK);
    CHECK(custom_table_parse("100 100 4\n", &other, NULL) == CUSTOM_OK);
    CHECK(custom_play(&duel, &table, 5u, 2u, &ra) == CUSTOM_OK && custom_play(&duel, &other, 5u, 2u, &rb) == CUSTOM_OK);
    CHECK(ra.digest != rb.digest || ra.lp[0] != rb.lp[0] || ra.lp[1] != rb.lp[1]);
    CHECK(custom_play(&duel, &table, 5u, 2u, &rb) == CUSTOM_OK && ra.digest == rb.digest && ra.legal_digest == rb.legal_digest);
    PASS("the_card_numbers_change_the_duel_and_the_same_input_repeats_it");
}

static void test_high_level_cards_without_tribute_do_not_hang(void)
{
    CHECK(custom_table_parse("3000 2500 8\n", &table, NULL) == CUSTOM_OK);
    CHECK(custom_play(&duel, &table, 9u, 2u, &ra) == CUSTOM_OK);
    CHECK(ra.turns <= 80u);
    PASS("a_deck_of_cards_that_need_a_tribute_ends_by_the_turn_limit");
}

static void test_play_refuses_bad_arguments(void)
{
    CHECK(custom_table_parse("1800 1200 4\n", &table, NULL) == CUSTOM_OK);
    CHECK(custom_play(NULL, &table, 1u, 2u, &ra) == CUSTOM_INVALID_ARGUMENT);
    CHECK(custom_play(&duel, NULL, 1u, 2u, &ra) == CUSTOM_INVALID_ARGUMENT);
    CHECK(custom_play(&duel, &table, 1u, 2u, NULL) == CUSTOM_INVALID_ARGUMENT);
    CHECK(custom_play(&duel, &table, 1u, 3u, &ra) == CUSTOM_INVALID_ARGUMENT);
    CustomTable empty;
    memset(&empty, 0, sizeof empty);
    CHECK(custom_play(&duel, &empty, 1u, 2u, &ra) == CUSTOM_INVALID_ARGUMENT);
    PASS("play_refuses_null_arguments_an_empty_table_and_a_bad_seat_count");
}

int main(void)
{
    test_parse_reads_cards_and_ignores_blanks_and_comments();
    test_bad_text_names_the_first_bad_line_and_leaves_an_empty_table();
    test_the_table_size_limit();
    test_identity_depends_on_the_numbers();
    test_a_duel_with_custom_cards_finishes_cleanly_in_both_modes();
    test_the_numbers_of_the_cards_decide_the_duel();
    test_high_level_cards_without_tribute_do_not_hang();
    test_play_refuses_bad_arguments();
    return 0;
}
