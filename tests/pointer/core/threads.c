/* A host thread and a game thread at full speed. The sanitizers look for races; the test counts the clicks. The host waits for
   the game after a few clicks, so that the queue never fills and every click must arrive. */
#include <pthread.h>
#include <stdio.h>
#include "host_pointer.h"

enum { CLICKS = 100000 };
static int seen;

static void *host(void *unused)
{
    int i;

    (void)unused;
    for (i = 0; i < CLICKS; i++) {
        host_pointer_post_move(i % 480, i % 272, 480, 272);
        host_pointer_post_wheel(i & 1 ? 1 : -1);
        host_pointer_post_button(HOST_POINTER_LEFT, 1);
        host_pointer_post_button(HOST_POINTER_LEFT, 0);
        (void)host_pointer_shown();
        while (__atomic_load_n(&seen, __ATOMIC_ACQUIRE) <= i)
            ;
    }
    return 0;
}

int main(void)
{
    pthread_t t;
    unsigned int ms = 0;

    if (pthread_create(&t, 0, host, 0))
        return 1;
    while (seen < CLICKS) {
        const HostPointer *p = host_pointer();
        int x, y;

        host_pointer_begin_frame(0, 0, ms++);
        x = p->x;
        y = p->y;
        if (!host_pointer_take(HOST_POINTER_LEFT))
            continue;
        if (x != seen % 480 || y != seen % 272) {
            fprintf(stderr, "click %d arrived at %d, %d\n", seen, x, y);
            return 1;
        }
        host_pointer_hint(HOST_HINT_CLICKABLE);
        __atomic_store_n(&seen, seen + 1, __ATOMIC_RELEASE);
    }
    pthread_join(t, 0);
    return 0;
}
