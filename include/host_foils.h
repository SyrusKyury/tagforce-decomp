/* How the skins of a card look in the game (include/host_skins.h): what is drawn over its picture. platform/pc/foils.c makes the textures from the picture and the vertices of every
   frame, src/BOOT/cardlist.c and src/BOOT/cip.c give them to the GE. Only for the port. */
#ifndef HOST_FOILS_H
#define HOST_FOILS_H

extern volatile int host_foils;    /* an option of the page: 0 shows every card without them */
extern int host_foil_as;           /* the skin of the card that is drawn now, for the one who knows better than the save (a pack, a card of the opponent); -1: the one it wears */
extern int (*host_foil_asks)(int id); /* who is asked before the save while host_foil_as is -1, a duel; 0: nobody. It may answer -1 */

typedef struct HostFoilVert {      /* a vertex of the GE, type HOST_FOIL_VTYPE */
    short u, v;
    unsigned int color;            /* ABGR */
    short x, y, z, pad;
} HostFoilVert;
#define HOST_FOIL_VTYPE 0x80011E   /* texture and position of 16 bits, color 8888, on the screen */

enum { HOST_FOIL_OVER, HOST_FOIL_ADD, HOST_FOIL_DODGE };     /* source over target; added by its alpha; target x (1 + source) */
typedef struct HostFoilPass {      /* triangles */
    const unsigned int *tex;       /* 128x64 of 8888, 0: only the colors */
    int blend, n;
    const HostFoilVert *v;
} HostFoilPass;
#define HOST_FOIL_PASSES 6

/* What goes over the big picture (a GIM of the archive, 128x64 DXT1) of card id, with the illustration at x, y on the screen: of passes the first n. 0: nothing.
   name: over the name too, where it is on a whole card. */
int host_foil_big(int id, int skin, const void *gim, unsigned int frame, int x, int y, int name, HostFoilPass *passes);
/* In place of a medium picture (64x64 DXT1): 64x64 of 8888. 0: the picture as it is. */
const unsigned int *host_foil_medium(int id, int skin, const void *dxt, unsigned int frame);
/* A light that runs over a small picture of w x h: the triangles of HOST_FOIL_DODGE without a texture. */
int host_foil_small(int skin, unsigned int frame, int x, int y, int w, int h, const HostFoilVert **v);

int host_duel_skin(int id, int uid); /* in a duel: -1 for a card of this player, for one of the opponent that of its rarity. uid 0: not known, one of this player counts first */

void *host_foil_tile(void *list, int x, int y, int id, unsigned int color);     /* src/BOOT/cardlist.c: over a picture of 22x30 in a list */

int host_foil_skin(int id);        /* what is to be drawn: host_foil_as or the one that is worn, 0 while the option is off */
#endif
