/* link_test CARDS_FILE CARDS FIRST DUELS LAG STALLS HOST_LOG GUEST_LOG [person [SCENES_HOST SCENES_GUEST]]: two processes, each with the game's own wireless code (src/BOOT/net_*.c, netsync.c), its duel engine and
   platform/pc/adhoc.c, and two pipes for the link. They meet as two consoles do, one as host and one as guest, and play whole duels: each side
   has a computer player of its own, and hears of the other's moves only by the link. Every turn each writes down the state of the duel as it has it; test_online.py compares them.
   With `person` a robot answers the questions of the screen on each side, as the person there would (platform/lab/lab.c).
   LAG: a message waits up to so many frames. STALLS: one frame in so many is a window that stands still for a while; 0: none.
   SCENES: the pictures of a command keep each side busy for up to so many frames, as a computer that draws slowly. */
#define sysvar_get_a98 lab_alone
#define req_flag_get lab_flag
#include "../system.h"
#undef sysvar_get_a98
#undef req_flag_get
#include "duel.h"
#include "host_cards.h"
#include "host_link.h"
#include "lab.h"
#include "net.h"

int net_adhoc_start(void), net_get_state(void), net_host(void *me), net_join(int i, void *me), peer_self_get(void), peer_count_get(void), netsync_transfer(void);
void net_set_state(int s), net_toggle_pick(int i), net_start_game(void), net_frame(void), netsync_set_mode(int m), netsync_init(void), local_record_set(void *r);
void netsync_transfer_setup(void *to, void *from, int size);

unsigned int host_duel_clock(void) { return 0; }
int host_duel_memory(int i, void **at, unsigned int *size) { (void)i; (void)at; (void)size; return 0; }
void *host_duel_copy(int i, unsigned int size) { (void)i; (void)size; return 0; }

static int guest, in_fd, out_fd, frame, lag, stalls, online, ended, duel_no, log_fd;
static unsigned int chance;
static int roll(int n) { chance = chance * 1103515245u + 12345u; return (chance >> 16) % n; }
int sysvar_get_a98(void) { return online; }
void sysvar_set_a98(int on) { online = on; }

/* ---- what the wireless code asks of the console */
typedef struct Msg { struct Msg *next; } Msg;
static Msg *box, **box_end = &box;
int sceKernelCreateMbx(const char *n, unsigned int a, void *o) { (void)n; (void)a; (void)o; box = 0; box_end = &box; return 7; }
int sceKernelDeleteMbx(int id) { (void)id; return 0; }
int sceKernelSendMbx(int id, void *m) { (void)id; ((Msg *)m)->next = 0; *box_end = m; box_end = &((Msg *)m)->next; return 0; }
int sceKernelPollMbx(int id, void **m) { (void)id; if (!box) return -1; *m = box; box = box->next; if (!box) box_end = &box; return 0; }
int sceKernelCreateThread(const char *n, int (*e)(unsigned int, void *), int p, int s, unsigned int a, void *o) { (void)n; (void)e; (void)p; (void)s; (void)a; (void)o; return 9; }
int sceKernelStartThread(int t, unsigned int n, void *a) { (void)t; (void)n; (void)a; return 0; }       /* the loop below takes its place */
int sceKernelDelayThread(unsigned int us) { (void)us; return 0; }
/* the same clock for both: their frames go as fast as they can */
long long sceKernelGetSystemTimeWide(void) { int t[2]; sys(265, 1, (int)t, 0); return t[0] * 1000000LL + t[1] / 1000; }
int sceUmdGetDriveStat(void) { return 0x32; }
int sceKernelDeleteFpl(int i) { (void)i; return 0; }
int sceUtilityLoadNetModule(int m) { (void)m; return 0; }
int sceGuSync(int a, int b) { (void)a; (void)b; return 0; }
static int dialog;
int sceUtilityMsgDialogInitStart(void *p) { say("DIALOG "); say((char *)p + 0x3C); say("\n"); dialog = 1; return 0; }
int sceUtilityMsgDialogGetStatus(void) { return dialog == 3 ? dialog = 0, 0 : 3; }
int sceUtilityMsgDialogUpdate(int n) { (void)n; return 0; }
int sceUtilityMsgDialogShutdownStart(void) { dialog = 3; return 0; }
static unsigned int pad[64];
void *pad_get(void) { return pad; }
unsigned short region_pick_value(int f) { (void)f; return 0x4000; }
int cfg_get_language(void) { return 1; }
void wcs_to_utf8(char *d, int n, unsigned short *s) { (void)n; (void)s; d[0] = '?'; d[1] = 0; }
void dbg_printf(const char *f, ...) { (void)f; }
unsigned int rand_next(void) { return roll(0x7FFF) << 16 | roll(0x7FFF); }

