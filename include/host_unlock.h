/* Three copies of every card, with all its skins, of the disc and of the player, for the one who asks for it on the page (platform/web/web_host.c). In the inventory of the game that is loaded: the save has it
   when the player saves. Only for the port. */
#ifndef HOST_UNLOCK_H
#define HOST_UNLOCK_H

int inv_get_count(unsigned short id);                   /* src/BOOT/inv.c */
void inv_set_count(unsigned short id, int n);
void inv_set_state2(unsigned short id);
int inv_get_state(unsigned short id);
int card_index_from_id2(int id);

#include "host_skins.h"

#define HOST_UNLOCK_COPIES 3
#define HOST_UNLOCK_FIRST 4007          /* the numbers of the disc, as in newgame_init_inventory */
#define HOST_UNLOCK_END 0x1B2E

static int host_unlock_card(int id)     /* 1 when the player had fewer, or not all its skins */
{
    int had = inv_get_count(id), k, skins = 0;

    if (card_index_from_id2(id) == 0)
        return 0;
    for (k = 1; k < HOST_SKINS; k++)
        skins |= host_skin_find(id, k);
    if (had >= HOST_UNLOCK_COPIES)
        return skins;
    inv_set_count(id, HOST_UNLOCK_COPIES);
    if (inv_get_count(id) == had)       /* a Token: it is in no inventory */
        return 0;
    inv_set_state2(id);
    return 1;
}

/* mine(k): the number of card k of the player, 0 where there is none. */
static int host_unlock(int (*mine)(int k), int most)
{
    int id, k, n = 0;

    for (id = HOST_UNLOCK_FIRST; id < HOST_UNLOCK_END; id++)
        n += host_unlock_card(id);
    for (k = 0; k < most; k++)
        if ((id = mine(k)) != 0)
            n += host_unlock_card(id);
    return n;
}

#endif
