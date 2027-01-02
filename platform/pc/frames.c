/* The frame of a large card in a color its author has chosen (include/host_cards.h, host_card_frame).

   The frames of the game are one picture with a palette for each kind of card (cil_0000*.gim, src/BOOT/cardlist.c). Here the palette of a Normal Monster is
   taken, and every color moves from that of its frame to the new one, by as much as it is colored: the gray edge stays gray, the box of the text stays pale.
   duel/release/browser-solo/card_face.js draws the same in the editor. */
#include "host_cards.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

/* gim.c */
void *gim_find_block(void *g, int id);
void *dl_clut_mode(void *list, int psm, int shift, int mask, int start);
void *dl_clut_load(void *list, int n, void *clut);

static const int NORMAL[3] = { 201, 156, 57 }, COLORS[HOST_FRAMES][3] = { { 182, 74, 52 }, { 52, 84, 190 }, { 226, 214, 62 } };
#define LINE 50
#define NORMAL_SPAN 144                /* its highest less its lowest */
static u32 palette[HOST_FRAMES][256] __attribute__((aligned(16)));

static u32 rd(const u8 *p, int n) { u32 v = 0; while (n--) v = v << 8 | p[n]; return v; }

static u32 wide(u32 c, int format)     /* to 8888, red in the lowest byte */
{
    if (format == 0)
        return (c & 31) * 255 / 31 | (c >> 5 & 63) * 255 / 63 << 8 | (c >> 11 & 31) * 255 / 31 << 16 | 0xFF000000u;
    if (format == 1)
        return (c & 31) * 255 / 31 | (c >> 5 & 31) * 255 / 31 << 8 | (c >> 10 & 31) * 255 / 31 << 16 | (c >> 15 ? 0xFF000000u : 0);
    if (format == 2)
        return (c & 15) * 17 | (c >> 4 & 15) * 17 << 8 | (c >> 8 & 15) * 17 << 16 | (c >> 12 & 15) * 17u << 24;
    return c;
}

static u32 moved(u32 c, const int *to)
{
    int v[3], i, low = 255, high = 0, part;
    u32 out = c & 0xFF000000u;

    for (i = 0; i < 3; i++) {
        v[i] = (int)(c >> 8 * i & 255);
        low = v[i] < low ? v[i] : low;
        high = v[i] > high ? v[i] : high;
    }
    if (v[0] - v[1] > LINE)            /* the red line around the text */
        return c;
    part = high - low;
    for (i = 0; i < 3; i++) {
        int x = v[i] + (to[i] - NORMAL[i]) * part / NORMAL_SPAN;

        out |= (u32)(x < 0 ? 0 : x > 255 ? 255 : x) << 8 * i;
    }
    return out;
}

void *host_frame_palette(void *list, void *gim, int frame)
{
    const u8 *p = gim_find_block(gim, 5), *image = gim_find_block(gim, 4), *from;
    int format, count, size, i;

    if (p == 0 || image == 0 || frame < 1 || frame > HOST_FRAMES)
        return list;
    format = (int)rd(p + 4, 2);
    count = rd(image + 4, 2) == 4 ? 16 : rd(image + 4, 2) == 5 ? 256 : 0;
    if (count == 0 || format > 3)
        return list;
    size = format == 3 ? 4 : 2;
    from = p + rd(p + rd(p + 0x18, 4), 4);                       /* the first: a Normal Monster */
    for (i = 0; i < count; i++)
        palette[frame - 1][i] = moved(wide(rd(from + i * size, size), format), COLORS[frame - 1]);
    return dl_clut_load(dl_clut_mode(list, 3, 0, 0xFF, 0), count / 8, palette[frame - 1]);
}