/* ---- the link: messages of 2 bytes of size and their bytes, each let through some frames after it came */
static struct { int size, due; unsigned char data[1100]; } wire[512];
static unsigned int w_in, w_out;
static int more(void *p, int n)
{
    int got = 0, r;

    while (got < n) {
        r = read(in_fd, (char *)p + got, n - got);
        if (r > 0) got += r;
        else if (got == 0) return 0;
    }
    return 1;
}
static int send_out(const void *data, int size)
{
    unsigned char m[1100];

    m[0] = size; m[1] = size >> 8;
    memcpy(m + 2, data, size);
    for (;;) {
        int r = sys(4, out_fd, (int)m, size + 2);

        if (r == size + 2) return 0;
        if (ended || r == -32) return -1;       /* nobody at the other end any more */
    }
}
static void link_step(void)
{
    unsigned char n[2];
    static int last;

    while (w_in - w_out < 512 && more(n, 2)) {
        int size = n[0] | n[1] << 8;

        while (!more(wire[w_in % 512].data, size)) ;
        wire[w_in % 512].size = size;
        last = wire[w_in++ % 512].due = frame + roll(lag + 1) > last ? frame + roll(lag + 1) : last;
    }
    for (; w_in != w_out && wire[w_out % 512].due <= frame; w_out++)
        host_link_put(wire[w_out % 512].data, wire[w_out % 512].size);
}
static void rest(int ms) { int t[2] = { ms / 1000, ms % 1000 * 1000000 }; sys(162, (int)t, 0, 0); }
void host_adhoc_step(void);
static void one_frame(void)
{
    frame++;
    link_step();
    host_adhoc_step();
    net_frame();
    if (stalls && roll(stalls) == 0) rest(roll(60));
    else if (frame % 64 == 0) sys(158, 0, 0, 0);
}
static void until(int state, const char *what)
{
    int n;

    for (n = 0; n < 200000 && net_get_state() != state; n++) { one_frame(); if (n % 8 == 0) rest(1); }
    if (net_get_state() != state) { say(guest ? "guest" : "host"); say(" FAIL "); say(what); say(": state "); number(net_get_state()); say("\n"); sys(1, 1, 0, 0); }
}

void host_online_said(int out, const unsigned short *m, int words) { (void)out; (void)m; (void)words; }
void host_online_step(const int *now) { (void)now; }

/* ---- the pictures: each call to the screen keeps its flag for some frames, on each side as many as its computer needs. The engine waits for it (duel_req_flag). */
extern void (*duel_host_cb)(void);
void duel_host_args_get(int *args);
static void (*lab_host)(void);
static int shows, until_frame[0x60];           /* shows: frames of a scene here; 0: none */
static void show_it(void)
{
    int a[4];

    duel_host_args_get(a);
    lab_host();
    if (shows && a[0] > 0 && a[0] < 0x60 && a[0] != 3 && a[0] != 0x31 && a[0] != 0x32) until_frame[a[0]] = frame + 1 + roll(shows);
}
int req_flag_get(int i) { return shows && i > 0 && i < 0x60 && until_frame[i] > frame; }

