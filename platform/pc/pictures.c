/* Full-screen pictures of the player's events (optional): the file named by $TAGFORCE_PICTURES, made by the page (platform/web/ui/lib/pictures.js). Nothing in it is trusted.

   Little endian: "TFPI", version 1, number of pictures, 0 (u32), then 480x272 dots of three bytes (red, green, blue) for each. One is read when it is shown. */
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "host_pictures.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */
void *__libc_malloc(size_t);

#define SIDE 512
#define BYTES (3 * HOST_PICTURE_W * HOST_PICTURE_H)

typedef unsigned char u8;
typedef unsigned int u32;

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

static void put(u8 *to, u32 v, int n) { for (; n > 0; n--, v >>= 8) *to++ = (u8)v; }

/* One picture of 8888, its lines one after the other: the blocks of a GIM in front of the dots. */
static void head(u8 *g)
{
    u32 size = 0x80 + 4 * SIDE * SIDE;

    memset(g, 0, 0x80);
    memcpy(g, "MIG.00.1PSP", 11);
    put(g + 0x10, 2, 2); put(g + 0x14, size - 0x10, 4); put(g + 0x18, 0x10, 4); put(g + 0x1C, 0x10, 4);
    put(g + 0x20, 3, 2); put(g + 0x24, size - 0x20, 4); put(g + 0x28, 0x10, 4); put(g + 0x2C, 0x10, 4);
    put(g + 0x30, 4, 2); put(g + 0x34, size - 0x30, 4); put(g + 0x38, size - 0x30, 4); put(g + 0x3C, 0x10, 4);
    put(g + 0x40, 0x30, 2); put(g + 0x44, 3, 2); put(g + 0x48, SIDE, 2); put(g + 0x4A, SIDE, 2); put(g + 0x4C, 32, 2); put(g + 0x4E, 16, 2); put(g + 0x50, 1, 2); put(g + 0x52, 2, 2);
    put(g + 0x58, 0x30, 4); put(g + 0x5C, 0x40, 4); put(g + 0x60, 4 * SIDE * SIDE + 0x40, 4); put(g + 0x6A, 1, 2); put(g + 0x6C, 1, 2); put(g + 0x6E, 1, 2); put(g + 0x70, 0x40, 4);
}

void *host_picture(int number)
{
    static u8 *gim, row[3 * HOST_PICTURE_W];
    const char *path = getenv("TAGFORCE_PICTURES");
    u8 first[16];
    u32 *out;
    int fd, x, y, good;

    if (number < 0 || number >= HOST_PICTURES_MAX || path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return 0;
    good = read_at(fd, 0, first, 16) && memcmp(first, "TFPI", 4) == 0 && rd32(first + 4) == 1 && (u32)number < rd32(first + 8);
    if (good && gim == 0 && (gim = __libc_malloc(0x80 + 4 * SIDE * SIDE + 16)) != 0) {
        gim += -(unsigned long)gim & 15;                             /* the GE wants it so; it is never given back */
        memset(gim, 0, 0x80 + 4 * SIDE * SIDE);
        head(gim);
    }
    good = good && gim != 0 && lseek(fd, (long)(16 + (u32)number * BYTES), SEEK_SET) >= 0;
    for (y = 0; good && y < HOST_PICTURE_H; y++) {
        good = read_at(fd, 16 + (u32)number * BYTES + (u32)y * sizeof row, row, sizeof row);
        out = (u32 *)(void *)(gim + 0x80) + y * SIDE;
        for (x = 0; x < HOST_PICTURE_W; x++)
            out[x] = row[3 * x] | row[3 * x + 1] << 8 | row[3 * x + 2] << 16 | 0xFF000000u;
    }
    close(fd);
    return good ? gim : 0;
}
