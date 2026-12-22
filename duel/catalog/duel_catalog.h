/* The cards of the game at run time: reads the file written by duel/content/compile and gives the board its CardCatalog.
 *
 * catalog_open checks the size, the magic, the version, the hash and every length before it uses a byte, then builds the printed facts and runs the
 * scripts of every card (duel/lua/effects). A card whose scripts are refused stays in the catalog, visible but not usable: its
 * facts are refused, so a deck that contains it cannot start a duel, and catalog_problem says why. The other cards work.
 *
 * A definition number is 1..catalog_count in the order of ids. It is valid for this catalog only: decks and saves use ids and
 * catalog_identity, which is taken from the hash of the file. Changing one byte of one script changes the identity, and a
 * checkpoint of a duel restores only with the same one.
 *
 * Ownership: the catalog keeps its own copy of the file. The texts it returns and the CardCatalog live as long as it does.
 * Threading: one catalog belongs to one duel thread, because the scripts share its Lua state. Two duels need two catalogs.
 */
#ifndef DUEL_CATALOG_H
#define DUEL_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#include "../core/board/duel_board.h"

#define CATALOG_CARDS_MAX 20000u
#define CATALOG_FILE_MAX (256u * 1024u * 1024u)
#define CATALOG_UNKNOWN_STAT (-1) /* printed "?" */

typedef struct Catalog Catalog;

typedef enum CatalogStatus {
    CATALOG_OK = 0,
    CATALOG_INVALID_ARGUMENT,
    CATALOG_BAD_FORMAT, /* not this format, truncated, or a value out of range */
    CATALOG_BAD_VERSION,
    CATALOG_BAD_HASH,
    CATALOG_NO_MEMORY
} CatalogStatus;

typedef struct CatalogCard {
    const char *id;
    const char *name;
    const char *description;
    int32_t atk; /* printed; CATALOG_UNKNOWN_STAT for "?" */
    int32_t def;
    const char *problem; /* NULL when the card can be played */
} CatalogCard;

/* `*out` is set only on CATALOG_OK. */
CatalogStatus catalog_open(const void *data, size_t length, Catalog **out);
void catalog_close(Catalog *catalog);

uint32_t catalog_count(const Catalog *catalog);
uint64_t catalog_identity(const Catalog *catalog);

/* The definition number of an id, 0 when there is none. */
uint32_t catalog_find(const Catalog *catalog, const char *id);

/* 0 when the number is unknown. */
int catalog_card(const Catalog *catalog, uint32_t definition, CatalogCard *out);

/* What board_start and board_cp_restore need. */
const CardCatalog *catalog_for_board(const Catalog *catalog);

/* The message of the last script that failed during a duel; for the log. */
const char *catalog_last_script_error(const Catalog *catalog);

#endif
