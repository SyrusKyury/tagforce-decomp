/* What platform/pc/online_watch.c writes about a turn of ten seconds and a duel that stands still after it; test_online.py reads it. */
#include <string.h>
#include "host_link.h"

static long long now_us = 1000000;
long long sceKernelGetSystemTimeWide(void) { return now_us; }

int main(void)
{
    int s[HOST_ONLINE_COUNT], i;
    unsigned short m[4] = { 7, 0, 2, 3 }, ready = 8;

    memset(s, 0, sizeof s);
    for (i = 0; i <= 300; i++) {
        if (i == 300) s[HOST_ONLINE_TURN] = 1;
        s[HOST_ONLINE_SCENE] = i <= 100 ? 1 : i <= 255 ? 2 : 0;
        s[HOST_ONLINE_ASKED] = i > 255;
        host_online_step(s);
        now_us += 33334;
    }
    for (i = 0; i < 19; i++) { m[1] = i; host_online_said(i & 1, m, 4); }
    host_online_said(1, &ready, 1);
    s[HOST_ONLINE_PHASE] = 1;
    s[HOST_ONLINE_FLAGS + 1] = 1 << 17;
    for (i = 0; i < 2000; i++) { host_online_step(s); now_us += 33334; }
    return 0;
}
