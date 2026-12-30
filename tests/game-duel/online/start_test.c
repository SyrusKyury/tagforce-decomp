/* start_test HOST_SPEED GUEST_SPEED LAG LOAD_HOST LOAD_GUEST HAND_HOST HAND_GUEST HITCH LOSE: two processes with the game's screens before a duel (rock-paper-scissors, who begins, the two
   players: dmgr_janken.c, dmgr_partner.c), netsync.c and platform/pc/adhoc.c. They go step by step together, and each runs a frame in SPEED of 100 steps, as two computers of which
   one is slower. LAG: steps that a message takes. LOAD: frames until the duel is loaded. HITCH: one frame in so many takes 60 steps more; 0: none. LOSE: one message of the
   duel in so many never arrives; 0: none. Both have to come to the duel and hear
   the first messages of the other there. */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#define memcpy game_memcpy              /* the header has the 32-bit ones */
#define memset game_memset
#define rand game_rand
#include "libduel_mgr.h"
#undef memcpy
#undef memset
#undef rand
#include "host_link.h"
#include "net.h"
#include "host_pointer.h"

DmgrJk *dmgr_jk;
DmgrPartner *dmgr_pt;
NetSession net;
NetPeer net_peers[9];
unsigned int net_frame_count;
unsigned char peer_records[4][0x100], local_record[0x100], netsync_heap_mem[0x800], netsync_mac[6], netsync_host_mac[6];
int netsync_pdp, netsync_is_host, netsync_dirty, netsync_mode;
long long netsync_xfer[8], netsync_q[256];       /* longer than the game's: pointers are */

int dmgr_menu_update(void), netsync_open(void), netsync_exchange(void);
void dmgr_menu_init(void *pack, void *heap), dmgr_menu_close(void), netsync_queue_push(void *data, int size), local_record_set_u32(int v);

static int guest, step, failed;
static GameState *game;
static long long game2[256];
static union { PadState p; unsigned int raw[64]; } pad;
GameState *game_state_get(void) { return game; }
void *game_state2_get(void) { return game2; }
PadState *pad_get(void) { return &pad.p; }
int sysvar_get_a98(void) { return 1; }
int sysvar_get(void) { return 1; }
unsigned short region_pick_value(int f) { (void)f; return 0x4000; }
int fade_is_done(void) { return 1; }
int rand_next_alias(void) { return rand(); }
void net_fail(void) { failed = 1; }
int memcmp2(const void *a, const void *b, int n) { return memcmp(a, b, n); }
void *heap_alloc(void *h, int size) { (void)h; return calloc(1, size); }
void *heap_create(void *m, unsigned int size) { (void)size; return m; }
void heap_set_level(void *h, void *p) { (void)h; (void)p; }
unsigned short *table_get_entry(void *t, unsigned int i) { static unsigned short none; (void)t; (void)i; return &none; }

const HostPointer *host_pointer(void) { static HostPointer none; return &none; }

/* an animation runs from its first frame to the one before its limit */
static struct Anim { char name[64]; int now, limit; } anims[64];
void *ehp_find(void *pack, const char *name, int *size)
{
    int i;

    (void)pack; (void)size;
    for (i = 0; anims[i].name[0] && strncmp(anims[i].name, name, 63); i++) ;
    strncpy(anims[i].name, name, 63);
    return &anims[i];
}
int ehf_set_anim(void *e, int from, int limit) { ((struct Anim *)e)->now = from; ((struct Anim *)e)->limit = limit; return 0; }
void ehf_get_size(void *e, int *target, int *limit) { *target = 0; *limit = ((struct Anim *)e)->limit; }
int ehf_get_frame_count(void *e) { return ((struct Anim *)e)->now; }

int sceKernelCreateThread(const char *n, int (*e)(unsigned int, void *), int p, int s, unsigned int a, void *o) { (void)n; (void)e; (void)p; (void)s; (void)a; (void)o; return 1; }
int sceKernelStartThread(int t, unsigned int n, void *a) { (void)t; (void)n; (void)a; return 0; }
int sceKernelDelayThread(unsigned int us) { (void)us; return 0; }
long long sceKernelGetSystemTimeWide(void) { return step * 10000LL; }

