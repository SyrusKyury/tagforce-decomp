/* Cards added by the player (platform/pc/cards.c). Only for the port: the game's sources include it outside of mwcc. */
#ifndef HOST_CARDS_H
#define HOST_CARDS_H

#define HOST_CARDS_MAX 120        /* 2600 records in the save (SysSave.inv) minus the 2480 of the game */
#define HOST_CARDS_TILE_PAGE 100  /* page of the small pictures; the game's atlas has 7 */
#define HOST_CARDS_OWNED 3        /* copies the player always has */
#define HOST_CARDS_LIST 2600      /* entries for a list that can hold every card */

struct CardDb;

/* After the game's tables are bound: extends them when a card file is there. */
void host_cards_install(struct CardDb *db);

/* 0..HOST_CARDS_MAX-1 for a card of the player, -1 for every other number. */
int host_card_slot(int id);

/* Name (0) or text (1) of a table row, 0 when the row is the game's. */
unsigned short *host_card_text(int row, int desc);

/* Illustration: a GIM like the slots of cardh (0) or a raw 64x64 DXT1 like those of cardm (1); 0 when the card is the game's. */
void *host_card_picture(int id, int medium);

/* Position in the atlas of small pictures as the lists store it (page * 391 + tile), -1 when the card is the game's. */
int host_card_tile(int id);

/* The GIM with the small pictures when `page` is HOST_CARDS_TILE_PAGE, else 0. */
void *host_card_atlas(int page);

/* The card whose effect a card of the player uses (patch file original-effect.txt), as the number the duel's effect tables are
   sorted by; the same number when the card is the game's or has no donor. Only duel_card_desc (libduel_eng) asks. */
int host_card_effect_donor(int id);

#endif
