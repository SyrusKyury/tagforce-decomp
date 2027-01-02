/* platform/pc/looks.c with the file the page makes (make.js): test_looks FILE */
#include <stdio.h>
#include <stdlib.h>
#include "host_looks.h"
#include "host_sharp.h"

void *__libc_malloc(size_t n) { return malloc(n); }
void __libc_free(void *p) { free(p); }

/* textures as ge.c makes them: what was put last, how many there are */
static unsigned last, seen_dots[3];
static int put_w, put_h, put_all_w, put_all_h, alive, made;
static unsigned put(unsigned id, const unsigned int *dots, int line, int w, int h, int all_w, int all_h)
{
    if (dots == 0) {
        alive--;
        return 0;
    }
    made++;
    put_w = w; put_h = h; put_all_w = all_w; put_all_h = all_h;
    seen_dots[0] = dots[0];
    seen_dots[1] = dots[line + 2];
    seen_dots[2] = dots[(h - 1) * line + w - 1];
    if (id != 0)
        return id;
    alive++;
    return ++last;
}
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main(int argc, char **argv)
{
    const unsigned char *g, *f;
    const unsigned int *dots;

    (void)argc;
    setenv("TAGFORCE_LOOKS", argv[1], 1);
    CHECK(host_look_sheet(HOST_LOOK_MAP, 48) == 0 && host_look_sheet(HOST_LOOK_MAP, 60) == 0 && host_look_face(47, 2) == 0 && host_look_face(47, 0) == 0);
    g = host_look_sheet(HOST_LOOK_MAP, 47);
    CHECK(g != 0 && ((unsigned long)g & 15) == 0 && g[0] == 'M' && g[0x49] == 2);
    dots = (const unsigned int *)(const void *)(g + 0x80);
    CHECK(dots[0] == 0xFF000001u && dots[HOST_LOOK_SIDE + 2] == (1u | (359 & 255) << 8 | 1u << 16 | 0xFF000000u) && dots[357] == 0 && dots[336 * HOST_LOOK_SIDE] == 0);
    f = host_look_face(47, 3);
    CHECK(f != 0 && f[0x49] == 1 && ((const unsigned int *)(const void *)(f + 0x80))[256] == (2u | 1u << 16 | 0xFF000000u));
    CHECK(host_look_sheet(HOST_LOOK_STYLE, 60) != 0 && host_look_sheet(HOST_LOOK_STYLE, 60) != g && host_look_sheet(HOST_LOOK_MAP, 47) == g && dots[0] == 0xFF000001u);
    CHECK(host_look_still(HOST_LOOK_STYLE, 60) == 1 && host_look_still(HOST_LOOK_MAP, 47) == 0 && host_look_still(HOST_LOOK_STYLE, 61) == 0);
    /* large pictures in the place of the small ones */
    {
        static unsigned char small[300][16];
        const unsigned char *s = host_look_sheet(HOST_LOOK_STYLE, 60);
        static unsigned int own[6] = { 1, 2, 3, 4, 5, 6 };
        unsigned id;
        int i;

        CHECK(host_sharp_texture(dots, 512, 512, 1, put) == 0 && made == 0);          /* that one has no large picture */
        id = host_sharp_texture(s + 0x80, 512, 512, 1, put);
        CHECK(id != 0 && put_w == 714 && put_h == 672 && put_all_w == 1024 && put_all_h == 1024);
        CHECK(seen_dots[0] == 0xFF090000u && seen_dots[1] == 0xFF090102u && seen_dots[2] == (0xFF090000u | (671 & 255) << 8 | (713 & 255)));
        CHECK(host_look_sheet(HOST_LOOK_STYLE, 60) == (void *)s && host_sharp_texture(s + 0x80, 512, 512, 2, put) == id && made == 1);     /* made once */
        CHECK(host_sharp_texture(s + 0x80, 64, 128, 2, put) == 0);                    /* another texture at the same place */
        host_sharp_look(small[0], 64, 128, 51, 84, HOST_LOOK_STYLE, 60, 0);           /* a part: his first cell, for the portrait */
        CHECK(host_sharp_texture(small[0], 64, 128, 2, put) != id && put_w == 102 && put_h == 168 && put_all_w == 128 && put_all_h == 256 && seen_dots[1] == 0xFF090102u);
        host_sharp_look(small[0], 64, 128, 64, 128, HOST_LOOK_PORTRAIT, 47, 0);       /* the same place shows somebody else */
        CHECK(host_sharp_texture(small[0], 64, 128, 3, put) != 0 && put_w == 256 && (seen_dots[0] >> 16 & 255) == 7 && alive == 2);
        host_sharp_look(small[0], 64, 128, 64, 128, HOST_LOOK_PORTRAIT, 48, 0);       /* he has none */
        CHECK(host_sharp_texture(small[0], 64, 128, 4, put) == 0 && alive == 1);
        host_sharp_look(small[1], 256, 256, 256, 256, HOST_LOOK_FIGURE, 47, 0);       /* broken: the small one stays */
        CHECK(host_sharp_texture(small[1], 256, 256, 4, put) == 0 && alive == 1);
        host_sharp_dots(small[2], 4, 4, 1, 1, 2, own, 3);
        CHECK(host_sharp_texture(small[2], 4, 4, 4, put) != 0 && seen_dots[2] == 5 && put_all_w == 8);
        own[4] = 9;
        host_sharp_dots(small[2], 4, 4, 1, 1, 2, own, 3);
        CHECK(host_sharp_texture(small[2], 4, 4, 5, put) != 0 && seen_dots[2] == 9 && alive == 2);
        for (i = 3; i < 300; i++) {                                                   /* more than there is room for */
            host_sharp_look(small[i], 64, 128, 51, 84, HOST_LOOK_STYLE, 60, 0);
            host_sharp_texture(small[i], 64, 128, 10u + (unsigned)i, put);
        }
        CHECK(alive <= 41 && host_sharp_texture(s + 0x80, 512, 512, 1000, put) != 0 && alive <= 41);      /* read again when it is seen again */
        CHECK(made > 100 && put_w == 714);
    }
    return 0;
}
