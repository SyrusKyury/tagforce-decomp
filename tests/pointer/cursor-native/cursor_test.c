/* platform/pc/cursor.c alone: prints what a specification gives. usage: cursor_test [SPEC SIZE] (without: the environment) */
#include "../../../platform/pc/cursor.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    HostCursor c;
    int i, k, ok = argc > 2 ? host_cursor_load(argv[1], atoi(argv[2]), &c) : host_cursor_chosen(&c);

    printf("%d %d %d %d\n", ok, c.size, c.hot_x, c.hot_y);
    for (i = 0; ok && i < HOST_CURSOR_STATES; i++) {
        for (k = 0; k < c.size * c.size * 4; k++)
            printf("%02x", c.image[i][k]);
        printf("\n");
    }
    if (!ok) {
        for (i = 0; i < HOST_CURSOR_STATES; i++)
            ok |= c.image[i] != 0;
        if (ok)
            printf("not empty\n");
    }
    host_cursor_free(&c);
    host_cursor_free(&c);
    return c.size != 0;
}
