/* sceNet, sceNetAdhoc, sceNetAdhocctl, sceNetAdhocMatching and the network dialog of the firmware for two games with a link between
   them (include/host_link.h). There is never more than one other player, so a "group" is whoever is at the other end.
     matching   the host says hello until it stops; request, accept, established, deny, cancel, leave and bye are one message each
     PTP        one connection, for the list of players that the host sends before a game
     PDP        the records of netsync.c. The game sends its record in every frame, reads all that have come and keeps the last one: on
                two consoles side by side no frame lasts long enough to miss one. Here a window can be hidden for a minute, so each step of the
                screens before and after a duel stays for a frame (of_step).
     duel       the messages of a duel do not go in the records, as on a console, where each one waits for a frame there and for one here: they have a
                queue of their own on both sides (host_duel_send, host_duel_next), nothing takes the place of another, and each has a number. */
#include <stdio.h>
#include <string.h>
#include "host_link.h"

#define WOULD_BLOCK ((int)0x80410709)
#define REFUSED ((int)0x80410718)
#define NO_ENTRY ((int)0x80410716)
#define BAD_ID ((int)0x80410711)

enum { M_HELLO = 1, M_REQUEST, M_ACCEPT, M_ESTABLISHED, M_DENY, M_CANCEL, M_LEAVE, M_BYE, M_CONNECT, M_CONNECTED, M_REFUSED, M_DATA, M_CLOSE, M_RECORD, M_DUEL, M_HEARD };
enum { E_HELLO = 1, E_REQUEST, E_LEAVE, E_DENY, E_CANCEL, E_ACCEPT, E_ESTABLISHED, E_TIMEOUT, E_ERROR, E_BYE };
#define ROOM 0x400                     /* the longest message */
#define MANY 1024

int (*host_link_out)(const void *data, int size);

typedef struct Packet {
    int size;
    unsigned char data[ROOM];
} Packet;

static volatile char busy;             /* `come` is written by the thread of the link; it is held for a copy of one message */
static Packet come[MANY], records[MANY];
static unsigned int come_in, come_out, rec_in, rec_out;
static volatile int me, cancelled;     /* set by the link */
static int wanted;

static struct {                        /* the matching context; there is one at a time */
    int mode, on;                      /* 1 host, 2 guest */
    int with;                          /* 0 nobody, 1 asked for, 2 together */
    int opt_size;
    unsigned char opt[ROOM - 8];
    long long said;                    /* when the host last said hello */
    void (*handler)(int id, int event, unsigned char *mac, int size, void *opt);
} match;
static struct { int listens, wants, state, refused; Packet got; } ptp;  /* state: 0 closed, 1 opened, 2 asked, 3 connected */
static int pdp;
static unsigned char last_sent[ROOM];
static int last_size, last_skipped;
static int group_state;                /* sceNetAdhocctlGetState: 0 disconnected, 1 connected */
static void (*ctl_handler)(int event, int error, void *arg);
static void *ctl_arg;
static int ctl_on, thread_on;
static int conf_status, conf_action;
static unsigned char *conf;

long long sceKernelGetSystemTimeWide(void);
int sceKernelDelayThread(unsigned int us);
int sceKernelCreateThread(const char *name, int (*entry)(unsigned int size, void *arg), int prio, int stack, unsigned int attr, void *opt);
int sceKernelStartThread(int id, unsigned int size, void *arg);

static void hold(void) { while (__atomic_test_and_set(&busy, __ATOMIC_ACQUIRE)) ; }
static void let_go(void) { __atomic_clear(&busy, __ATOMIC_RELEASE); }

static void mac_of(int who, unsigned char *mac)
{
    memcpy(mac, "\2TagF", 5);
    mac[5] = who;
}

/* A step of the screens before and after a duel, a whole record: its screen, the step there, a flag or the number of a piece (netsync_transfer). The other side goes on to the next one
   when it has seen ours, and does not wait until we have seen its own: each step has to stay for a frame, however long one of our frames was. */
