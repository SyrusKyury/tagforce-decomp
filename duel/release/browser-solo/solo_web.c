#include "solo_web.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "duel_solo.h"
#include "duel_tag.h"
#include "duel_custom.h"
#include "duel_catalog.h"

static CustomTable g_table;
static CustomDuel g_custom;
static SoloDuel g_duel; /* large: kept out of the stack; a TagDuel is the same type */

static void format_result(const char *kind, unsigned long long seed, const LocalResult *r, char *out, size_t capacity)
{
    (void)snprintf(out, capacity,
                   "%s duel seed %llu\n"
                   "winner %u\n"
                   "reason %u\n"
                   "turns %u\n"
                   "decisions %u\n"
                   "events %u\n"
                   "life_points %d %d\n"
                   "journal_digest %08x\n"
                   "legal_digest %08x\n"
                   "rng_cursor %u\n"
                   "rotations %u\n"
                   "partner_attacks %u\n"
                   "hidden_info_violations %u\n"
                   "role_errors %u\n",
                   kind, seed, (unsigned)r->winner, (unsigned)r->reason, (unsigned)r->turns, (unsigned)r->decisions,
                   (unsigned)r->events, (int)r->lp[0], (int)r->lp[1], (unsigned)r->digest, (unsigned)r->legal_digest,
                   (unsigned)r->rng_cursor, (unsigned)r->rotations, (unsigned)r->partner_attacks,
                   (unsigned)r->foreign_hand_choices, (unsigned)r->role_errors);
}


SoloWebStatus solo_web_run(unsigned long long seed, char *out, size_t capacity)
{
    if (out == NULL || capacity < SOLO_WEB_MIN_OUTPUT) {
        return SOLO_WEB_INVALID_ARGUMENT;
    }
    SoloConfig config;
    memset(&config, 0, sizeof config);
    config.seed = seed;
    config.ai_seed[0] = seed * 3u + 1u;
    config.ai_seed[1] = seed * 5u + 7u;
    config.max_turns = 60u;
    SoloResult r;
    memset(&r, 0, sizeof r);
    LocalStatus st = solo_play(&g_duel, &config, &r);
    if (st != LOCAL_OK) {
        (void)snprintf(out, capacity, "FAILED solo duel: status %d\n", (int)st);
        return SOLO_WEB_DUEL_FAILED;
    }
    format_result("solo", seed, &r, out, capacity);
    return SOLO_WEB_OK;
}

SoloWebStatus solo_web_run_tag(unsigned long long seed, char *out, size_t capacity)
{
    if (out == NULL || capacity < SOLO_WEB_MIN_OUTPUT) {
        return SOLO_WEB_INVALID_ARGUMENT;
    }
    TagConfig config;
    memset(&config, 0, sizeof config);
    config.seed = seed;
    for (uint32_t p = 0u; p < TAG_PLAYERS; p++) {
        config.ai_seed[p] = seed * 7u + p * 13u + 1u;
    }
    config.max_turns = 80u;
    TagResult r;
    memset(&r, 0, sizeof r);
    LocalStatus st = tag_play(&g_duel, &config, &r);
    if (st != LOCAL_OK) {
        (void)snprintf(out, capacity, "FAILED tag duel: status %d\n", (int)st);
        return SOLO_WEB_DUEL_FAILED;
    }
    format_result("tag", seed, &r, out, capacity);
    return SOLO_WEB_OK;
}

