/* What has happened in the duel, for conditions such as "if this card attacked this turn". Part of host_effects.h. The game keeps no such
   record, so each thing is written down when it happens: which card, whose it was then, in which turn. */

typedef struct HostDeed {
    unsigned short turn, uid, id;      /* uid 0: a player */
    unsigned short n;                  /* points; 1 for a card */
    unsigned char what;                /* HOST_DID_* */
    unsigned char p;
    HostCause cause;
} HostDeed;
#define HOST_DEEDS 2048
static HostDeed host_deeds[HOST_DEEDS];
static int host_n_deeds;

static int host_told_phase, host_drawn_turn;       /* host_phase; the turn in which an effect took the place of the draw, + 1 */
void host_think_starts(void);
void host_duel_starts(void)
{
    host_n_deeds = 0;
    host_n_used = host_used_open = 0;
    host_told_phase = host_drawn_turn = 0;
    host_links_start();
    host_counts_start();
    host_names_start();
    host_blocks_start();
    host_copies_start();
    host_given_start();
    duel_bzero(host_thrown, sizeof host_thrown);
    host_gemini_start();
    host_show_start();
    host_think_starts();
}

static void host_did_n(int what, unsigned int p, int uid, int n, const HostCause *c)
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
    d->cause = *c;
}

static void host_did_by(int what, unsigned int p, int uid, const HostCause *c)
{
    if (uid > 1) {
        host_did_n(what, p, uid, 1, c);
    }
}

void host_did(int what, unsigned int p, int uid)
{
    int at = uid & (HOST_UIDS - 1);

    host_did_by(what, p, uid, what >= HOST_DID_NORMAL_SUMMONED && what <= HOST_DID_SPECIAL_SUMMONED ? &host_comes[at] :
                (what >= HOST_DID_WAS_DESTROYED && what <= HOST_DID_TO_HAND) || what == HOST_DID_TO_DECK ? &host_moves[at] : &host_now);
}

void host_player_did(int what, unsigned int p, int n)
{
    if (n > 0) {
        host_did_n(what, p, 0, n, &host_now);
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
            !((c[16 + 7] & 16) && d->uid == a->uid) && (c[1] == 3 || d->uid == 0 || host_deed_fits(a->uid, d, c + 16, p)) &&
            host_cause_fits(a, p, &d->cause, c + 36, c[40], c + 44, c + 64, 0)) {
            n += d->n;
        }
        if (c[7] == HOST_IN_STAY && c[1] == 3 && d->uid == a->uid && (d->what == HOST_DID_NORMAL_SUMMONED || d->what == HOST_DID_SPECIAL_SUMMONED)) {
            break;                                 /* before that it was somewhere else */
        }
    }
    return n;
}

/* What has happened to card r, for a filter: HOST_WAS_*. Without "this turn" it is what brought the card to where it is now. */
static int host_was(const unsigned char *f, const HostRef *r)
{
    int was = HOST_WAS(f), i, what, uid = r->uid, field = r->zone <= 4;
    const HostCause *come = &host_comes[uid & (HOST_UIDS - 1)];

    switch (was) {
    case HOST_WAS_LINKED:
        return host_linked(host_asker.uid, uid);
    case HOST_WAS_EQUIPPED:
        for (i = 0; field && i < 10; i++) {
            if (duel.players[i / 5].field[5 + i % 5].card.id != 0 && duel_slot_e1854(i / 5, 5 + i % 5) == ((r->p & 1) | (unsigned int)r->zone << 8)) {
                return 1;
            }
        }
        return 0;
    case HOST_WAS_COUNTERS:
        return host_counters_of(r, HOST_FILTER_COUNTER(f)) >= HOST_FILTER_COUNTS(f);
    case HOST_WAS_SPECIAL:
    case HOST_WAS_NORMAL:
    case HOST_WAS_TRIBUTE_SUMMONED:
    case HOST_WAS_FLIPPED:
        if (field && !(f[7] & (HOST_WAS_THIS_TURN | HOST_WAS_BY_THIS))) {
            return (come->how & (was == HOST_WAS_SPECIAL ? HOST_HOW_SPECIAL : was == HOST_WAS_NORMAL ? HOST_HOW_NORMAL | HOST_HOW_TRIBUTE : was == HOST_WAS_FLIPPED ? HOST_HOW_FLIP : HOST_HOW_TRIBUTE)) != 0;
        }
        break;
    }
    what = was <= HOST_WAS_DESTROYED ? HOST_DID_WAS_DESTROYED : was == HOST_WAS_SENT ? HOST_DID_SENT : was == HOST_WAS_SPECIAL ? HOST_DID_SPECIAL_SUMMONED :
           was == HOST_WAS_NORMAL || was == HOST_WAS_TRIBUTE_SUMMONED ? HOST_DID_NORMAL_SUMMONED : was == HOST_WAS_FLIPPED ? HOST_DID_FLIP_SUMMONED : was == HOST_WAS_ATTACKED ? HOST_DID_ATTACKED :
           was == HOST_WAS_BANISHED ? HOST_DID_WAS_BANISHED : was == HOST_WAS_TRIBUTED ? HOST_DID_TRIBUTED : HOST_DID_DISCARDED;
    for (i = host_n_deeds - 1; i >= 0; i--) {
        const HostDeed *d = &host_deeds[i];

        if ((f[7] & HOST_WAS_THIS_TURN) && d->turn != (int)duel.turn) {
            break;
        }
        if (d->uid != uid) {
            continue;
        }
        if (d->what == what && (was != HOST_WAS_DESTROYED_BATTLE || (d->cause.why & HOST_BY_COMBAT)) && (was != HOST_WAS_DESTROYED_EFFECT || (d->cause.why & HOST_BY_EFFECT)) &&
            (was != HOST_WAS_TRIBUTE_SUMMONED || (d->cause.how & HOST_HOW_TRIBUTE)) && (!(f[7] & HOST_WAS_BY_THIS) || d->cause.uid == host_asker.uid)) {
            return 1;
        }
        if ((d->what >= HOST_DID_NORMAL_SUMMONED && d->what <= HOST_DID_SPECIAL_SUMMONED) || d->what == HOST_DID_TO_HAND || d->what == HOST_DID_TO_DECK) {
            break;                                 /* it has been somewhere else since */
        }
    }
    return 0;
}

/* The points the event of program g is about: the last ones of that kind. */
static int host_event_points(unsigned int p, const unsigned char *g)
{
    int i, what = g == 0 ? 0 : g[0] == HOST_WHEN_PLAYER_GAINS ? HOST_DID_GAINED : g[0] == HOST_WHEN_DAMAGE ? HOST_DID_BATTLE_DAMAGED : g[0] == HOST_WHEN_PLAYER_DAMAGED ? HOST_DID_DAMAGED : 0;

    for (i = host_n_deeds - 1; what != 0 && i >= 0; i--) {
        if (host_deeds[i].uid == 0 && host_deeds[i].what == what &&
            (g[0] == HOST_WHEN_DAMAGE ? host_deeds[i].p != (p & 1) : g[60] == HOST_SIDE_BOTH || (host_deeds[i].p == (p & 1)) == (g[60] == HOST_SIDE_SELF))) {
            return host_deeds[i].n;
        }
    }
    return 0;
}