/* ---- the duels */
static void put(const char *s) { int n = 0; while (s[n]) n++; sys(4, log_fd, (int)s, n); }
static void put_n(int v) { char b[12]; int i = 11; unsigned u = v < 0 ? -v : v; b[i] = 0; do b[--i] = '0' + u % 10; while (u /= 10); if (v < 0) b[--i] = '-'; put(b + i); }
static void pile(const char *name, DuelCard *c, int n) { put(name); while (n-- > 0) { put(" "); put_n(c++->id); } }
static void state(const char *when, int a)
{
    int p, z;

    put("duel "); put_n(duel_no); put(" "); put(when); put(" "); put_n(a); put(":");
    for (p = 0; p < 2; p++) {
        DuelPlayer *d = &duel.players[p];

        put(" P"); put_n(p); put(" lp "); put_n(d->lp);
        for (z = 0; z < 11; z++) if (d->field[z].card.id) { put(" z"); put_n(z); put("="); put_n(d->field[z].card.id); put("/"); put_n(d->field[z].faceup); put_n(d->field[z].pos); }
        pile(" hand", d->hand, d->n_hand); pile(" deck", d->zone_d, d->n_d); pile(" grave", d->grave, d->n_grave); pile(" gone", d->zone_f, d->n_f);
    }
    put("\n");
}
void lab_event(int kind, int a, int b, int c, int d)
{
    (void)a; (void)c; (void)d;
    if (kind == LAB_TURN) state("turn", b);
}
void duel_view_player_set(int p);
int duel_msg_poll(void), duel_req_088D557C(void), duel_0884D310(void);
extern int duel_w_08919600, duel_w_08919630, duel_step;
extern unsigned char duel_net_seq;
extern int duel_req_count;
unsigned char *peer_get(int i);
extern unsigned char duel_msg_state_byte[] __asm__("duel_msg_state");
/* changes with every message sent or heard, and with every step of the duel */
static int duel_net_mark(void)
{
    return duel_net_seq * 31 + ((unsigned char *)peer_get(!guest))[9] * 1009 + duel_step * 7 + (int)duel.players[0].n_d * 100003 + duel_req_count * 13;
}
static int number_of(const char *s) { int n = 0; while (*s) n = n * 10 + *s++ - '0'; return n; }