static int of_step(const unsigned char *data, int size) { (void)data; return size == 0x100; }
/* The record `b` takes the place of `a`, which nobody has read yet: the same step, or the clocks during a duel. */
static int replaces(const unsigned char *a, int a_size, const unsigned char *b, int b_size)
{
    if (of_step(a, a_size) || of_step(b, b_size))
        return of_step(a, a_size) && of_step(b, b_size) && memcmp(a, b, 3) == 0;
    return 1;
}
static int same_record(const Packet *last, const void *data, int size)
{
    return last->data[0] == M_RECORD && ((const unsigned char *)data)[0] == M_RECORD && replaces(last->data + 1, last->size - 1, (const unsigned char *)data + 1, size - 1);
}

void host_link_put(const void *data, int size)
{
    Packet *last, *p;

    if (size <= 0 || size > ROOM)
        return;
    hold();
    last = come_in != come_out ? &come[(come_in - 1) % MANY] : 0;
    if (last != 0 && same_record(last, data, size)) {        /* the game does not run, or many come at once: the newest is enough */
        last->size = size;
        memcpy(last->data, data, size);
    } else if (come_in - come_out < MANY) {
        p = &come[come_in++ % MANY];

        p->size = size;
        memcpy(p->data, data, size);
    }
    let_go();
}

void host_link_set(int who)
{
    hold();
    if (who != me)
        come_in = come_out = 0;
    me = who;
    cancelled = 0;
    let_go();
}

void host_link_cancel(void) { cancelled = 1; }
int host_link_wanted(void) { return wanted ? 1 : ctl_on ? 2 : 0; }
static volatile int asks;
void host_link_asks(int asked) { asks = asked ? 2 : 1; }
int host_link_duel(void) { int now = asks; asks = 0; return now; }

static int say(int kind, const void *data, int size)
{
    unsigned char m[ROOM];

    if (me == 0 || host_link_out == 0 || size > ROOM - 1)
        return -1;
    m[0] = kind;
    if (size > 0)
        memcpy(m + 1, data, size);
    return host_link_out(m, size + 1);
}

/* ---- the messages of a duel. Each has a number, is taken only in its turn, and is kept until the other side says that it has it (M_HEARD, the next number it waits for): a duel in which
   one is missing waits for ever, wherever that one was lost. Both sides count the duels of this game: one can still say something in the old duel, or already in the new one, when the
   other is not there. */
typedef struct Said { unsigned char kind, duel, none[2]; unsigned int number; unsigned char data[0x100]; } Said;
#define SAID_HEAD 8
static struct { int size; long long at; Said m; } duel_out[MANY], duel_in[MANY];              /* at: when it was last passed to the link */
static unsigned int duel_out_in, duel_out_out, duel_out_kept, duel_in_in, duel_in_out;      /* the next to say, to pass to the link, the first that the other does not have; to come, to read */
static unsigned int heard_before, heard_told;
static long long heard_at;
static unsigned char duel_now;

static void duel_flush(void)
{
    for (; duel_out_in != duel_out_out; duel_out_out++) {
        int n = duel_out_out % MANY;

        if (me == 0 || host_link_out == 0 || host_link_out(&duel_out[n].m, duel_out[n].size) < 0)
            return;                    /* the link has no room now: host_adhoc_step tries again */
        duel_out[n].at = sceKernelGetSystemTimeWide();
    }
}

/* What has come, four times a second when it is new, else every second. */
static void duel_tell(void)
{
    long long now = sceKernelGetSystemTimeWide();

    if (!pdp || now - heard_at < (duel_in_in != heard_told ? 250000 : 1000000))
        return;
    heard_at = now;
    heard_told = duel_in_in;
    say(M_HEARD, &heard_told, sizeof heard_told);
}

