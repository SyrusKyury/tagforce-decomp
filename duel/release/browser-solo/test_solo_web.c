#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "solo_web.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static char a[4096];
static char b[4096];

static unsigned field(const char *text, const char *name)
{
    const char *p = strstr(text, name);
    return p == NULL ? 0xFFFFFFFFu : (unsigned)strtoul(p + strlen(name), NULL, 10);
}

static void test_a_duel_reaches_a_result_with_clean_invariants(void)
{
    CHECK(solo_web_run(20260101u, a, sizeof a) == SOLO_WEB_OK);
    CHECK(strstr(a, "FAILED") == NULL);
    CHECK(field(a, "winner ") <= 2u);
    CHECK(field(a, "turns ") >= 1u && field(a, "turns ") <= 60u);
    CHECK(field(a, "decisions ") > 0u && field(a, "events ") > 0u);
    CHECK(field(a, "hidden_info_violations ") == 0u && field(a, "role_errors ") == 0u);
    PASS("a_solo_duel_reaches_a_result_with_no_hidden_information_violation");
}

static void test_same_seed_same_bytes_other_seed_other_text(void)
{
    CHECK(solo_web_run(7u, a, sizeof a) == SOLO_WEB_OK && solo_web_run(7u, b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) == 0);
    int differs = 0;
    for (unsigned s = 8u; s < 14u; s++) {
        CHECK(solo_web_run(s, b, sizeof b) == SOLO_WEB_OK);
        differs |= strcmp(a, b) != 0;
    }
    CHECK(differs);
    memset(b, 0xAA, sizeof b);
    CHECK(solo_web_run(7u, b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) == 0); /* no state left from earlier runs */
    PASS("the_same_seed_gives_the_same_text_and_other_seeds_other_text");
}

static size_t read_file(const char *name, char *golden, size_t capacity, int strip_cr)
{
    char rel[128];
    (void)snprintf(rel, sizeof rel, "duel/release/browser-solo/%s", name);
    FILE *f = fopen(name, "rb");
    if (f == NULL) {
        f = fopen(rel, "rb");
    }
    if (f == NULL) {
        const char *here = __FILE__;
        char path[1024];
        const char *s1 = strrchr(here, '/');
        const char *s2 = strrchr(here, '\\');
        const char *slash = s2 > s1 ? s2 : s1;
        size_t n = slash == NULL ? 0u : (size_t)(slash - here) + 1u;
        if (n + 20u < sizeof path) {
            memcpy(path, here, n);
            if (strlen(name) + n + 1u < sizeof path) {
                strcpy(path + n, name);
            }
            f = fopen(path, "rb");
        }
    }
    CHECK(f != NULL);
    size_t got = fread(golden, 1u, capacity - 1u, f);
    fclose(f);
    size_t w = 0u;
    for (size_t r = 0u; r < got; r++) {
        if (!strip_cr || golden[r] != '\r') {
            golden[w++] = golden[r];
        }
    }
    golden[w] = '\0';
    return w;
}

static void read_golden(const char *name, char *golden, size_t capacity)
{
    (void)read_file(name, golden, capacity, 1);
}

static void test_the_transcript_equals_the_golden_text(void)
{
    char golden[2048];
    read_golden("expected_output.txt", golden, sizeof golden);
    CHECK(solo_web_run(20260101u, a, sizeof a) == SOLO_WEB_OK);
    CHECK(strcmp(a, golden) == 0);
    PASS("the_transcript_equals_the_golden_text_recorded_for_the_wasm_comparison");
}

static void test_the_tag_transcript_equals_its_golden_text(void)
{
    char golden[2048];
    read_golden("expected_tag.txt", golden, sizeof golden);
    CHECK(solo_web_run_tag(20260101u, a, sizeof a) == SOLO_WEB_OK);
    CHECK(strcmp(a, golden) == 0);
    PASS("the_tag_transcript_equals_its_golden_text");
}

