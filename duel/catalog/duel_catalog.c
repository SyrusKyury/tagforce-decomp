#include "duel_catalog.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../core/execution/serialize/duel_serialize.h"
#include "../lua/effects/lua_effects.h"

#define VERSION 1u
#define HEADER_SIZE 20u
#define ARCHETYPES_MAX 32u
#define PROBLEM_MAX 240u

#define ABILITY_FUSION 2u
#define ABILITY_RITUAL 4u
#define FLAG_NO_ORDINARY 1u
#define FLAG_RESTRICTED 2u
#define FLAG_EXCLUSIVE 4u /* only a Fusion Monster has it */
#define FLAGS_ALL 7u
#define STAT_MAX 5100

typedef struct Entry {
    const char *id;
    const char *name;
    const char *description;
    int32_t atk;
    int32_t def;
    CardFacts facts;
    int usable;
    char problem[PROBLEM_MAX];
} Entry;

struct Catalog {
    char *data; /* own copy; every text in it is closed with a 0 (see take_text) */
    Entry *entry;
    uint32_t count;
    const char *archetype[ARCHETYPES_MAX];
    uint32_t archetypes;
    LuaCards *scripts;
    CardCatalog board;
};

/* A position in the file. `bad` is sticky. */
typedef struct Reader {
    char *data;
    size_t at;
    size_t end;
    int bad;
} Reader;

static uint32_t take_u32(Reader *in) {
    uint32_t v = 0u;
    if (in->bad || in->end - in->at < 4u) {
        in->bad = 1;
        return 0u;
    }
    for (uint32_t i = 0u; i < 4u; i++) {
        v |= (uint32_t)(uint8_t)in->data[in->at + i] << (8u * i);
    }
    in->at += 4u;
    return v;
}

static uint8_t take_u8(Reader *in, uint32_t max) {
    if (in->bad || in->at >= in->end || (uint8_t)in->data[in->at] > max) {
        in->bad = 1;
        return 0u;
    }
    return (uint8_t)in->data[in->at++];
}

/* A text is moved one byte to the front, over the last byte of its own length, so that a 0 fits behind it without another
 * allocation. A text with a 0 inside is refused: it would look shorter than it is. */
static const char *take_text(Reader *in, uint32_t max, size_t *length) {
    uint32_t n = take_u32(in);
    if (in->bad || n > max || in->end - in->at < n || memchr(in->data + in->at, 0, n) != NULL) {
        in->bad = 1;
        return "";
    }
    char *text = in->data + in->at - 1u;
    memmove(text, text + 1, n);
    text[n] = '\0';
    in->at += n;
    if (length != NULL) {
        *length = n;
    }
    return text;
}

static uint32_t name_definition(void *user, const char *id) {
    return catalog_find((const Catalog *)user, id);
}

static uint32_t name_archetype(void *user, const char *name) {
    const Catalog *catalog = (const Catalog *)user;
    for (uint32_t i = 0u; i < catalog->archetypes; i++) {
        if (strcmp(catalog->archetype[i], name) == 0) {
            return 1u << i;
        }
    }
    return 0u;
}

/* What is read of one card before its scripts run. */
typedef struct CardFile {
    LCardKind kind;
    LCardSubtype subtype;
    uint32_t files;
    LCardFile file[LCARD_FILES_MAX];
} CardFile;

static void take_values(Reader *in, Entry *e, CardFile *file) {
    CardFacts *f = &e->facts;
    file->kind = (LCardKind)take_u8(in, LCARD_TRAP);
    file->subtype = (LCardSubtype)take_u8(in, LCARD_COUNTER);
    f->race = take_u8(in, 20u);
    f->attribute = take_u8(in, 7u);
    f->level = take_u8(in, 12u);
    uint8_t abilities = take_u8(in, 7u);
    uint8_t flags = take_u8(in, FLAGS_ALL);
    (void)take_u8(in, 0u);
    e->atk = (int32_t)take_u32(in);
    e->def = (int32_t)take_u32(in);
    f->archetypes = take_u32(in);
    f->is_monster = file->kind == LCARD_MONSTER;
    f->no_ordinary = (flags & FLAG_NO_ORDINARY) != 0u;
    f->special_only = (flags & FLAG_RESTRICTED) != 0u;
    f->exclusive = (flags & FLAG_EXCLUSIVE) != 0u;
    f->atk = e->atk < 0 ? 0 : e->atk;
    f->def = e->def < 0 ? 0 : e->def;
    if ((abilities & (ABILITY_FUSION | ABILITY_RITUAL)) != 0u) {
        f->special_only = 1u;
        f->recipe.kind = (abilities & ABILITY_FUSION) != 0u ? CARD_RECIPE_FUSION : CARD_RECIPE_RITUAL;
    }
    in->bad |= (int)file->kind < (int)LCARD_MONSTER || e->atk < CATALOG_UNKNOWN_STAT || e->atk > STAT_MAX ||
               e->def < CATALOG_UNKNOWN_STAT || e->def > STAT_MAX || (f->is_monster && f->level == 0u) ||
               (f->exclusive && (abilities & ABILITY_FUSION) == 0u) ||
               (!f->is_monster && (abilities != 0u || flags != 0u));
}

