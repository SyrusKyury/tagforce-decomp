#include "duel_custom.h"

#include <string.h>

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

/* Reads one decimal number (optional leading minus) at *p, then skips spaces. Returns 0 on failure. */
static int read_number(const char **p, int64_t *out)
{
    const char *s = *p;
    int negative = 0;
    if (*s == '-') {
        negative = 1;
        s++;
    }
    if (*s < '0' || *s > '9') {
        return 0;
    }
    int64_t v = 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10 + (*s - '0');
        if (v > (int64_t)CUSTOM_MAX_STAT * 100) {
            return 0; /* far beyond any limit: stop before overflow */
        }
        s++;
    }
    if (*s != '\0' && *s != '\n' && !is_space(*s)) {
        return 0;
    }
    while (is_space(*s)) {
        s++;
    }
    *out = negative ? -v : v;
    *p = s;
    return 1;
}

CustomStatus custom_table_parse(const char *text, CustomTable *table, uint32_t *error_line)
{
    if (table == NULL) {
        return CUSTOM_INVALID_ARGUMENT;
    }
    memset(table, 0, sizeof *table);
    if (error_line != NULL) {
        *error_line = 0u;
    }
    if (text == NULL) {
        return CUSTOM_INVALID_ARGUMENT;
    }
    uint32_t line = 0u;
    const char *p = text;
    while (*p != '\0') {
        line++;
        while (is_space(*p)) {
            p++;
        }
        if (*p == '\n') {
            p++;
            continue;
        }
        if (*p == '#' || *p == '\0') {
            while (*p != '\0' && *p != '\n') {
                p++;
            }
            if (*p == '\n') {
                p++;
            }
            continue;
        }
        int64_t atk;
        int64_t def;
        int64_t level;
        int ok = read_number(&p, &atk) && read_number(&p, &def) && read_number(&p, &level) && (*p == '\0' || *p == '\n');
        ok = ok && atk >= 0 && atk <= CUSTOM_MAX_STAT && def >= 0 && def <= CUSTOM_MAX_STAT && level >= 1 &&
             level <= (int64_t)CUSTOM_MAX_LEVEL && table->count < CUSTOM_MAX_CARDS;
        if (!ok) {
            memset(table, 0, sizeof *table);
            if (error_line != NULL) {
                *error_line = line;
            }
            return CUSTOM_BAD_TEXT;
        }
        table->card[table->count++] = (CustomCard){(int32_t)atk, (int32_t)def, (uint32_t)level};
        if (*p == '\n') {
            p++;
        }
    }
    if (table->count == 0u) {
        if (error_line != NULL) {
            *error_line = 1u;
        }
        return CUSTOM_BAD_TEXT;
    }
    return CUSTOM_OK;
}

uint64_t custom_table_identity(const CustomTable *table)
{
    uint64_t h = 1469598103934665603u;
    if (table == NULL) {
        return h;
    }
    uint32_t words[3];
    for (uint32_t i = 0u; i < table->count; i++) {
        words[0] = (uint32_t)table->card[i].atk;
        words[1] = (uint32_t)table->card[i].def;
        words[2] = table->card[i].level;
        for (uint32_t w = 0u; w < 3u; w++) {
            for (uint32_t b = 0u; b < 4u; b++) {
                h ^= (words[w] >> (8u * b)) & 0xFFu;
                h *= 1099511628211u;
            }
        }
    }
    return h ^ ((uint64_t)table->count << 56);
}

/* CardFactsFn: every definition of the table is a vanilla monster. */
static int custom_facts(const void *catalog, DefinitionId definition, CardFacts *out)
{
    const CustomTable *table = (const CustomTable *)catalog;
    memset(out, 0, sizeof *out);
    if (table == NULL || definition.value == 0u || definition.value > table->count) {
        return 1;
    }
    const CustomCard *c = &table->card[definition.value - 1u];
    out->is_monster = 1u;
    out->level = c->level;
    out->atk = c->atk;
    out->def = c->def;
    return 0;
}

CustomStatus custom_play(CustomDuel *duel, const CustomTable *table, uint64_t seed, uint8_t seats, LocalResult *result)
{
    if (duel == NULL || table == NULL || result == NULL || table->count == 0u || table->count > CUSTOM_MAX_CARDS ||
        (seats != 2u && seats != 4u)) {
        return CUSTOM_INVALID_ARGUMENT;
    }
    duel->catalog = (CardCatalog){custom_facts, table, custom_table_identity(table), {NULL, NULL, NULL}};
    for (uint32_t i = 0u; i < LOCAL_DECK_SIZE; i++) {
        duel->deck[i] = i % table->count + 1u;
    }
    LocalConfig config;
    memset(&config, 0, sizeof config);
    config.seat_count = seats;
    config.seed = seed;
    for (uint32_t s = 0u; s < TEAMS_MAX_PLAYERS; s++) {
        config.ai_seed[s] = seed * 7u + s * 13u + 1u;
    }
    config.max_turns = 80u;
    config.catalog = &duel->catalog;
    config.deck = duel->deck;
    return local_play(&duel->local, &config, result) == LOCAL_OK ? CUSTOM_OK : CUSTOM_DUEL_FAILED;
}