/* ---- the link: in each step both say what they sent, then wait for the other */
typedef struct { int size; unsigned char data[0x400]; } Msg;
static int line, gone;                /* gone: the other one has finished */
static struct { int due; Msg m; } wire[4096];
static unsigned int w_in, w_out;
static void all(int out, void *p, int n)
{
    while (n > 0) {
        int r = out ? write(line, p, n) : read(line, p, n);

        if (r <= 0) { gone = 1; return; }
        p = (char *)p + r; n -= r;
    }
}
static int send_out(const void *data, int size)
{
    Msg m = { size };

    memcpy(m.data, data, size);
    all(1, &m, 4 + size);
    return 0;
}
static int others_done, lose;
static void next_step(int lag, int done)
{
    int end = done ? -2 : -1;

    all(1, &end, 4);
    while (!gone) {
        Msg *m = &wire[w_in % 4096].m;

        all(0, &m->size, 4);
        if (gone) break;
        if (m->size < 0) { others_done = m->size == -2; break; }
        all(0, m->data, m->size);
        wire[w_in++ % 4096].due = step + lag;
    }
    step++;
    for (; w_in != w_out && wire[w_out % 4096].due <= step; w_out++)
        if (!lose || wire[w_out % 4096].m.data[0] != 15 || rand() % lose) host_link_put(wire[w_out % 4096].m.data, wire[w_out % 4096].m.size);
}

int main(int argc, char **argv)
{
    int a[10] = { 0 }, two[2], i, frames = 0, part = 0, wait = 0, duel = 0, heard = 0, sent = 0, status = 0, done;
    pid_t child;

    for (i = 1; i < argc && i < 10; i++) a[i] = atoi(argv[i]);
    socketpair(AF_UNIX, SOCK_STREAM, 0, two);
    signal(SIGPIPE, SIG_IGN);
    child = fork();
    guest = child == 0;
    line = two[guest];
    close(two[!guest]);
    srand(5 + guest);
    lose = a[9];
    host_link_out = send_out;
    host_link_set(1 + guest);
    net.peer_count = 2; net.self = guest; net.hello.role = guest ? 2 : 1;
    for (i = 0; i < 2; i++) { memcpy(net.macs[i], "\2TagF", 5); net.macs[i][5] = 1 + i; }
    game = calloc(1, 0x2000);
    game->partner_mode = 1;
    for (i = 0; i < 2; i++) { game->slot[i].type = 1; game->slot[i].net_id = i; }
    netsync_open();
    dmgr_menu_init(0, 0);
    for (done = 0; step < 20000 && !(done && (others_done || gone));) {
        next_step(a[3], done);
        part += a[1 + guest];
        if (part < 100 || wait-- > 0) { part = part < 100 ? part : 100; continue; }
        part -= 100; wait = 0;
        if (a[8] && rand() % a[8] == 0) wait = 60;
        frames++; net_frame_count++;
        netsync_exchange();
        for (i = 0; i < 64; i++) if (anims[i].now < anims[i].limit - 1) anims[i].now++;
        if (!duel) {
            memset(&pad, 0, sizeof pad);
            if (dmgr_jk) {
                if (dmgr_jk->state == 6 && dmgr_jk->sub == 0) ;
                else if (dmgr_jk->state == 6 && dmgr_jk->pick[0] != a[6 + guest]) pad.p.b.rep = 0x20;
                else pad.p.b.trig = 0x4000;                /* as fast as can be */
            }
            i = dmgr_menu_update();
            if (i >= 3) { duel = 1; netsync_init(); netsync_set_mode(1); }
            else if (frames == a[4 + guest]) dmgr_menu_close();
        } else {
            unsigned char m[0x20] = { 6, 0, 15, guest, guest, sent }, r[0x100];

            if (sent < 40) { netsync_queue_push(m, sizeof m); sent++; }
            local_record_set_u32(3600);
            while (host_duel_next(r, sizeof r) > 0) if (r[0] == 6 && r[4] == !guest && r[5] == heard) heard++;
            done = heard == 40;
        }
    }
    if (!done || failed) printf("%s waits for ever: %s, screen %d, %d messages heard\n", guest ? "guest" : "host", duel ? "in the duel" : "before the duel", dmgr_jk ? dmgr_jk->state : -1, heard);
    fflush(stdout);
    close(line);
    if (guest) _exit(!done || failed);
    waitpid(child, &status, 0);
    return !done || failed || status != 0;
}