SoloWebStatus solo_web_run_custom(unsigned long long seed, const char *table_text, unsigned seats, char *out, size_t capacity)
{
    if (out == NULL || capacity < SOLO_WEB_MIN_OUTPUT || table_text == NULL || (seats != 2u && seats != 4u)) {
        return SOLO_WEB_INVALID_ARGUMENT;
    }
    uint32_t line = 0u;
    if (custom_table_parse(table_text, &g_table, &line) != CUSTOM_OK) {
        (void)snprintf(out, capacity, "FAILED card table: line %u\n", (unsigned)line);
        return SOLO_WEB_BAD_TABLE;
    }
    LocalResult r;
    memset(&r, 0, sizeof r);
    if (custom_play(&g_custom, &g_table, seed, (uint8_t)seats, &r) != CUSTOM_OK) {
        (void)snprintf(out, capacity, "FAILED custom duel\n");
        return SOLO_WEB_DUEL_FAILED;
    }
    format_result("custom", seed, &r, out, capacity);
    size_t used = strlen(out);
    if (used + 64u < capacity) {
        (void)snprintf(out + used, capacity - used, "cards %u\nseats %u\ncatalog %016llx\n", (unsigned)g_table.count, seats,
                       (unsigned long long)custom_table_identity(&g_table));
    }
    return SOLO_WEB_OK;
}

/* Opens the file for one call; on failure writes the reason and returns NULL. */
static Catalog *open_catalog(const void *data, size_t length, char *out, size_t capacity)
{
    Catalog *catalog = NULL;
    CatalogStatus opened = catalog_open(data, length, &catalog);
    if (opened != CATALOG_OK) {
        (void)snprintf(out, capacity, "FAILED catalog: status %d\n", (int)opened);
        return NULL;
    }
    return catalog;
}

/* A card that can be in a main deck: its scripts load and it is no fusion monster. */
static int deck_card(const Catalog *catalog, uint32_t definition)
{
    CardFacts facts;
    const CardCatalog *board = catalog_for_board(catalog);
    return board->facts(board->data, (DefinitionId){definition}, &facts) == 0 && facts.recipe.kind != CARD_RECIPE_FUSION;
}

/* One duel in which every seat plays `cards` in turn until the deck is full. */
static SoloWebStatus play_catalog(const Catalog *catalog, unsigned long long seed, const uint32_t *cards, uint32_t count, unsigned seats,
                                  char *out, size_t capacity)
{
    uint32_t deck[LOCAL_DECK_SIZE];
    for (uint32_t i = 0u; i < LOCAL_DECK_SIZE; i++) {
        deck[i] = cards[i % count];
    }
    LocalConfig config;
    memset(&config, 0, sizeof config);
    config.seat_count = (uint8_t)seats;
    config.seed = seed;
    for (uint32_t s = 0u; s < TEAMS_MAX_PLAYERS; s++) {
        config.ai_seed[s] = seed * 7u + s * 13u + 1u;
    }
    config.max_turns = 80u;
    config.catalog = catalog_for_board(catalog);
    config.deck = deck;
    LocalResult r;
    memset(&r, 0, sizeof r);
    LocalStatus st = local_play(&g_duel, &config, &r);
    uint32_t failed_scripts = 0u;
    for (uint32_t i = 0u; i < g_duel.session.core.journal.committed; i++) {
        const JournalEvent *e = &g_duel.session.core.journal.events[i];
        failed_scripts += e->kind == JOURNAL_KIND_RESOLVED && e->value[1] == JOURNAL_LINK_SCRIPT_FAILED ? 1u : 0u;
    }
    if (st != LOCAL_OK) {
        (void)snprintf(out, capacity, "FAILED catalog duel: status %d\n", (int)st);
        return SOLO_WEB_DUEL_FAILED;
    }
    format_result("catalog", seed, &r, out, capacity);
    size_t used = strlen(out);
    if (used + 96u < capacity) {
        (void)snprintf(out + used, capacity - used, "usable_cards %u\nseats %u\nscripts_failed %u\ncatalog %016llx\n", (unsigned)count,
                       seats, (unsigned)failed_scripts, (unsigned long long)catalog_identity(catalog));
    }
    const char *error = catalog_last_script_error(catalog);
    used = strlen(out);
    if (error[0] != '\0' && used + 16u < capacity) {
        (void)snprintf(out + used, capacity - used, "script_error %s\n", error);
    }
    return SOLO_WEB_OK;
}

