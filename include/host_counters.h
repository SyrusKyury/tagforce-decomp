#ifndef TFGX_HOST_COUNTERS_H
#define TFGX_HOST_COUNTERS_H
/* Counters with a name. A part of include/host_effects.h. Spell Counters and A-Counters are the game's own, with its cards and its pictures; the
   others are only here. A counter lies on a face-up card of the field; when the card leaves, how many it had is remembered until it comes back. */
#define HOST_COUNTS 160
#define HOST_A_COUNTERS 40             /* on one card: the game keeps each in an entry of its own, and has 512 for everything */
#define HOST_A_COUNTER 0x1A90          /* the card of the game its effects have in their entries */
static struct { unsigned short uid; unsigned char kind, gone; short n; } host_counts[HOST_COUNTS];
void duel_088CC594(unsigned int p, int z, int n, int id);        /* puts or removes n of them */
int duel_slot_counter_1a90(unsigned int p, int z);

static void host_uncall(int uid);      /* host_names.h */
static void host_names_start(void);
static void host_gemini_leaves(int uid);        /* host_gemini.h */
static void host_gemini_comes(int uid);
static void host_gemini_start(void);
static int host_leaving;               /* this card is on its way out: what it had is asked for */
static void host_counts_start(void) { duel_bzero(host_counts, sizeof host_counts); }

static int host_count_at(int uid, int kind, int gone)
{
    int i;

    for (i = 0; i < HOST_COUNTS && uid != 0; i++) {
        if (host_counts[i].uid == uid && host_counts[i].kind == kind && host_counts[i].gone == gone && host_counts[i].n != 0) {
            return i;
        }
    }
    return -1;
}

static void host_count_set(int uid, int kind, int gone, int n)
{
    int i = host_count_at(uid, kind, gone);

    for (; i < 0 && n > 0;) {
        static int next;               /* the oldest one makes room */

        for (i = 0; i < HOST_COUNTS && host_counts[i].n != 0; i++) {
        }
        i = i < HOST_COUNTS ? i : next++ % HOST_COUNTS;
    }
    if (i >= 0) {
        host_counts[i].uid = uid;
        host_counts[i].kind = kind;
        host_counts[i].gone = gone;
        host_counts[i].n = n < 0 ? 0 : n > 999 ? 999 : n;
    }
}

/* How many counters of a kind are on the card in zone z of p; HOST_COUNTER_ANY: all together. */
static int host_counters_on(unsigned int p, int z, int kind)
{
    const DuelSlot *s = &duel.players[p & 1].field[z];
    int i, n = 0;

    if (z > 10 || s->card.id == 0 || s->faceup == 0) {
        return 0;
    }
    if (kind == HOST_COUNTER_SPELL || kind == HOST_COUNTER_ANY) {
        n += duel_slot_e68a0(p, z);
    }
    if (kind == HOST_COUNTER_A || kind == HOST_COUNTER_ANY) {
        n += duel_slot_counter_1a90(p, z);
    }
    for (i = 0; i < HOST_COUNTS; i++) {
        if (host_counts[i].n != 0 && !host_counts[i].gone && host_counts[i].uid == CARD_UID(s->card) && (host_counts[i].kind == kind || kind == HOST_COUNTER_ANY)) {
            n += host_counts[i].n;
        }
    }
    return n;
}

/* For the details of a card: those that the game does not know. */
int host_named_counters(unsigned int p, int z)
{
    return z < 0 || z > 10 ? 0 : host_counters_on(p, z, HOST_COUNTER_ANY) - (duel.players[p & 1].field[z].card.id != 0 && duel.players[p & 1].field[z].faceup ? duel_slot_e68a0(p, z) + duel_slot_counter_1a90(p, z) : 0);
}