int start(int *stack)
{
    char **arg = (char **)(stack + 1);
    int to[2], from[2], cards = number_of(arg[2]), first = number_of(arg[3]), duels = number_of(arg[4]), i, k, n, over, bad = 0, still, mark;
    GameState *g = game_state_get();
    NetPeer *seen = net_peers;
    unsigned char me[0x3C] = { 1 }, he[0x40] = { 1 };
    static unsigned char mine[0x300], both[0x600];

    cards_path = arg[1];
    lag = number_of(arg[5]); stalls = number_of(arg[6]);
    sys(42, (int)to, 0, 0); sys(42, (int)from, 0, 0);
    guest = sys(2, 0, 0, 0) == 0;
    if (stack[0] > 11) shows = number_of(arg[10 + guest]);
    in_fd = guest ? to[0] : from[0]; out_fd = guest ? from[1] : to[1];
    close(guest ? to[1] : from[1]); close(guest ? from[0] : to[0]);
    sys(55, in_fd, 4, 0x800); sys(55, out_fd, 4, 0x800);
    log_fd = sys(5, (int)arg[7 + guest], 0x241, 0644);          /* `open` of system.h gives no rights */
    chance = 77 + guest + first * 10;
    host_link_out = send_out;
    sys(48, 13, 1, 0);                 /* the other one may be gone at the end */

    net_adhoc_start();
    net_set_state(4);                  /* as the title's free duel does */
    for (i = 0; i < 40; i++) one_frame();
    if (host_link_wanted() != 1 || net_get_state() != 5) { say("FAIL it does not wait for a link\n"); sys(1, 1, 0, 0); }
    host_link_set(1 + guest);
    until(11, "the lobby");
    if (!guest) {
        net_host(me + 0);
        until(0x1E, "the room");
        for (n = 0; n < 200000 && seen->state != 5; n++) { one_frame(); if (n % 8 == 0) rest(1); }
        one_frame();
        net_toggle_pick(0);
        net_start_game();
    } else {
        for (n = 0; n < 200000 && seen->state != 2; n++) { one_frame(); if (n % 8 == 0) rest(1); }
        net_join(0, he);
    }
    until(0x1F, "the game");
    if (peer_self_get() != guest || peer_count_get() != 2) { say("FAIL who is who\n"); bad++; }

    for (duel_no = first; duel_no < first + duels && !bad; duel_no++) {
        LabDeck deck[2] = { { 0 } };
        int mine_is = stack[0] > 9 ? 0 : 1, type[2] = { guest ? 2 : mine_is, guest ? mine_is : 2 };

        /* the blocks that the free duel sends once, before the first: each has both after it */
        if (duel_no == first) {
        netsync_set_mode(0);
        for (i = 0; i < 0x300; i++) mine[i] = i * 7 + guest * 31 + duel_no;
        memset(both, 0, sizeof both);
        { unsigned char zero[0x100] = { 0 }; local_record_set(zero); }
        netsync_transfer_setup(both, mine, 0x300);
        for (n = 0; n < 200000 && !netsync_transfer(); n++) { one_frame(); if (n % 8 == 0) rest(1); }
        for (i = 0; i < 0x600; i++) if (both[i] != (unsigned char)(i % 0x300 * 7 + i / 0x300 * 31 + duel_no)) { bad++; break; }
        if (bad) { say(guest ? "guest" : "host"); say(" FAIL the blocks\n"); break; }
        }
        for (n = 0; n < 60; n++) one_frame();                    /* the other one can still need the last answer */

        g->partner_mode = 1;
        for (k = 0; k < 2; k++) { g->slot[k].type = 1; g->slot[k].net_id = k; }
        lab_start((LabDeck[2]){ { 0 } }, duel_no, 0, (int[2]){ 1, 1 });
        for (n = 0; n < cards * 3; n++) {
            int id = host_card_number(n % cards);

            if (id == 0 || host_card_limits(id) & 4) continue;
            if (host_card_kind(id) == 1) { if (deck[0].n_extra < 15) deck[0].extra[deck[0].n_extra++] = id; }
            else if (deck[0].n_main < 40) deck[0].main[deck[0].n_main++] = id;
        }
        deck[1] = deck[0];
        netsync_init();
        netsync_set_mode(1);
        lab_start(deck, duel_no, duel_no & 1, type);
        duel_view_player_set(guest);
        lab_host = duel_host_cb;
        duel_host_cb = show_it;
        memset(until_frame, 0, sizeof until_frame);
        over = 0;
        for (n = 0, still = 0, mark = 0; n < 400000 && still < 60000 && !over && !lab_wrong() && net_get_state() == 0x1F; n++) {
            one_frame();
            if (duel_msg_poll() == 0 && !duel.msg_done) over = 2;   /* as duel_0884D874, which is the game's own loop */
            for (i = 0; i < (shows ? 1 : 20) && !over; i++) over = lab_step();
            if (duel.turn > 60) break;
            still = duel_net_mark() == mark ? still + 1 : 0; mark = duel_net_mark();
            if (n % 32 == 31) rest(1);
        }
        for (i = 0, duel_w_08919600 = 0; over == 1 && !i && n < 400000; n++) {        /* who leads tells the other that it is over */
            one_frame();
            duel_msg_poll();
            if (duel_req_088D557C() == 0) i = duel_0884D310();
            if (n % 32 == 31) rest(1);
        }
        state("end", over);
        if (lab_wrong() || (!over && duel.turn <= 60)) { say(guest ? "guest" : "host"); say(" FAIL duel "); number(duel_no); say(" turn "); number(duel.turn); say(": "); say(lab_wrong() ? lab_wrong() : "it stands still");
            say("; phase "); number(duel.phase); say(" player "); number(duel.turn_player); say(" asks "); number(duel_w_08919630); say(" chain");
            for (i = 0; i < duel_chain.len; i++) { say(" "); number(duel_chain.acts[i].id); say(" of "); number(duel_chain.acts[i].player); say(" step "); number(duel_step); }
            say(" messages "); number(duel_msg_state_byte[0]); say("\n"); bad++; }
        for (n = 0; n < 600; n++) { one_frame(); if (n % 8 == 0) rest(1); }
    }
    ended = 1;
    if (!guest) { int st = 0; sys(7, -1, (int)&st, 0); bad += st != 0; }
    sys(1, bad != 0, 0, 0);
    return 0;
}
__asm__(".globl _start\n_start: mov %esp, %eax\n push %eax\n call start\n");
