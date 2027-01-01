/* The player's own lists of forbidden and limited cards (platform/pc/banlists.c). Only for the port. */
#ifndef HOST_BANLISTS_H
#define HOST_BANLISTS_H

#define HOST_BANLISTS_MAX 64
#define HOST_BANLIST_START 1                   /* the list of a new game (card_limit_table) */
#define HOST_BANLIST_SECOND 2                  /* the other one of the game (ll_default_limits) */

/* The words of SysSave.player_name, which has the name of the list in use, that no name reaches: the default taken last, a mark, the list in use. */
#define HOST_BANLIST_WORDS 58

int host_banlist_apply(unsigned int key);      /* the limits of the cards are those of this list; 0 and nothing changed when it is not there */
void host_banlist_none(void);                  /* the game put in a list of its own (one from the Memory Stick) */
void host_banlist_new_game(void);              /* after newgame_init_inventory: the list chosen as the default */
void host_banlist_loaded(void);                /* after a save was read: the default when it is another one than last time, else the list in use as it is now */
int host_banlist_count(void);                  /* the player's lists, without those in the place of one of the game */
unsigned int host_banlist_key(int i);
unsigned short *host_banlist_name(unsigned int key);      /* UTF-16; 0: not there, or the game has its own name for it */

#endif