static void duel_heard(unsigned int number)
{
    if (number - duel_out_kept > duel_out_in - duel_out_kept)
        return;                        /* of a game before this one */
    duel_out_kept = number;
    if (duel_out_out - number > MANY)
        duel_out_out = number;
    if (number == heard_before && number != duel_out_out && sceKernelGetSystemTimeWide() - duel_out[number % MANY].at > 2000000) {      /* he waits for one that is long on its way */
        printf("online: message %u of the duel did not arrive, said again\n", number);
        duel_out_out = number;
        duel_flush();
    }
    heard_before = number;
}

void host_duel_begin(void) { duel_now++; }

int host_duel_send(const void *data, int size)
{
    int n = duel_out_in % MANY;

    if (size <= 0 || size > 0x100 || duel_out_in - duel_out_kept >= MANY)
        return -1;
    duel_out[n].size = size + SAID_HEAD;
    duel_out[n].m.kind = M_DUEL;
    duel_out[n].m.duel = duel_now;
    duel_out[n].m.number = duel_out_in;
    memcpy(duel_out[n].m.data, data, size);
    duel_out_in++;
    duel_flush();
    return 0;
}

int host_duel_next(void *data, int room)
{
    while (duel_in_in != duel_in_out) {
        int n = duel_in_out % MANY, size = duel_in[n].size - SAID_HEAD;
        signed char ahead = duel_in[n].m.duel - duel_now;

        if (ahead > 0)
            return 0;                  /* the other side is in the next duel already */
        duel_in_out++;
        if (ahead < 0 || size > room)
            continue;
        memcpy(data, duel_in[n].m.data, size);
        return size;
    }
    return 0;
}

static void duel_take(const unsigned char *m, int size)
{
    unsigned int number;

    if (!pdp || size <= SAID_HEAD || size > (int)sizeof(Said))
        return;
    memcpy(&number, m + 4, 4);
    if (number != duel_in_in || duel_in_in - duel_in_out >= MANY)
        return;                        /* one before it is missing, or it is here already, or there is no room: it comes again */
    duel_in[number % MANY].size = size;
    memcpy(&duel_in[number % MANY].m, m, size);
    duel_in_in++;
}

static void event(int e, void *opt, int size)
{
    unsigned char mac[6];

    mac_of(3 - me, mac);
    if (match.on && match.handler != 0)
        match.handler(1, e, mac, size, opt);
}

static void keep_record(const unsigned char *data, int size)
{
    Packet *last = rec_in != rec_out ? &records[(rec_in - 1) % MANY] : 0, *p;

    if (!pdp || size > ROOM)
        return;
    if (last != 0 && replaces(last->data, last->size, data, size))
        p = last;
    else if (rec_in - rec_out < MANY)
        p = &records[rec_in++ % MANY];
    else
        return;
    p->size = size;
    memcpy(p->data, data, size);
}

static void take(unsigned char *m, int size)
{
    unsigned char *data = m + 1;

    size--;
    switch (m[0]) {
    case M_HELLO:
        if (match.mode == 2 && match.with == 0)
            event(E_HELLO, data, size);
        break;
    case M_REQUEST:
        if (match.mode == 1) {
            match.with = 1;
            event(E_REQUEST, data, size);
        }
        break;
    case M_ACCEPT:
        if (match.mode == 2 && match.with == 1) {
            match.with = 2;
            event(E_ACCEPT, data, size);
            event(E_ESTABLISHED, 0, 0);
            say(M_ESTABLISHED, 0, 0);
        }
        break;
    case M_ESTABLISHED:
        if (match.mode == 1) {
            match.with = 2;
            event(E_ESTABLISHED, 0, 0);
        }
        break;
    case M_DENY:
    case M_CANCEL:
    case M_LEAVE:
    case M_BYE:
        if (match.with != 0 || m[0] == M_BYE) {
            match.with = 0;
            event(m[0] == M_DENY ? E_DENY : m[0] == M_CANCEL ? E_CANCEL : m[0] == M_LEAVE ? E_LEAVE : E_BYE, data, size);
        }
        break;
    case M_CONNECT:
        if (ptp.listens) {
            ptp.wants = 1;
            say(M_CONNECTED, 0, 0);
        } else {
            say(M_REFUSED, 0, 0);
        }
        break;
    case M_CONNECTED:
        if (ptp.state == 2)
            ptp.state = 3;
        break;
    case M_REFUSED:
        ptp.refused = ptp.state == 2;
        break;
    case M_DATA:
        if (ptp.listens) {
            ptp.got.size = size;
            memcpy(ptp.got.data, data, size);
        }
        break;
    case M_RECORD:
        keep_record(data, size);
        break;
    case M_DUEL:
        duel_take(m, size + 1);
        break;
    case M_HEARD:
        if (size == 4) {
            unsigned int number;

            memcpy(&number, data, 4);
            duel_heard(number);
        }
        break;
    }
}

