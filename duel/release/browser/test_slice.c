#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "slice.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define SEED 20260101ull

static char a[16384], b[16384];

static void test_the_scenario_completes_in_order(void)
{
    CHECK(slice_run(SEED, a, sizeof a) == SLICE_OK);
    const char *keys[] = {"sandbox ready", "registered welcome family=1 event=1 scope=1", "normal summons card 4",
                          "trigger fired: life points 8300 / 8000", "own monsters 2, opponent hand count 1, opponent hand named 0",
                          "duplicate answered with the same receipt", "bounded advance finished", "state_hash "};
    const char *at = a;
    for (size_t i = 0u; i < sizeof keys / sizeof keys[0]; i++) {
        const char *p = strstr(at, keys[i]);
        CHECK(p != NULL);
        at = p;
    }
    CHECK(strstr(a, "FAILED") == NULL);
    PASS("the_scenario_runs_every_step_in_order_and_reports_the_expected_facts");
}

static void test_the_transcript_matches_the_recorded_golden_text(void)
{
    static char golden[16384];
    FILE *f = fopen("expected_output.txt", "rb");
    if (f == NULL) {
        f = fopen("duel/release/browser/expected_output.txt", "rb");
    }
    if (f == NULL) {
        const char *here = __FILE__;
        char path[1024];
        const char *slash = strrchr(here, '/');
        const char *back = strrchr(here, '\\');      /* __FILE__ has backslashes when the host compiler is given a Windows path */
        if (back != NULL && (slash == NULL || back > slash)) {
            slash = back;
        }
        size_t n = slash == NULL ? 0u : (size_t)(slash - here) + 1u;
        if (n + 20u < sizeof path) {
            memcpy(path, here, n);
            strcpy(path + n, "expected_output.txt");
            f = fopen(path, "rb");
        }
    }
    CHECK(f != NULL);
    size_t got = fread(golden, 1u, sizeof golden - 1u, f);
    fclose(f);
    golden[got] = '\0';
    {   /* a checkout with CRLF conversion (Windows autocrlf) must not change the golden text */
        size_t w = 0u;
        for (size_t r = 0u; r < got; r++) {
            if (golden[r] != '\r') {
                golden[w++] = golden[r];
            }
        }
        golden[w] = '\0';
    }
    CHECK(slice_run(SEED, a, sizeof a) == SLICE_OK);
    CHECK(strcmp(a, golden) == 0);
    PASS("the_transcript_equals_the_golden_text_recorded_for_the_wasm_comparison");
}

static void test_same_seed_same_bytes_other_seed_other_hash(void)
{
    CHECK(slice_run(SEED, a, sizeof a) == SLICE_OK && slice_run(SEED, b, sizeof b) == SLICE_OK && strcmp(a, b) == 0);
    CHECK(slice_run(SEED + 1u, b, sizeof b) == SLICE_OK && strcmp(a, b) != 0);
    const char *ha = strstr(a, "state_hash ");
    const char *hb = strstr(b, "state_hash ");
    CHECK(ha != NULL && hb != NULL && strcmp(ha, hb) != 0);
    memset(b, 0xAA, sizeof b);
    CHECK(slice_run(SEED, b, sizeof b) == SLICE_OK && strcmp(a, b) == 0);        /* no state left from earlier runs */
    PASS("the_same_seed_gives_the_same_transcript_and_another_seed_another_hash");
}

static void test_bad_arguments(void)
{
    CHECK(slice_run(SEED, NULL, 4096u) == SLICE_INVALID_ARGUMENT);
    CHECK(slice_run(SEED, a, SLICE_MIN_OUTPUT - 1u) == SLICE_INVALID_ARGUMENT);
    PASS("a_missing_or_small_buffer_is_refused");
}

int main(void)
{
    test_the_scenario_completes_in_order();
    test_the_transcript_matches_the_recorded_golden_text();
    test_same_seed_same_bytes_other_seed_other_hash();
    test_bad_arguments();
    return 0;
}
