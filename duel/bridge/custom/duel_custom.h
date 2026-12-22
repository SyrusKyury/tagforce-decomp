/* A duel played with cards taken from a content root: their numbers, not their effects.
 *
 * A card table is plain text, one monster per line: `atk def level` (decimal), blank lines and lines starting with # ignored. It is
 * what duel/bridge/custom/export_table.py writes from the cards a content scan accepted. Definition d (1..count) of the duel is line d.
 * Every card is a monster with those numbers and NO effect: the scripts of a card are not run here (the effect layer is not wired
 * into the board driver), and a level above 4 needs a tribute that the driver never offers, so such a card stays in the hand. The
 * duel itself is the synthetic subset of ../local (unknown U-W12K-1); nothing is compared with the original game.
 * Each seat's deck holds LOCAL_DECK_SIZE cards: card i of the table, cycling.
 *
 * Determinism: the same table, seed and mode give the same result bytes. Threading: one duel; not thread safe. No allocation.
 * CustomDuel is large: keep it in static or heap memory.
 */
#ifndef DUEL_CUSTOM_H
#define DUEL_CUSTOM_H

#include <stdint.h>

#include "../local/duel_local.h"

#define CUSTOM_MAX_CARDS 64u
#define CUSTOM_MAX_STAT 1000000
#define CUSTOM_MAX_LEVEL 12u

typedef struct CustomCard {
    int32_t atk;
    int32_t def;
    uint32_t level;
} CustomCard;

typedef struct CustomTable {
    uint32_t count;
    CustomCard card[CUSTOM_MAX_CARDS];
} CustomTable;

typedef struct CustomDuel {
    CardCatalog catalog;
    uint32_t deck[LOCAL_DECK_SIZE];
    LocalDuel local;
} CustomDuel;

typedef enum CustomStatus {
    CUSTOM_OK = 0,
    CUSTOM_INVALID_ARGUMENT, /* a null argument, an empty table or a seat count other than 2 or 4 */
    CUSTOM_BAD_TEXT,         /* the table text is malformed: `*error_line` names the first bad line (from 1) */
    CUSTOM_DUEL_FAILED       /* the duel stopped on an engine error */
} CustomStatus;

/* Parses the text. On CUSTOM_BAD_TEXT the table is left empty. `error_line` may be NULL. */
CustomStatus custom_table_parse(const char *text, CustomTable *table, uint32_t *error_line);

/* 64-bit FNV-1a over the numbers of the table: the identity of the catalog it makes. */
uint64_t custom_table_identity(const CustomTable *table);

/* Plays a duel with two seats (seats 2) or four (seats 4, Tag) from the table. */
CustomStatus custom_play(CustomDuel *duel, const CustomTable *table, uint64_t seed, uint8_t seats, LocalResult *result);

#endif