static void test_tag_duels_rotate_partners_and_stay_clean(void)
{
    for (unsigned s = 1u; s <= 20u; s++) {
        CHECK(solo_web_run_tag(s, a, sizeof a) == SOLO_WEB_OK);
        CHECK(field(a, "hidden_info_violations ") == 0u && field(a, "role_errors ") == 0u);
        CHECK(field(a, "winner ") <= 2u);
        CHECK(field(a, "rotations ") >= 1u || field(a, "turns ") < 3u);
    }
    CHECK(solo_web_run_tag(5u, a, sizeof a) == SOLO_WEB_OK && solo_web_run_tag(5u, b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) == 0);
    CHECK(solo_web_run_tag(5u, a, SOLO_WEB_MIN_OUTPUT - 1u) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_tag(5u, NULL, 4096u) == SOLO_WEB_INVALID_ARGUMENT);
    PASS("tag_duels_rotate_partners_are_deterministic_and_refuse_bad_buffers");
}

static void test_many_seeds_finish_cleanly(void)
{
    for (unsigned s = 1u; s <= 30u; s++) {
        CHECK(solo_web_run(s, a, sizeof a) == SOLO_WEB_OK);
        CHECK(field(a, "hidden_info_violations ") == 0u && field(a, "role_errors ") == 0u);
        CHECK(field(a, "winner ") <= 2u);
    }
    PASS("thirty_seeds_finish_without_a_violation");
}

static void test_bad_arguments(void)
{
    CHECK(solo_web_run(1u, NULL, 4096u) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run(1u, a, SOLO_WEB_MIN_OUTPUT - 1u) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run(1u, a, 0u) == SOLO_WEB_INVALID_ARGUMENT);
    PASS("a_missing_or_small_buffer_is_refused");
}

