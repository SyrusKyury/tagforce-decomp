#include "solo_web.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "duel_solo.h"
#include "duel_tag.h"
#include "duel_custom.h"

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