static void take_card(Reader *in, Entry *e, CardFile *file) {
    memset(file, 0, sizeof *file);
    e->id = take_text(in, 96u, NULL);
    e->name = take_text(in, 1024u, NULL);
    e->description = take_text(in, 65536u, NULL);
    take_values(in, e, file);
    file->files = take_u32(in);
    if (file->files > LCARD_FILES_MAX) {
        in->bad = 1;
        return;
    }
    for (uint32_t i = 0u; i < file->files; i++) {
        file->file[i].name = take_text(in, LCARD_NAME_MAX * 2u, NULL);
        file->file[i].text = take_text(in, LCARD_FILE_MAX, &file->file[i].length);
    }
}

/* A "?" means that an effect decides the value: without one the card would silently have 0. An effect of the original game (`Effect.game`)
 * that holds and changes ATK or DEF counts: only that game carries it out. */
static int has(const char *text, size_t length, const char *word) {
    size_t n = strlen(word);
    for (size_t i = 0u; i + n <= length; i++) {
        if (memcmp(text + i, word, n) == 0) {
            return 1;
        }
    }
    return 0;
}

static int unknown_stat_explained(const Entry *e, const CardFile *file) {
    int atk = 0;
    for (uint32_t i = 0u; i < file->files; i++) {
        const char *text = file->file[i].text;
        size_t length = file->file[i].length;
        atk |= has(text, length, "Effect.game") && has(text, length, "\"always\"") && (has(text, length, "Action.atk") || has(text, length, "Action.def"));
    }
    for (uint32_t i = 0u; i < e->facts.aura_count; i++) {
        atk |= e->facts.aura[i].scope == EFFECT_AURA_SELF && e->facts.aura[i].scripted;
    }
    return (e->atk != CATALOG_UNKNOWN_STAT && e->def != CATALOG_UNKNOWN_STAT) || atk;
}

static void load_scripts(Catalog *catalog, uint32_t definition, const CardFile *file) {
    Entry *e = &catalog->entry[definition - 1u];
    e->usable = lcard_load(catalog->scripts, definition, file->kind, file->subtype, file->file, file->files, &e->facts, e->problem,
                           sizeof e->problem) == LCARD_OK;
    if (e->usable && !unknown_stat_explained(e, file)) {
        snprintf(e->problem, sizeof e->problem, "ATK or DEF is \"?\" and no effect on the card itself says how much it is");
        e->usable = 0;
    }
}

/* ---- what the board calls ---------------------------------------------------------------------------- */

static int facts_hook(const void *data, DefinitionId definition, CardFacts *out) {
    const Catalog *catalog = (const Catalog *)data;
    if (definition.value == 0u || definition.value > catalog->count || !catalog->entry[definition.value - 1u].usable) {
        return 1;
    }
    *out = catalog->entry[definition.value - 1u].facts;
    return 0;
}

static int condition_hook(const void *data, const DuelSessionState *s, const EffectCall *call) {
    return lcard_condition(((const Catalog *)data)->scripts, s, call);
}

static int resolve_hook(const void *data, const DuelSessionState *s, const EffectCall *call, EffectProposal *out) {
    return lcard_resolve(((const Catalog *)data)->scripts, s, call, out);
}

static int aura_hook(const void *data, const DuelSessionState *s, const EffectCall *call, int32_t *atk, int32_t *def) {
    return lcard_aura(((const Catalog *)data)->scripts, s, call, atk, def);
}

/* ---- opening ------------------------------------------------------------------------------------------ */

static CatalogStatus check_header(Reader *in, uint32_t *cards, uint32_t *archetypes) {
    if (in->end < HEADER_SIZE + SHA256_DIGEST_SIZE || memcmp(in->data, "TFCC", 4u) != 0) {
        return CATALOG_BAD_FORMAT;
    }
    in->at = 4u;
    uint32_t version = take_u32(in);
    *cards = take_u32(in);
    *archetypes = take_u32(in);
    uint32_t body = take_u32(in);
    if (version != VERSION) {
        return CATALOG_BAD_VERSION;
    }
    if (body != in->end - HEADER_SIZE - SHA256_DIGEST_SIZE || *cards == 0u || *cards > CATALOG_CARDS_MAX ||
        *archetypes > ARCHETYPES_MAX) {
        return CATALOG_BAD_FORMAT;
    }
    in->end -= SHA256_DIGEST_SIZE;
    return CATALOG_OK;
}