static void test_custom_cards_run_in_both_modes_and_bad_tables_are_reported(void)
{
    const char *table = "1800 1200 4\n2400 1000 4\n1000 2000 3\n";
    CHECK(solo_web_run_custom(7u, table, 2u, a, sizeof a) == SOLO_WEB_OK);
    CHECK(strncmp(a, "custom duel seed 7", 18) == 0 && field(a, "cards ") == 3u && field(a, "seats ") == 2u);
    CHECK(field(a, "hidden_info_violations ") == 0u && field(a, "role_errors ") == 0u);
    CHECK(solo_web_run_custom(7u, table, 2u, b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) == 0);
    CHECK(solo_web_run_custom(7u, table, 4u, b, sizeof b) == SOLO_WEB_OK && field(b, "seats ") == 4u && strcmp(a, b) != 0);
    CHECK(solo_web_run_custom(7u, "100 100 4\n", 2u, b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) != 0);
    CHECK(solo_web_run_custom(7u, "1800 1200\n", 2u, a, sizeof a) == SOLO_WEB_BAD_TABLE && strstr(a, "line 1") != NULL);
    CHECK(solo_web_run_custom(7u, table, 3u, a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_custom(7u, NULL, 2u, a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_custom(7u, table, 2u, a, SOLO_WEB_MIN_OUTPUT - 1u) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_custom(7u, table, 2u, NULL, 4096u) == SOLO_WEB_INVALID_ARGUMENT);
    PASS("custom_cards_play_in_solo_and_tag_and_a_bad_table_names_its_line");
}

static char catalog_bytes[16384];

static void test_a_compiled_catalog_plays_with_real_effects_in_both_modes(void)
{
    size_t n = read_file("sample.tfcards", catalog_bytes, sizeof catalog_bytes, 0);
    CHECK(n > 1000u);
    for (unsigned seats = 2u; seats <= 4u; seats += 2u) {
        for (unsigned s = 1u; s <= 6u; s++) {
            CHECK(solo_web_run_catalog(s, catalog_bytes, n, seats, a, sizeof a) == SOLO_WEB_OK);
            CHECK(strncmp(a, "catalog duel seed", 17) == 0 && field(a, "usable_cards ") > 10u && field(a, "seats ") == seats);
            CHECK(field(a, "scripts_failed ") == 0u && field(a, "hidden_info_violations ") == 0u && field(a, "role_errors ") == 0u);
        }
    }
    CHECK(solo_web_run_catalog(3u, catalog_bytes, n, 2u, a, sizeof a) == SOLO_WEB_OK);
    CHECK(solo_web_run_catalog(3u, catalog_bytes, n, 2u, b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) == 0);
    CHECK(solo_web_run_catalog(4u, catalog_bytes, n, 2u, b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) != 0);
    PASS("a_compiled_catalog_plays_with_real_effects_in_solo_and_tag_without_failed_scripts");
}

static void test_a_bad_catalog_is_refused_without_a_crash(void)
{
    size_t n = read_file("sample.tfcards", catalog_bytes, sizeof catalog_bytes, 0);
    CHECK(solo_web_run_catalog(1u, catalog_bytes, 10u, 2u, a, sizeof a) == SOLO_WEB_BAD_CATALOG);   /* truncated */
    catalog_bytes[n / 2u] ^= 0x55;                                                                  /* one byte changed: the hash fails */
    CHECK(solo_web_run_catalog(1u, catalog_bytes, n, 2u, a, sizeof a) == SOLO_WEB_BAD_CATALOG && strstr(a, "FAILED catalog") != NULL);
    CHECK(solo_web_run_catalog(1u, "TFCC", 4u, 2u, a, sizeof a) == SOLO_WEB_BAD_CATALOG);
    CHECK(solo_web_run_catalog(1u, NULL, 4u, 2u, a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_catalog(1u, catalog_bytes, 0u, 2u, a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_catalog(1u, catalog_bytes, n, 3u, a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_catalog(1u, catalog_bytes, n, 2u, a, SOLO_WEB_MIN_OUTPUT - 1u) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_catalog(1u, catalog_bytes, n, 2u, NULL, 4096u) == SOLO_WEB_INVALID_ARGUMENT);
    PASS("a_damaged_or_truncated_catalog_is_refused_and_bad_arguments_too");
}

static void test_the_catalog_transcript_equals_its_golden_text(void)
{
    char golden[4096];
    read_golden("expected_catalog.txt", golden, sizeof golden);
    size_t n = read_file("sample.tfcards", catalog_bytes, sizeof catalog_bytes, 0);
    CHECK(solo_web_run_catalog(20260101u, catalog_bytes, n, 2u, a, sizeof a) == SOLO_WEB_OK);
    size_t len = strlen(a);
    CHECK(solo_web_run_catalog(20260101u, catalog_bytes, n, 4u, a + len, sizeof a - len) == SOLO_WEB_OK);
    CHECK(strcmp(a, golden) == 0);
    PASS("the_catalog_transcript_equals_its_golden_text");
}

static void test_a_chosen_deck_is_played_and_a_bad_line_is_named(void)
{
    size_t n = read_file("sample.tfcards", catalog_bytes, sizeof catalog_bytes, 0);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, "lab.sky-whelp\nlab.lancer", a, sizeof a) == SOLO_WEB_OK);
    CHECK(strncmp(a, "catalog duel seed 3\n", 20) == 0 && field(a, "usable_cards ") == 2u && field(a, "scripts_failed ") == 0u);
    CHECK(strstr(a, "script_error") == NULL);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, "lab.sky-whelp\nlab.lancer\n", b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) == 0);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, "lab.sky-whelp\n", b, sizeof b) == SOLO_WEB_OK && strcmp(a, b) != 0);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 4u, "lab.lancer\n", b, sizeof b) == SOLO_WEB_OK && field(b, "seats ") == 4u);
    char full[21u * 11u + 1u] = "";
    for (int i = 0; i < 20; i++) {
        strcat(full, "lab.lancer\n");
    }
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 4u, full, a, sizeof a) == SOLO_WEB_OK && field(a, "usable_cards ") == 20u);
    strcat(full, "lab.lancer\n");
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, full, a, sizeof a) == SOLO_WEB_BAD_DECK && strstr(a, "line 21") != NULL);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, "lab.lancer\nlab.nobody", a, sizeof a) == SOLO_WEB_BAD_DECK);
    CHECK(strcmp(a, "FAILED deck: line 2\n") == 0);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, "lab.twin-dragon", a, sizeof a) == SOLO_WEB_BAD_DECK); /* a fusion monster */
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, "", a, sizeof a) == SOLO_WEB_BAD_DECK);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, "\nlab.lancer", a, sizeof a) == SOLO_WEB_BAD_DECK);
    char longer[200];
    memset(longer, 'x', sizeof longer - 1u);
    longer[sizeof longer - 1u] = '\0';
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, longer, a, sizeof a) == SOLO_WEB_BAD_DECK);
    CHECK(solo_web_run_deck(3u, catalog_bytes, 10u, 2u, "lab.lancer", a, sizeof a) == SOLO_WEB_BAD_CATALOG);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 3u, "lab.lancer", a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, NULL, a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_deck(3u, NULL, n, 2u, "lab.lancer", a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_run_deck(3u, catalog_bytes, n, 2u, "lab.lancer", a, SOLO_WEB_MIN_OUTPUT - 1u) == SOLO_WEB_INVALID_ARGUMENT);
    PASS("a_chosen_deck_is_played_and_a_bad_line_is_named");
}