/* What has come since the last time; the host's hello. Only the game's threads come here, one at a time (platform/pc/kernel.c). */
void host_adhoc_step(void)
{
    static int inside;
    static Packet p;

    if (inside)
        return;
    inside = 1;
    for (;;) {
        int there = 0;

        hold();
        if (come_in != come_out) {
            Packet *from = &come[come_out++ % MANY];

            p.size = from->size;
            memcpy(p.data, from->data, from->size);
            there = 1;
        }
        let_go();
        if (!there)
            break;
        take(p.data, p.size);
    }
    duel_flush();
    duel_tell();
    if (match.on && match.mode == 1 && sceKernelGetSystemTimeWide() - match.said > 500000) {
        match.said = sceKernelGetSystemTimeWide();
        say(M_HELLO, match.opt, match.opt_size);
    }
    inside = 0;
}

static int adhoc_thread(unsigned int size, void *arg)
{
    (void)size;
    (void)arg;
    for (;;) {
        if (ctl_on)
            host_adhoc_step();
        sceKernelDelayThread(ctl_on ? 10000 : 200000);
    }
    return 0;
}

/* ---- the firmware ---- */
int sceNetInit(int pool, int prio, int stack, int intr_prio, int intr_stack) { return 0; }
int sceNetTerm(void) { return 0; }
int sceNetAdhocInit(void) { return 0; }
int sceNetAdhocTerm(void) { return 0; }
int sceWlanGetEtherAddr(unsigned char *mac) { mac_of(me, mac); return 0; }
int sceNetGetLocalEtherAddr(unsigned char *mac) { mac_of(me, mac); return 0; }

int sceNetEtherNtostr(unsigned char *mac, char *out)
{
    static const char digit[] = "0123456789abcdef";
    int i;

    for (i = 0; i < 6; i++) {
        *out++ = digit[mac[i] >> 4];
        *out++ = digit[mac[i] & 15];
        *out++ = i < 5 ? ':' : 0;
    }
    return 0;
}

int sceNetAdhocctlInit(int stack, int prio, void *product)
{
    int t;

    ctl_on = 1;
    group_state = 0;
    if (!thread_on) {
        t = sceKernelCreateThread("adhoc_link", adhoc_thread, 0x30, 0x4000, 0, 0);
        if (t < 0)
            return t;
        thread_on = 1;
        sceKernelStartThread(t, 0, 0);
    }
    return 0;
}

int sceNetAdhocctlTerm(void) { ctl_on = 0; wanted = 0; group_state = 0; return 0; }

int sceNetAdhocctlAddHandler(void (*handler)(int, int, void *), void *arg)
{
    ctl_handler = handler;
    ctl_arg = arg;
    return 1;
}

int sceNetAdhocctlDelHandler(int id) { ctl_handler = 0; return 0; }

static int ctl_event(int e)
{
    if (ctl_handler != 0)
        ctl_handler(e, 0, ctl_arg);
    return 0;
}