SoloWebStatus solo_web_run_catalog(unsigned long long seed, const void *data, size_t length, unsigned seats, char *out, size_t capacity)
{
    if (out == NULL || capacity < SOLO_WEB_MIN_OUTPUT || data == NULL || length == 0u || (seats != 2u && seats != 4u)) {
        return SOLO_WEB_INVALID_ARGUMENT;
    }
    Catalog *catalog = open_catalog(data, length, out, capacity);
    if (catalog == NULL) {
        return SOLO_WEB_BAD_CATALOG;
    }
    uint32_t usable[64];
    uint32_t count = 0u;
    for (uint32_t d = 1u; d <= catalog_count(catalog) && count < 64u; d++) {
        if (deck_card(catalog, d)) {
            usable[count++] = d;
        }
    }
    SoloWebStatus status = SOLO_WEB_BAD_CATALOG;
    if (count == 0u) {
        (void)snprintf(out, capacity, "FAILED catalog: no usable card\n");
    } else {
        status = play_catalog(catalog, seed, usable, count, seats, out, capacity);
    }
    catalog_close(catalog);
    return status;
}

SoloWebStatus solo_web_run_deck(unsigned long long seed, const void *data, size_t length, unsigned seats, const char *deck_text, char *out,
                                size_t capacity)
{
    if (out == NULL || capacity < SOLO_WEB_MIN_OUTPUT || data == NULL || length == 0u || deck_text == NULL || (seats != 2u && seats != 4u)) {
        return SOLO_WEB_INVALID_ARGUMENT;
    }
    Catalog *catalog = open_catalog(data, length, out, capacity);
    if (catalog == NULL) {
        return SOLO_WEB_BAD_CATALOG;
    }
    uint32_t cards[LOCAL_DECK_SIZE];
    uint32_t count = 0u;
    uint32_t line = 0u;
    int good = 1;
    for (const char *p = deck_text; good && *p != '\0';) {
        size_t n = strcspn(p, "\n");
        char id[128];
        line++;
        good = n > 0u && n < sizeof id && count < LOCAL_DECK_SIZE;
        if (good) {
            memcpy(id, p, n);
            id[n] = '\0';
            uint32_t d = catalog_find(catalog, id);
            good = d != 0u && deck_card(catalog, d);
            cards[count++] = d;
        }
        p += n + (p[n] == '\n' ? 1u : 0u);
    }
    SoloWebStatus status = SOLO_WEB_BAD_DECK;
    if (!good || count == 0u) {
        (void)snprintf(out, capacity, "FAILED deck: line %u\n", (unsigned)line);
    } else {
        status = play_catalog(catalog, seed, cards, count, seats, out, capacity);
    }
    catalog_close(catalog);
    return status;
}

SoloWebStatus solo_web_check_catalog(const void *data, size_t length, char *out, size_t capacity)
{
    if (out == NULL || capacity < SOLO_WEB_MIN_LIST || data == NULL || length == 0u) {
        return SOLO_WEB_INVALID_ARGUMENT;
    }
    Catalog *catalog = open_catalog(data, length, out, capacity);
    if (catalog == NULL) {
        return SOLO_WEB_BAD_CATALOG;
    }
    size_t used = 0u;
    SoloWebStatus status = SOLO_WEB_OK;
    out[0] = '\0';
    for (uint32_t d = 1u; d <= catalog_count(catalog); d++) {
        CatalogCard card;
        (void)catalog_card(catalog, d, &card);
        const char *state = card.problem != NULL ? "problem" : deck_card(catalog, d) ? "deck" : "extra";
        int n = snprintf(out + used, capacity - used, "%s %s%s%s\n", state, card.id, card.problem != NULL ? " " : "",
                         card.problem != NULL ? card.problem : "");
        if (n < 0 || (size_t)n >= capacity - used) {
            out[used] = '\0'; /* only whole lines */
            status = SOLO_WEB_OUTPUT_FULL;
            break;
        }
        used += (size_t)n;
    }
    catalog_close(catalog);
    return status;
}