static void test_the_check_lists_every_card_with_its_state(void)
{
    size_t n = read_file("sample.tfcards", catalog_bytes, sizeof catalog_bytes, 0);
    CHECK(solo_web_check_catalog(catalog_bytes, n, a, sizeof a) == SOLO_WEB_OK);
    unsigned lines = 0u;
    for (const char *p = a; *p != '\0'; p++) {
        lines += *p == '\n' ? 1u : 0u;
    }
    CHECK(lines == 23u && strncmp(a, "deck lab.ambush\n", 16) == 0 && strstr(a, "\nextra lab.twin-dragon\n") != NULL);
    CHECK(strstr(a, "problem") == NULL);
    /* a card with a wrong script: made by the compiler from fixtures/broken, see test_sample.py */
    n = read_file("broken.tfcards", catalog_bytes, sizeof catalog_bytes, 0);
    CHECK(solo_web_check_catalog(catalog_bytes, n, a, sizeof a) == SOLO_WEB_OK);
    CHECK(strstr(a, "problem lab.wrong effect-wrong.lua:2:") != NULL && strstr(a, "deck lab.late\n") != NULL);
    CHECK(solo_web_run_deck(1u, catalog_bytes, n, 2u, "lab.wrong", a, sizeof a) == SOLO_WEB_BAD_DECK);
    CHECK(solo_web_run_deck(1u, catalog_bytes, n, 2u, "lab.late", a, sizeof a) == SOLO_WEB_OK); /* loads, then fails when it resolves */
    CHECK(field(a, "scripts_failed ") > 0u && strstr(a, "\nscript_error effect-late.lua:3:") != NULL);
    n = read_file("sample.tfcards", catalog_bytes, sizeof catalog_bytes, 0);
    char small[100];
    CHECK(solo_web_check_catalog(catalog_bytes, n, small, sizeof small) == SOLO_WEB_OUTPUT_FULL);
    CHECK(strlen(small) > 64u && small[strlen(small) - 1u] == '\n'); /* whole lines only */
    CHECK(solo_web_check_catalog(catalog_bytes, n, a, sizeof a) == SOLO_WEB_OK && strncmp(a, small, strlen(small)) == 0);
    CHECK(solo_web_check_catalog(catalog_bytes, 10u, a, sizeof a) == SOLO_WEB_BAD_CATALOG);
    CHECK(solo_web_check_catalog(NULL, n, a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_check_catalog(catalog_bytes, 0u, a, sizeof a) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_check_catalog(catalog_bytes, n, a, SOLO_WEB_MIN_LIST - 1u) == SOLO_WEB_INVALID_ARGUMENT);
    CHECK(solo_web_check_catalog(catalog_bytes, n, NULL, 4096u) == SOLO_WEB_INVALID_ARGUMENT);
    PASS("the_check_lists_every_card_with_its_state_and_the_line_of_a_mistake");
}

int main(void)
{
    test_a_chosen_deck_is_played_and_a_bad_line_is_named();
    test_the_check_lists_every_card_with_its_state();
    test_a_duel_reaches_a_result_with_clean_invariants();
    test_same_seed_same_bytes_other_seed_other_text();
    test_the_transcript_equals_the_golden_text();
    test_the_tag_transcript_equals_its_golden_text();
    test_tag_duels_rotate_partners_and_stay_clean();
    test_many_seeds_finish_cleanly();
    test_custom_cards_run_in_both_modes_and_bad_tables_are_reported();
    test_a_compiled_catalog_plays_with_real_effects_in_both_modes();
    test_a_bad_catalog_is_refused_without_a_crash();
    test_the_catalog_transcript_equals_its_golden_text();
    test_bad_arguments();
    return 0;
}