int sceNetAdhocctlScan(void) { return ctl_event(3); }
int sceNetAdhocctlDisconnect(void) { group_state = 0; return ctl_event(2); }
int sceNetAdhocctlGetState(int *state) { *state = group_state; return 0; }
int sceNetAdhocctlGetNameByAddr(unsigned char *mac, void *name) { memcpy(name, "Player", 7); return 0; }
int sceNetAdhocctlGetParameter(void *param) { return NO_ENTRY; }

/* The other player is there as long as the link is: struct SceNetAdhocctlPeerInfo of net_main.c, the time at its end. */
int sceNetAdhocctlGetPeerInfo(unsigned char *mac, int size, void *info)
{
    long long now = sceKernelGetSystemTimeWide();

    if (me == 0)
        return NO_ENTRY;
    memset(info, 0, size);
    memcpy((char *)info + 144, &now, sizeof now);
    return 0;
}

int sceNetAdhocMatchingInit(int size) { return 0; }
int sceNetAdhocMatchingTerm(void) { return 0; }

int sceNetAdhocMatchingCreate(int mode, int most, unsigned short port, int size, unsigned int hello, unsigned int ping, int tries, unsigned int again, void *handler)
{
    memset(&match, 0, sizeof match);
    match.mode = mode;
    match.handler = handler;
    return 1;
}

int sceNetAdhocMatchingSetHelloOpt(int id, int size, void *opt)
{
    if (size < 0 || size > (int)sizeof match.opt)
        return BAD_ID;
    match.opt_size = size;
    memcpy(match.opt, opt, size);
    match.said = 0;
    return 0;
}

int sceNetAdhocMatchingStart(int id, int prio, int stack, int intr_prio, int intr_stack, int size, void *opt)
{
    match.on = 1;
    return sceNetAdhocMatchingSetHelloOpt(id, size, opt);
}

int sceNetAdhocMatchingStop(int id)
{
    if (match.on)
        say(M_BYE, 0, 0);
    match.on = 0;
    match.with = 0;
    return 0;
}

int sceNetAdhocMatchingDelete(int id) { memset(&match, 0, sizeof match); return 0; }

int sceNetAdhocMatchingSelectTarget(int id, unsigned char *mac, int size, void *opt)
{
    if (!match.on)
        return BAD_ID;
    if (match.mode == 2)
        match.with = 1;
    return say(match.mode == 1 ? M_ACCEPT : M_REQUEST, opt, size) < 0 ? NO_ENTRY : 0;
}

int sceNetAdhocMatchingCancelTargetWithOpt(int id, unsigned char *mac, int size, void *opt)
{
    int had = match.with;

    match.with = 0;
    say(match.mode == 1 ? (had == 2 ? M_BYE : M_DENY) : (had == 2 ? M_LEAVE : M_CANCEL), opt, size);
    return 0;
}

int sceNetAdhocPtpListen(unsigned char *mac, unsigned short port, unsigned int size, unsigned int delay, int count, int queue, int flag)
{
    memset(&ptp, 0, sizeof ptp);
    ptp.listens = 1;
    return 1;
}

int sceNetAdhocPtpOpen(unsigned char *mac, unsigned short port, unsigned char *to, unsigned short to_port, unsigned int size, unsigned int delay, int count, int flag)
{
    memset(&ptp, 0, sizeof ptp);
    ptp.state = 1;
    return 2;
}

int sceNetAdhocPtpConnect(int id, unsigned int timeout, int nonblock)
{
    host_adhoc_step();
    if (ptp.refused)
        return REFUSED;
    if (ptp.state == 1) {
        ptp.state = 2;
        say(M_CONNECT, 0, 0);
    }
    return ptp.state == 3 ? 0 : WOULD_BLOCK;
}

int sceNetAdhocPtpAccept(int id, unsigned char *mac, unsigned short *port, unsigned int timeout, int nonblock)
{
    host_adhoc_step();
    if (!ptp.wants)
        return WOULD_BLOCK;
    ptp.wants = 0;
    mac_of(3 - me, mac);
    return 3;
}