/* The same for a card anywhere: elsewhere those it had when it left the field. */
static int host_counters_of(const HostRef *r, int kind)
{
    int i, n = 0;

    if (r->zone <= 10 && r->uid != host_leaving) {
        return host_counters_on(r->p, r->zone, kind);
    }
    for (i = 0; i < HOST_COUNTS; i++) {
        if (host_counts[i].n != 0 && host_counts[i].gone && host_counts[i].uid == r->uid && (host_counts[i].kind == kind || kind == HOST_COUNTER_ANY)) {
            n += host_counts[i].n;
        }
    }
    return n;
}

/* How many more counters of a kind the card has room for. */
static int host_counters_room(unsigned int p, int z, int kind)
{
    int most = host_card_counters_max(duel.players[p & 1].field[z].card.id), had = most != 0 ? host_counters_on(p, z, kind) : 0;

    return most == 0 ? 999 : had < most ? most - had : 0;
}

/* Puts n counters of a kind on the card, or removes -n; of HOST_COUNTER_ANY only removes. Returns how many were removed. */
static int host_counters_put(unsigned int p, int z, int kind, int n)
{
    int uid = CARD_UID(duel.players[p & 1].field[z].card), k, had, left = -n;

    if (kind == HOST_COUNTER_ANY) {
        for (k = 0; k < HOST_COUNTERS && left > 0; k++) {
            left -= host_counters_put(p, z, k, -left);
        }
        return -n - left;
    }
    had = host_counters_on(p, z, kind);
    n = had + n < 0 ? -had : n;
    if (kind == HOST_COUNTER_A && n > 0 && had + n > HOST_A_COUNTERS) {
        n = had < HOST_A_COUNTERS ? HOST_A_COUNTERS - had : 0;
    }
    if (n > 0 && n > host_counters_room(p, z, kind)) {
        n = host_counters_room(p, z, kind);
    }
    if (n == 0) {
        return 0;
    }
    if (kind == HOST_COUNTER_SPELL) {
        duel_088CC284(p, z, n);
    } else if (kind == HOST_COUNTER_A) {
        duel_088CC594(p, z, n, HOST_A_COUNTER);
    } else {
        host_count_set(uid, kind, 0, had + n);
    }
    return n < 0 ? -n : 0;
}

/* Card uid of p leaves the field. */
static void host_counters_leave(int uid, unsigned int p, int z)
{
    int i, k, n[HOST_COUNTERS];

    for (k = 0; k < HOST_COUNTERS; k++) {
        n[k] = z <= 10 && (int)CARD_UID(duel.players[p & 1].field[z].card) == uid ? host_counters_on(p, z, k) : 0;
        if (n[k] == 0 && k > HOST_COUNTER_A && (i = host_count_at(uid, k, 0)) >= 0) {
            n[k] = host_counts[i].n;
        }
    }
    for (i = 0; i < HOST_COUNTS; i++) {
        if (host_counts[i].uid == uid) {
            host_counts[i].n = 0;
        }
    }
    for (k = 0; k < HOST_COUNTERS; k++) {
        host_count_set(uid, k, 1, n[k]);
    }
    host_leaving = uid;
}

/* Of the cards of a side (HOST_SIDE_*, of p): how many there are, or takes `take` of them away, first from the card that has most. */
static int host_counters_side(unsigned int p, int side, int kind, int take)
{
    int on[2][11], q, z, n = 0, bq = 0, bz = 0, some;

    for (q = 0; q < 2; q++) {
        for (z = 0; z <= 10; z++) {
            on[q][z] = side == HOST_SIDE_BOTH || side == (q == (int)(p & 1) ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT) ? host_counters_on(q, z, kind) : 0;
            n += on[q][z];
        }
    }
    while (take > 0) {                 /* the numbers of the game change a step later: they are counted here */
        for (q = 0, some = 0; q < 2; q++) {
            for (z = 0; z <= 10; z++) {
                if (on[q][z] > some) {
                    some = on[q][z];
                    bq = q;
                    bz = z;
                }
            }
        }
        if (some == 0) {
            break;
        }
        some = some < take ? some : take;
        host_counters_put(bq, bz, kind, -some);
        on[bq][bz] = 0;
        take -= some;
    }
    return n;
}
#endif
