/* Booster packs made by the player (platform/pc/packs.c), sold in the shop beside those of the game. Only for the port. */
#ifndef HOST_PACKS_H
#define HOST_PACKS_H

#define HOST_PACKS_MAX 48          /* one more page of the shelf */
#define HOST_PACK_CARDS_MAX 10     /* in one pack */
#define HOST_PACK_LIST_MAX 1000    /* different cards of a pack */
#define HOST_PACK_NAME_MAX 40
#define HOST_PACK_MESSAGE_MAX 120

/* How many packs can be sold now. Reads the file at the first call and checks every pack against the cards that are there: call it when
   the shop opens, after the game has its cards. The numbers 0.. of the functions below hold until the next call. */
int host_packs(void);
/* The number of the pack that the player has put in the place of the game's one kind (0 to 47), for the functions below; -1: that one is as the game has it. */
int host_pack_instead(int kind);

/* Outside of the range: 0. The texts are UTF-16 and stay where they are. */
unsigned short *host_pack_name(int i);
unsigned short *host_pack_message(int i);
int host_pack_price(int i);
int host_pack_size(int i);         /* cards in one pack */
int host_pack_look(int i);         /* 0..47: the pack of the game that it looks like */

/* A picture of the player's own, as GIM: front of the box, its side, the pack, the icon of the shelf (20x40 in its corner). 0: as host_pack_look says. */
enum { HOST_PACK_BOX, HOST_PACK_SIDE, HOST_PACK_FRONT, HOST_PACK_ICON, HOST_PACK_PICTURES };
void *host_pack_picture(int i, int which);

/* Percent of the cards of the pack for which has() is above 0. A card that is there in two rarities counts twice, skin: the rarity (include/host_skins.h). */
int host_pack_complete(int i, int (*has)(unsigned short id, int skin));

/* Opens one: host_pack_size(i) different cards in out, the best one last. The best one has a rarity by the odds of the pack, the others are
   Common as long as there are any. Uses at most two numbers of rnd() for a card and always ends. Returns how many cards. skins: the rarity of each,
   include/host_skins.h. */
int host_pack_open(int i, unsigned short *out, unsigned char *skins, unsigned int (*rnd)(void));

#endif
