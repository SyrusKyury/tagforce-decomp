/* platform/pc/looks.c with the file the page makes (make.js): test_looks FILE */
#include <stdio.h>
#include <stdlib.h>
#include "host_looks.h"

void *__libc_malloc(size_t n) { return malloc(n); }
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
    return 0;
}
