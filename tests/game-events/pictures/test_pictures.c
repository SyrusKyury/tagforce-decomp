/* platform/pc/pictures.c with the file the page makes (make.js): test_pictures FILE */
#include <stdio.h>
#include <stdlib.h>
#include "host_pictures.h"

void *__libc_malloc(size_t n) { return malloc(n); }
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main(int argc, char **argv)
{
    const unsigned char *g;
    const unsigned int *dots;

    (void)argc;
    CHECK(host_picture(0) == 0);
    setenv("TAGFORCE_PICTURES", argv[1], 1);
    CHECK(host_picture(-1) == 0 && host_picture(2) == 0);
    g = host_picture(1);
    CHECK(g != 0 && ((unsigned long)g & 15) == 0 && g[0] == 'M' && g[0x49] == 2 && g[0x4B] == 2);
    dots = (const unsigned int *)(const void *)(g + 0x80);
    CHECK(dots[0] == (100u | 0xFF000000u) && dots[479] == (100u | (479 & 255) << 8 | 0xFF000000u) && dots[271 * 512 + 3] == (100u | 3 << 8 | (271 & 255) << 16 | 0xFF000000u) && dots[480] == 0 && dots[272 * 512] == 0);
    CHECK(host_picture(0) == g && dots[0] == (50u | 0xFF000000u));
    setenv("TAGFORCE_PICTURES", argv[0], 1);
    CHECK(host_picture(0) == 0);
    return 0;
}
