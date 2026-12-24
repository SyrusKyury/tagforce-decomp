/* What has happened in the duel, for conditions such as "if this card attacked this turn". Part of host_effects.h. The game keeps no such
   record, so each thing is written down when it happens: which card, whose it was then, in which turn. */

typedef struct HostDeed {
    unsigned short turn, uid, id;      /* uid 0: a player */
    unsigned short n;                  /* points; 1 for a card */
    unsigned char what;                /* HOST_DID_* */
    unsigned char p;
} HostDeed;
#define HOST_DEEDS 2048
static HostDeed host_deeds[HOST_DEEDS];
static int host_n_deeds;

void host_duel_starts(void)
{
    host_n_deeds = 0;
}

static void host_did_n(int what, unsigned int p, int uid, int n)
{
    HostDeed *d;
    int i;

    if (host_n_deeds == HOST_DEEDS) {              /* a very long duel: the older half is forgotten */
        host_n_deeds = HOST_DEEDS / 2;
        for (i = 0; i < host_n_deeds; i++) {
            host_deeds[i] = host_deeds[i + HOST_DEEDS / 2];
        }
    }
    d = &host_deeds[host_n_deeds++];
    d->turn = duel.turn;
    d->uid = uid;
    d->id = uid > 1 && uid < HOST_UIDS ? duel.list[uid].id : 0;
    d->n = n > 0xFFFF ? 0xFFFF : n;
    d->what = what;
    d->p = p & 1;
}

void host_did(int what, unsigned int p, int uid)
{
    if (uid > 1) {
        host_did_n(what, p, uid, 1);
    }
}

void host_player_did(int what, unsigned int p, int n)
{
    if (n > 0) {
        host_did_n(what, p, 0, n);
    }
}

/* The card of d is what the filter says: as it is now, or as it is printed when it is nowhere any more (a Token). */
static int host_deed_fits(int uid, const HostDeed *d, const unsigned char *f, unsigned int p)
{
    HostRef r;
    int ok;

    if (host_filter_any(f) || !host_filter_set(f)) {
        return 1;
    }
    if (!host_find_uid(d->uid, &r) || host_ref_card(&r)->id != d->id) {
        host_ghost.id = d->id;
        r.p = d->p;
        r.zone = HOST_GHOST;
        r.i = 0;
        r.uid = d->uid;
    }
    host_seen = 1;
    ok = host_filter_of(uid, f, &r, p);
    host_seen = 0;
    return ok;
}

/* How often, or for how many points, what condition c asks about has happened: byte 1 who (HOST_SIDE_*, or 3 the card itself), 6 what, 7 when. */
static int host_deeds_of(DuelAct *a, unsigned int p, const unsigned char *c)
{
    int i, n = 0;

    for (i = host_n_deeds - 1; i >= 0; i--) {
        const HostDeed *d = &host_deeds[i];

        if (d->turn > (int)duel.turn || (c[7] == HOST_IN_TURN && d->turn != (int)duel.turn) || (c[7] == HOST_IN_LAST_TURN && d->turn + 1 < (int)duel.turn)) {
            break;
        }
        if (c[7] == HOST_IN_LAST_TURN && d->turn == (int)duel.turn) {
            continue;
        }
        if (d->what == c[6] && (c[1] == 3 ? d->uid == a->uid : c[1] == HOST_SIDE_BOTH || (d->p == (p & 1)) == (c[1] == HOST_SIDE_SELF)) &&
            !((c[16 + 7] & 16) && d->uid == a->uid) && (c[1] == 3 || d->uid == 0 || host_deed_fits(a->uid, d, c + 16, p))) {
            n += d->n;
        }
        if (c[7] == HOST_IN_STAY && c[1] == 3 && d->uid == a->uid && (d->what == HOST_DID_NORMAL_SUMMONED || d->what == HOST_DID_SPECIAL_SUMMONED)) {
            break;                                 /* before that it was somewhere else */
        }
    }
    return n;
}
