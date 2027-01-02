/* Walking figures and expressions of the author (optional): the file named by $TAGFORCE_LOOKS, made by the page (platform/web/ui/lib/looks.js). Nothing in it is trusted.

   Little endian: "TFLK", version 2, number of pictures, 0 (u32), then 16 bytes for each: 0 what it is (HOST_LOOK_*), 1 the expression, 0 for the others (u8), 2 number of the character or of the
   style (u16), 4 its place (u32, a multiple of 4), 8 1: host_look_still, 9 how many times as large its large picture is, 0 without one (u8), 10 zero, 12 the place of that one (u32): how many bytes (u32), and a PNG.
   A place of 0 at 4: there is only the large one. Then the dots, four bytes each (red, green, blue, alpha): 357 x 336 for a sheet, 256 x 256 for an expression.
   Only the table stays in memory; a picture is read when somebody is seen, and the last ones are kept. */
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "host_looks.h"
#include "host_pictures.h"
#include "host_sharp.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */
void *__libc_malloc(size_t);

#define PICTURES_MAX 1000
#define KEPT_SHEETS 24             /* more than people of the author who stand in one room */
#define KEPT_FACES 6
#define FACE_SIDE 256
#define LARGE_MAX (16 * 1024 * 1024)
#define SHEET_W (HOST_LOOK_COLUMNS * HOST_LOOK_CELL_W)
#define SHEET_H (HOST_LOOK_ROWS * HOST_LOOK_CELL_H)

typedef unsigned char u8;
typedef unsigned int u32;
typedef struct Kept { int row, seen; u8 *gim; } Kept;      /* row: 1 + its place in the table */

static u8 table[16 * PICTURES_MAX];
static int count = -1, clock_;
static Kept sheets[KEPT_SHEETS], faces[KEPT_FACES];

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

static int read_at(int fd, u32 at, u8 *to, u32 size)
{
    int got;

    if (lseek(fd, (long)at, SEEK_SET) != (long)at)
        return 0;
    for (; size > 0 && (got = (int)read(fd, to, size)) > 0; size -= (u32)got)
        to += got;
    return size == 0;
}

static int file_open(void)
{
    const char *path = getenv("TAGFORCE_LOOKS");

    return path != 0 && *path != 0 ? open(path, O_RDONLY) : -1;
}

/* Its place in the table, -1 when there is none. */
static int find(int kind, int number, int face)
{
    int i;

    if (count < 0) {
        u8 head[16];
        int fd = file_open();

        count = 0;
        if (fd >= 0) {
            if (read_at(fd, 0, head, 16) && memcmp(head, "TFLK", 4) == 0 && rd32(head + 4) == 2 && rd32(head + 8) <= PICTURES_MAX && read_at(fd, 16, table, 16 * rd32(head + 8)))
                count = (int)rd32(head + 8);
            close(fd);
        }
    }
    for (i = 0; i < count; i++)
        if (table[16 * i] == kind && table[16 * i + 1] == face && (table[16 * i + 2] | table[16 * i + 3] << 8) == number)
            return i;
    return -1;
}

/* The picture in row i of the table, w x h dots, at the left top of a GIM of side x side. */
static void *take(Kept *kept, int n, int i, int w, int h, int side)
{
    Kept *k = kept;
    int j, y, fd, good;

    clock_++;
    if (rd32(table + 16 * i + 4) == 0)
        return 0;
    for (j = 0; j < n; j++) {
        if (kept[j].row == i + 1) {
            kept[j].seen = clock_;
            return kept[j].gim;
        }
        if (kept[j].seen < k->seen)
            k = &kept[j];
    }
    if (k->gim == 0) {
        u8 *room = __libc_malloc((size_t)(0x80 + 4 * side * side + 16));

        if (room == 0)
            return 0;
        k->gim = room + (-(unsigned long)room & 15);
        memset(k->gim, 0, (size_t)(0x80 + 4 * side * side));
        host_gim_head(k->gim, side);
    }
    k->row = 0;
    if ((fd = file_open()) < 0)
        return 0;
    for (y = 0, good = 1; good && y < h; y++)
        good = read_at(fd, rd32(table + 16 * i + 4) + (u32)(4 * w * y), k->gim + 0x80 + 4 * side * y, (u32)(4 * w));
    close(fd);
    if (!good) {
        memset(table + 16 * i, 255, 1);                              /* a broken one is not asked for again */
        return 0;
    }
    k->row = i + 1;
    k->seen = clock_;
    if (host_sharp_look != 0)
        host_sharp_look(k->gim + 0x80, side, side, w, h, table[16 * i], table[16 * i + 2] | table[16 * i + 3] << 8, table[16 * i + 1]);
    return k->gim;
}

int host_look_large(int kind, int number, int face, int *times, void *to)
{
    int i = find(kind, number, face), fd, size = 0;
    u8 head[4];

    if (i < 0 || table[16 * i + 9] < 2 || table[16 * i + 9] > HOST_SHARP_MAX || (fd = file_open()) < 0)
        return 0;
    if (read_at(fd, rd32(table + 16 * i + 12), head, 4) && rd32(head) <= LARGE_MAX)
        size = (int)rd32(head);
    if (size > 0 && to != 0 && !read_at(fd, rd32(table + 16 * i + 12) + 4, to, (u32)size))
        size = 0;
    close(fd);
    if (times != 0)
        *times = table[16 * i + 9];
    return size;
}

void *host_look_sheet(int kind, int number)
{
    int i = find(kind, number, 0);

    return i < 0 ? 0 : take(sheets, KEPT_SHEETS, i, SHEET_W, SHEET_H, HOST_LOOK_SIDE);
}

int host_look_still(int kind, int number)
{
    int i = find(kind, number, 0);

    return i >= 0 && table[16 * i + 8] == 1;
}

void *host_look_face(int id, int face)
{
    int i = face > 0 ? find(HOST_LOOK_FACE, id, face) : -1;

    return i < 0 ? 0 : take(faces, KEPT_FACES, i, FACE_SIDE, FACE_SIDE, FACE_SIDE);
}
