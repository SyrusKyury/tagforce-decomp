/* The skins of a card: how it looks in a rarity. Found in a pack with that rarity, kept in the record of the card in the save (six bits for those the player has, a byte for
   the one the card wears: src/BOOT/inv.c), chosen on the page of a card (src/BOOT/cardinfo.c). Only for the port. */
#ifndef HOST_SKINS_H
#define HOST_SKINS_H

/* In the order of the packs of the player (platform/pc/packs.c). 0 is the card as it is. */
enum { HOST_SKIN_NONE, HOST_SKIN_RARE, HOST_SKIN_SUPER, HOST_SKIN_ULTRA, HOST_SKIN_ULTIMATE, HOST_SKIN_SECRET, HOST_SKIN_GHOST, HOST_SKINS };

int host_skin_has(unsigned short id, int skin);            /* 1 for HOST_SKIN_NONE; always 0 for a Token */
int host_skin_find(unsigned short id, int skin);           /* the player has it from now on; 1 when it is new. The card does not put it on by itself */
int host_skin_worn(unsigned short id);
void host_skin_wear(unsigned short id, int skin);          /* only one that the player has */
int host_skin_next(unsigned short id, int skin, int step); /* the one after (1) or before (-1) it, of those the player has */

extern int host_skins_fixed;        /* src/BOOT/cardinfo.c: 1 before cardinfo_open, for that one page: the rarity cannot be changed there, as in a duel */

/* The rarity of a card in the numbers of the game (CardProp.prop6_hi: 1 Rare, 3 Super, 4 Ultra; 5 to 7 only for the cards of the player) and back. */
int host_skin_of_rarity(int raw);
int host_skin_rarity(int skin);                            /* as the shop of the game shows it: what is above Ultra counts as Ultra */
#endif
