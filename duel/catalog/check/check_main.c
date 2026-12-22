/* usage: check FILE.tfcards DUELS
 *
 * What an author wants to know before playing: whether every card loads, and whether the scripts also work in a duel. It plays random
 * duels with the cards of the catalog and prints what went wrong. Exit status 0 only when nothing did. Not part of the engine.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../duel_catalog.h"

#define DECK 40u
#define ACTIONS 1024u

static DuelSessionState duel;
static Action legal[ACTIONS];

static void *read_file(const char *path, size_t *length) {
    FILE *in = fopen(path, "rb");
    long size = 0;
    if (in == NULL) {
        return NULL;
    }
    void *data = NULL;
    if (fseek(in, 0, SEEK_END) == 0 && (size = ftell(in)) > 0 && fseek(in, 0, SEEK_SET) == 0) {
        data = malloc((size_t)size);
    }
    *length = data == NULL ? 0u : fread(data, 1u, (size_t)size, in);
    (void)fclose(in);
    return data;
}

static uint32_t next(uint32_t *seed, uint32_t n) {
    *seed = *seed * 1103515245u + 12345u;
    return (*seed >> 16) % n;
}

/* Every usable card, in turn, so that a small set also fills a deck. */
static uint32_t collect(const Catalog *catalog, int fusion, uint32_t *out, uint32_t max) {
    const CardCatalog *board = catalog_for_board(catalog);
    uint32_t n = 0u;
    for (uint32_t d = 1u; d <= catalog_count(catalog) && n < max; d++) {
        CardFacts facts;
        if (board->facts(board->data, (DefinitionId){d}, &facts) == 0 && (facts.recipe.kind == CARD_RECIPE_FUSION) == fusion) {
            out[n++] = d;
        }
    }
    return n;
}

static uint32_t count_failed_scripts(void) {
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < duel.core.journal.committed; i++) {
        const JournalEvent *e = &duel.core.journal.events[i];
        n += e->kind == JOURNAL_KIND_RESOLVED && e->value[1] == JOURNAL_LINK_SCRIPT_FAILED ? 1u : 0u;
    }
    return n;
}

/* One random duel. Returns the number of problems. */
static uint32_t play(const Catalog *catalog, uint32_t round, const uint32_t *cards, uint32_t card_count, const uint32_t *extra,
                     uint32_t extra_count) {
    uint32_t deck[2][DECK];
    uint32_t seed = round * 7919u + 17u;
    BoardSetup setup;
    memset(&setup, 0, sizeof setup);
    setup.seat_count = 2u;
    setup.life_points = 8000;
    setup.opening_hand = 5u;
    setup.max_turns = 100u;
    setup.seed = round + 1u;
    for (uint32_t seat = 0u; seat < 2u; seat++) {
        for (uint32_t i = 0u; i < DECK; i++) {
            deck[seat][i] = cards[next(&seed, card_count)];
        }
        setup.deck[seat] = (BoardDeck){deck[seat], DECK};
        setup.extra[seat] = (BoardDeck){extra, extra_count > 15u ? 15u : extra_count};
    }
    BoardStatus status = board_start(&duel, &setup, catalog_for_board(catalog));
    if (status == BOARD_OK) {
        status = board_advance(&duel);
    }
    while (status == BOARD_WAITING) {
        uint32_t n = 0u;
        board_list_actions(&duel, legal, ACTIONS, &n);
        if (n == 0u) {
            break;
        }
        Action a = legal[next(&seed, n > ACTIONS ? ACTIONS : n)];
        SubmittedDecision who = {duel.core.pending.id, duel.core.pending.revision, duel.core.pending.actor};
        status = board_submit(&duel, &who, &a);
        status = status == BOARD_OK ? board_advance(&duel) : status;
    }
    uint32_t failed = count_failed_scripts();
    if (failed > 0u) {
        printf("duel %u: %u effects failed, the last: %s\n", round + 1u, failed, catalog_last_script_error(catalog));
    }
    if (status != BOARD_FINISHED && status != BOARD_LIMIT) { /* a duel may outgrow its journal; that is no fault of a card */
        printf("duel %u: the engine stopped with status %d\n", round + 1u, (int)status);
        failed++;
    } else if (failed == 0u && catalog_last_script_error(catalog)[0] != '\0') {
        printf("duel %u: a condition or a continuous effect failed: %s\n", round + 1u, catalog_last_script_error(catalog));
        failed++;
    }
    return failed;
}

int main(int argc, char **argv) {
    size_t length = 0u;
    if (argc != 3) {
        fprintf(stderr, "usage: check FILE.tfcards DUELS\n");
        return 2;
    }
    void *data = read_file(argv[1], &length);
    Catalog *catalog = NULL;
    CatalogStatus opened = catalog_open(data, length, &catalog);
    free(data);
    if (opened != CATALOG_OK) {
        printf("the catalog cannot be read (status %d)\n", (int)opened);
        return 1;
    }
    uint32_t problems = 0u;
    for (uint32_t d = 1u; d <= catalog_count(catalog); d++) {
        CatalogCard card;
        if (catalog_card(catalog, d, &card) && card.problem != NULL) {
            printf("%s: %s\n", card.id, card.problem);
            problems++;
        }
    }
    uint32_t n = catalog_count(catalog);
    uint32_t *cards = (uint32_t *)calloc(n, sizeof *cards);
    uint32_t *extra = (uint32_t *)calloc(n, sizeof *extra);
    uint32_t played = 0u;
    if (cards != NULL && extra != NULL) {
        uint32_t main_count = collect(catalog, 0, cards, n);
        uint32_t extra_count = collect(catalog, 1, extra, n);
        uint32_t duels = (uint32_t)strtoul(argv[2], NULL, 10);
        for (; main_count > 0u && played < duels && played < 100000u; played++) {
            problems += play(catalog, played, cards, main_count, extra, extra_count);
        }
    }
    printf("%u cards, %u duels played, %u problems\n", n, played, problems);
    free(cards);
    free(extra);
    catalog_close(catalog);
    return problems == 0u ? 0 : 1;
}