static int hash_matches(const Reader *in, uint64_t *identity) {
    uint8_t digest[SHA256_DIGEST_SIZE];
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, in->data, in->end);
    sha256_final(&sha, digest);
    *identity = 0u;
    for (uint32_t i = 0u; i < 8u; i++) {
        *identity |= (uint64_t)digest[i] << (8u * i);
    }
    return memcmp(digest, in->data + in->end, sizeof digest) == 0;
}

/* The ids must be in order and different: catalog_find searches by halves. */
static int read_cards(Catalog *catalog, Reader *in, CardFile *files) {
    for (uint32_t i = 0u; i < catalog->archetypes; i++) {
        catalog->archetype[i] = take_text(in, 64u, NULL);
    }
    for (uint32_t i = 0u; !in->bad && i < catalog->count; i++) {
        take_card(in, &catalog->entry[i], &files[i]);
        in->bad |= i > 0u && strcmp(catalog->entry[i - 1u].id, catalog->entry[i].id) >= 0;
    }
    return !in->bad && in->at == in->end;
}

static CatalogStatus build(Catalog *catalog, Reader *in) {
    CatalogStatus status = check_header(in, &catalog->count, &catalog->archetypes);
    if (status != CATALOG_OK) {
        return status;
    }
    if (!hash_matches(in, &catalog->board.identity)) {
        return CATALOG_BAD_HASH;
    }
    const LCardNames names = {catalog, name_definition, name_archetype};
    CardFile *files = (CardFile *)calloc(catalog->count, sizeof *files);
    catalog->entry = (Entry *)calloc(catalog->count, sizeof *catalog->entry);
    if (files == NULL || catalog->entry == NULL) {
        status = CATALOG_NO_MEMORY;
    } else if (!read_cards(catalog, in, files)) {
        status = CATALOG_BAD_FORMAT;
    } else if (lcard_open(catalog->count, &names, &catalog->scripts) != LCARD_OK) {
        status = CATALOG_NO_MEMORY;
    }
    for (uint32_t i = 0u; status == CATALOG_OK && i < catalog->count; i++) {
        load_scripts(catalog, i + 1u, &files[i]);
    }
    free(files);
    return status;
}

CatalogStatus catalog_open(const void *data, size_t length, Catalog **out) {
    if (out != NULL) {
        *out = NULL;
    }
    if (data == NULL || out == NULL || length == 0u || length > CATALOG_FILE_MAX) {
        return CATALOG_INVALID_ARGUMENT;
    }
    Catalog *catalog = (Catalog *)calloc(1u, sizeof *catalog);
    char *copy = (char *)malloc(length);
    if (catalog == NULL || copy == NULL) {
        free(catalog);
        free(copy);
        return CATALOG_NO_MEMORY;
    }
    memcpy(copy, data, length);
    catalog->data = copy;
    catalog->board.facts = facts_hook;
    catalog->board.data = catalog;
    catalog->board.hooks = (EffectHooks){condition_hook, resolve_hook, aura_hook};
    Reader in = {copy, 0u, length, 0};
    CatalogStatus status = build(catalog, &in);
    if (status != CATALOG_OK) {
        catalog_close(catalog);
        return status;
    }
    *out = catalog;
    return CATALOG_OK;
}

void catalog_close(Catalog *catalog) {
    if (catalog == NULL) {
        return;
    }
    lcard_close(catalog->scripts);
    free(catalog->entry);
    free(catalog->data);
    free(catalog);
}

uint32_t catalog_count(const Catalog *catalog) {
    return catalog == NULL ? 0u : catalog->count;
}

uint64_t catalog_identity(const Catalog *catalog) {
    return catalog == NULL ? 0u : catalog->board.identity;
}

uint32_t catalog_find(const Catalog *catalog, const char *id) {
    if (catalog == NULL || id == NULL) {
        return 0u;
    }
    uint32_t low = 0u;
    uint32_t high = catalog->count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2u;
        int order = strcmp(id, catalog->entry[middle].id);
        if (order == 0) {
            return middle + 1u;
        }
        if (order < 0) {
            high = middle;
        } else {
            low = middle + 1u;
        }
    }
    return 0u;
}

int catalog_card(const Catalog *catalog, uint32_t definition, CatalogCard *out) {
    if (catalog == NULL || out == NULL || definition == 0u || definition > catalog->count) {
        return 0;
    }
    const Entry *e = &catalog->entry[definition - 1u];
    *out = (CatalogCard){e->id, e->name, e->description, e->atk, e->def, e->usable ? NULL : e->problem};
    return 1;
}

const CardCatalog *catalog_for_board(const Catalog *catalog) {
    return catalog == NULL ? NULL : &catalog->board;
}

const char *catalog_last_script_error(const Catalog *catalog) {
    return catalog == NULL ? "" : lcard_last_error(catalog->scripts);
}