int sceNetAdhocPtpSend(int id, void *data, int *size, unsigned int timeout, int nonblock) { return say(M_DATA, data, *size) < 0 ? NO_ENTRY : 0; }

int sceNetAdhocPtpRecv(int id, void *data, int *size, unsigned int timeout, int nonblock)
{
    host_adhoc_step();
    if (ptp.got.size == 0)
        return WOULD_BLOCK;
    if (*size > ptp.got.size)
        *size = ptp.got.size;
    memcpy(data, ptp.got.data, *size);
    ptp.got.size = 0;
    return 0;
}

int sceNetAdhocPtpFlush(int id, unsigned int timeout, int nonblock) { return 0; }

int sceNetAdhocPtpClose(int id, int flag)
{
    if (id != 3)                       /* the accepted one closes with the listener */
        memset(&ptp, 0, sizeof ptp);
    return 0;
}

int sceNetAdhocPdpCreate(unsigned char *mac, unsigned short port, unsigned int size, int flag)
{
    pdp = 1;
    rec_in = rec_out = 0;
    duel_out_in = duel_out_out = duel_out_kept = duel_in_in = duel_in_out = heard_told = 0;
    heard_before = ~0u;
    duel_now = 0;
    last_size = -1;
    return 1;
}

int sceNetAdhocPdpDelete(int id, int flag) { pdp = 0; return 0; }

int sceNetAdhocPdpSend(int id, unsigned char *mac, unsigned short port, void *data, int size, unsigned int timeout, int nonblock)
{
    /* the same record goes again in every frame; the link loses nothing, so four times a second will do for the clock in it */
    if (size == last_size && size > 4 && memcmp((char *)data + 4, last_sent + 4, size - 4) == 0 && (size < 0x100 || memcmp(data, last_sent, 4) == 0) && ++last_skipped < 15)
        return 0;
    if (size > ROOM - 1 || say(M_RECORD, data, size) < 0)
        return 0;
    last_size = size;
    last_skipped = 0;
    memcpy(last_sent, data, size);
    return 0;
}

int sceNetAdhocPdpRecv(int id, unsigned char *mac, unsigned short *port, void *data, int *size, unsigned int timeout, int nonblock)
{
    static int step;                   /* a step has been given in this frame: the game asks until there is nothing more */
    Packet *p;

    host_adhoc_step();
    if (step) {
        step = 0;
        return WOULD_BLOCK;
    }
    if (rec_in == rec_out)
        return WOULD_BLOCK;
    p = &records[rec_out % MANY];
    step = of_step(p->data, p->size);
    mac_of(3 - me, mac);
    *port = 0x315;
    if (*size > p->size)
        *size = p->size;
    memcpy(data, p->data, *size);
    rec_out++;
    return 0;
}

/* ---- the network dialog: action 2 looks for others, 4 and 5 make or join the group of a game ---- */
int sceUtilityNetconfInitStart(void *p)
{
    conf = p;
    conf_action = *(int *)(conf + 0x30);
    conf_status = 1;
    return 0;
}

int sceUtilityNetconfGetStatus(void)
{
    if (conf_status == 1) {
        conf_status = 2;
        return 1;
    }
    if (conf_status == 2) {
        wanted = conf_action == 2 && me == 0 && !cancelled && host_link_out != 0;
        if (!wanted) {
            *(int *)(conf + 0x1C) = me != 0 ? 0 : 1;   /* 1: the player went back */
            if (me != 0) {
                group_state = 1;
                ctl_event(1);
            }
            cancelled = 0;
            conf_status = 3;
        }
        return 2;
    }
    if (conf_status == 4) {
        conf_status = 0;
        return 4;
    }
    return conf_status;
}

int sceUtilityNetconfUpdate(int n) { return 0; }
int sceUtilityNetconfShutdownStart(void) { conf_status = 4; return 0; }
