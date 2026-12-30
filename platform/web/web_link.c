/* The link of include/host_link.h in the browser: ui/lib/link.js has a WebRTC data channel to the page of the other player, and calls these from the main
   thread. What the game sends waits in `out` until the page takes it; the game's threads never wait for the page. */
#include <emscripten.h>
#include <string.h>
#include "host_link.h"

#define ROOM 0x400
#define MANY 1024

static struct { int size; unsigned char data[ROOM]; } out[MANY];
static unsigned int out_in, out_out;
static volatile char busy;
static unsigned char passing[ROOM];            /* one message on its way between the page and the game */

static void hold(void) { while (__atomic_test_and_set(&busy, __ATOMIC_ACQUIRE)) ; }
static void let_go(void) { __atomic_clear(&busy, __ATOMIC_RELEASE); }

static int send_out(const void *data, int size)
{
    int first, full;

    if (size <= 0 || size > ROOM)
        return -1;
    hold();
    first = out_in == out_out;
    full = out_in - out_out >= MANY;
    if (!full) {
        out[out_in % MANY].size = size;
        memcpy(out[out_in % MANY].data, data, size);
        out_in++;
    }
    let_go();
    if (first)
        MAIN_THREAD_ASYNC_EM_ASM({ if (Module.linkOut) Module.linkOut(); });
    return full ? -1 : 0;
}

/* The page can make links: from now on the game waits for one instead of saying that there is no network. */
EMSCRIPTEN_KEEPALIVE unsigned char *web_link_ready(void) { host_link_out = send_out; return passing; }
EMSCRIPTEN_KEEPALIVE int web_link_wanted(void) { return host_link_wanted(); }
EMSCRIPTEN_KEEPALIVE int web_link_duel(void) { return host_link_duel(); }
EMSCRIPTEN_KEEPALIVE void web_link_cancel(void) { host_link_cancel(); }
EMSCRIPTEN_KEEPALIVE void web_link_put(int size) { host_link_put(passing, size); }

EMSCRIPTEN_KEEPALIVE void web_link_set(int me)
{
    hold();
    out_in = out_out = 0;
    let_go();
    host_link_set(me);
}

/* The next message for the other player is in `passing`: its size, 0 when there is none. */
EMSCRIPTEN_KEEPALIVE int web_link_next(void)
{
    int size = 0;

    hold();
    if (out_in != out_out) {
        size = out[out_out % MANY].size;
        memcpy(passing, out[out_out % MANY].data, size);
        out_out++;
    }
    let_go();
    return size;
}
