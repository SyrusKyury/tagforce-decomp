/* What the port draws on the map of the island: an exclamation mark over each place where an event of the player waits (docs/events.md), and the faces of his characters under the place
   where each of them is now. A part of src/libfield/f_bmap.c. */
#ifndef HOST_MARK_FIELD_H
#define HOST_MARK_FIELD_H
#include "host_characters.h"

int host_event_bg(int n);              /* src/libstory/s_ev.c */
int host_people_bg(int n, int *item);
int ehf_frame_box(void *ehf, int frame, int base, int box[4]);

#define MARK_SIDE 32
#define MARK_SHOWN 24
static struct { unsigned char head[0x80]; unsigned int pixels[MARK_SIDE * MARK_SIDE]; } mark_picture __attribute__((aligned(16)));

static void mark_write(int at, unsigned int v, int n) { for (; n > 0; n--, at++, v >>= 8) mark_picture.head[at] = (unsigned char)v; }

static int mark_inside(int x, int y)
{
    static const unsigned char half[MARK_SHOWN] = { 0, 0, 3, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 0, 0, 3, 4, 4, 3, 0, 0 };       /* half its width, row by row */

    return y >= 0 && y < MARK_SHOWN && (x < 12 ? 11 - x : x - 12) < half[y];
}

/* A GIM with 8888 pixels, as that of the portrait in platform/pc/styles.c; the mark is 24 x 24 at its left top, as the icons of the game: red in a white rim. */
static void *mark_gim(void)
{
    unsigned int size = sizeof mark_picture;
    int x, y;

    if (mark_picture.head[0] != 0)
        return &mark_picture;
    memcpy(mark_picture.head, "MIG.00.1PSP", 11);
    mark_write(0x10, 2, 2); mark_write(0x14, size - 0x10, 4); mark_write(0x18, 0x10, 4); mark_write(0x1C, 0x10, 4);
    mark_write(0x20, 3, 2); mark_write(0x24, size - 0x20, 4); mark_write(0x28, 0x10, 4); mark_write(0x2C, 0x10, 4);
    mark_write(0x30, 4, 2); mark_write(0x34, size - 0x30, 4); mark_write(0x38, size - 0x30, 4); mark_write(0x3C, 0x10, 4);
    mark_write(0x40, 0x30, 2); mark_write(0x44, 3, 2); mark_write(0x48, MARK_SIDE, 2); mark_write(0x4A, MARK_SIDE, 2); mark_write(0x4C, 32, 2); mark_write(0x4E, 16, 2); mark_write(0x50, 1, 2); mark_write(0x52, 2, 2);
    mark_write(0x58, 0x30, 4); mark_write(0x5C, 0x40, 4); mark_write(0x60, sizeof mark_picture.pixels + 0x40, 4); mark_write(0x6A, 1, 2); mark_write(0x6C, 1, 2); mark_write(0x6E, 1, 2); mark_write(0x70, 0x40, 4);
    for (y = 0; y < MARK_SHOWN; y++)
        for (x = 0; x < MARK_SHOWN; x++)
            mark_picture.pixels[y * MARK_SIDE + x] = mark_inside(x, y) ? 0xFF2020E0
                : mark_inside(x - 1, y) || mark_inside(x + 1, y) || mark_inside(x, y - 1) || mark_inside(x, y + 1) ? 0xFFFFFFFF : 0;
    return &mark_picture;
}

static void *mark_draw(void *list, int x, int y)
{
    list = dl_ambient_color(list, 0xFFFFFFFF);
    list = gim_set_texture(list, mark_gim());
    return fld_draw_cell1(list, x, y, 0, 0, MARK_SHOWN, MARK_SHOWN);
}

/* The face of a character: the square of 40 x 40 of his small picture, side x side on the screen. */
static void *face_draw(void *list, void *portrait, int x, int y, int side)
{
    list = dl_ambient_color(list, 0xFFFFFFFF);
    list = gim_set_texture(list, portrait);
    return fld_draw_cell(list, x, y, HOST_FACE_X, HOST_FACE_Y, HOST_FACE_SIDE, HOST_FACE_SIDE, side, side);
}

#define FACES_MOST 5                   /* of one place */
static unsigned int fbm_waits, fbm_waits_sub;
static unsigned char fbm_faces[14][FACES_MOST], fbm_faces_sub[5][FACES_MOST];      /* their numbers, 0 ends */

static void face_add(unsigned char *row, int item)
{
    int i;

    for (i = 0; i < FACES_MOST; i++)
        if (row[i] == 0) {
            row[i] = (unsigned char)item;
            return;
        }
}

static void fbm_find_events(void)
{
    int n, bg, place, sub, item;

    fbm_waits = fbm_waits_sub = 0;
    memset(fbm_faces, 0, sizeof fbm_faces);
    memset(fbm_faces_sub, 0, sizeof fbm_faces_sub);
    for (n = 0; n < 150 && (bg = host_event_bg(n)) >= 0; n++) {
        fbm_place_of(bg, &place, &sub);
        fbm_waits |= 1u << place;
        if (place == 4)
            fbm_waits_sub |= 1u << sub;
    }
    for (n = 0; n < 150 && (bg = host_people_bg(n, &item)) >= 0; n++) {
        fbm_place_of(bg, &place, &sub);
        face_add(fbm_faces[place], item);
        if (place == 4)
            face_add(fbm_faces_sub[sub], item);
    }
}

/* The faces, one row under those of the game (fbm_draw_marks). */
static void *fbm_draw_faces(void *list)
{
    int i, k, n, side, y;

    for (i = 0; i < 14; i++) {
        if (field_bm.blocked >> i & 1)
            continue;
        side = i == field_bm.cur ? 20 : 16;
        for (n = 0; n < FACES_MOST && fbm_faces[i][n] != 0; n++) { }
        for (k = 0, y = 0; k < 7; k++)
            y += field_bm.marks[i] >> k & 1;
        y = fbm_pos[i].y + 9 + (y == 0 ? 0 : y <= 3 ? 1 : 2) * (i == field_bm.cur ? 0x17 : 0x12);
        for (k = 0; k < n; k++)
            list = face_draw(list, host_character_portrait(fbm_faces[i][k]), fbm_pos[i].x + 7 - n * (side + 1) / 2 + k * (side + 1), y, side);
    }
    return list;
}

/* The marks, after the arrows of the places: each stands on the top of the arrow. */
static void *fbm_draw_events(void *list)
{
    int i, x = 7, y = -24, up = *gfx_get_state() / 8 % 4, box[4];

    if (ehf_frame_box(field_bm.arrow[0], 0, -1, box)) {
        x = box[0] + box[2] / 2;
        y = box[1];
    }
    for (i = 0; i < 14; i++)
        if (fbm_waits >> i & 1 && !(field_bm.blocked >> i & 1))
            list = mark_draw(list, fbm_pos[i].x + x - MARK_SHOWN / 2, fbm_pos[i].y + y - MARK_SHOWN + 2 < 2 ? 2 : fbm_pos[i].y + y - MARK_SHOWN + 2 - (up == 3 ? 1 : up));
    return list;
}
#endif
