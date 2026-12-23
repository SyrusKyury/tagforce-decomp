/* Where an event comes from, for the cards of the player: which card did it, whose, why, from where, and how a monster was Summoned. Part of
   host_effects.h. The game's own events carry only a part of this, so it is written down at the moment a card moves, by instance. */

enum { HOST_BY_EFFECT = 1, HOST_BY_COST = 2, HOST_BY_TRIBUTE = 4, HOST_BY_MATERIAL = 8, HOST_BY_COMBAT = 16 };
enum { HOST_HOW_NORMAL = 1, HOST_HOW_TRIBUTE = 2, HOST_HOW_FLIP = 4, HOST_HOW_SPECIAL = 8, HOST_HOW_FUSION = 16, HOST_HOW_RITUAL = 32 };
enum { HOST_EVENT_DRAW = 1, HOST_EVENT_GAIN, HOST_EVENT_DAMAGE };

typedef struct HostCause {
    unsigned short id, uid;            /* the card that did it, 0 for a rule of the game */
    unsigned char p;                   /* whose */
    unsigned char why;                 /* HOST_BY_*, more than one can be true */
    unsigned char from;                /* HOST_ZONE_* */
    unsigned char how;                 /* HOST_HOW_* */
} HostCause;
#define HOST_UIDS 512
static HostCause host_moves[HOST_UIDS];                          /* the last time the card went away from somewhere */
static HostCause host_comes[HOST_UIDS];                          /* the last time it was Summoned */
static HostCause host_now;                                       /* the effect that is being paid for or resolves; it stays until another one, or a rule */

void host_acts(void *act, int pays)
{
    DuelAct *a = act;

    host_now.id = host_now.uid = host_now.p = host_now.why = 0;
    if (a != 0 && a->id != 0) {
        host_now.id = duel.list[a->uid].id != 0 ? duel.list[a->uid].id : a->id;
        host_now.uid = a->uid;
        host_now.p = a->player ^ a->opp;
        host_now.why = pays ? HOST_BY_COST : HOST_BY_EFFECT;
    }
}

static int host_zone_bit(int zone)
{
    return zone <= 4 ? HOST_ZONE_MONSTER : zone <= 10 ? HOST_ZONE_SPELL_TRAP : zone == 0xB ? HOST_ZONE_HAND : zone == 0xD ? HOST_ZONE_DECK :
           zone == 0xE ? HOST_ZONE_GRAVEYARD : zone == 0xF ? HOST_ZONE_BANISHED : zone == 0xC ? HOST_ZONE_EXTRA : 0;
}

/* ---- the events of other cards and of the players. Each card on the field that waits for one is asked. */
#define HOST_EVENTS_MAX 12             /* for each card in a turn: two cards that answer each other would go on for ever */
static unsigned char host_told[HOST_UIDS];
static int host_told_turn;

static void host_tell(int kind, int not, unsigned int ev)
{
    int i, z;

    if (host_told_turn != (int)duel.turn) {
        duel_bzero(host_told, sizeof host_told);
        host_told_turn = duel.turn;
    }
    for (i = 0; i < 2; i++) {
        for (z = 0; z <= 10; z++) {
            unsigned int q = duel.turn_player ^ i;
            DuelSlot *s = &duel.players[q & 1].field[z];
            int uid = CARD_UID(s->card);

            if (s->card.id == 0 || uid == not || !SLOT_ACTIVE(s) || (duel.zone_off >> (z + (q & 1) * 16) & 1) || (z > 4 && card_is_monster(s->card.id)) ||
                host_card_program_nth(s->card.id, kind, 0) == 0 || host_told[uid] >= HOST_EVENTS_MAX) {
                continue;
            }
            if (duel_0884F30C((q & 1) << 31 | (unsigned int)kind << 25 | 1 << 21 | z << 16 | s->card.id, uid, ev) != 0) {
                host_told[uid]++;
            }
        }
    }
}

#define HOST_GONE_DESTROYED (1 << 10)
#define HOST_GONE_GRAVE (1 << 11)
#define HOST_GONE_BANISHED (1 << 12)
static void host_tell_gone(int uid, unsigned int p, int to, int destroyed)
{
    if (destroyed || to == 0xE || to == 0xF) {
        host_tell(HOST_MOMENT_GONE, uid, uid | (p & 1) << 9 | (destroyed ? HOST_GONE_DESTROYED : 0) | (to == 0xE ? HOST_GONE_GRAVE : 0) | (to == 0xF ? HOST_GONE_BANISHED : 0));
    }
}

void host_player_event(int what, unsigned int p, int n)
{
    if (n > 0) {
        host_tell(HOST_MOMENT_PLAYER, host_now.uid != 0 ? host_now.uid : -1, what | (p & 1) << 9);
    }
}

void host_attack_declared(unsigned int p, int uid)
{
    host_acts(0, 0);                               /* a battle: no effect does what happens in it */
    host_tell(HOST_MOMENT_ATTACKER, uid, uid | (p & 1) << 9);
}

static int host_is_token(int id);

/* A card that was not on the field goes somewhere (duel_cmd). flags: those of the game, 0x10 and 0x20 for a Fusion Material. */
void host_moved(unsigned int p, int uid, int from, int to, unsigned int flags)
{
    HostCause *c = &host_moves[uid & (HOST_UIDS - 1)];

    if (from < 0xB || from > 0xF || to < 0xB || from == to) {
        return;
    }
    *c = host_now;
    if (flags & 0x30) {
        c->why |= HOST_BY_MATERIAL;
    }
    c->from = host_zone_bit(from);
    host_tell_gone(uid, p, to, 0);
}

/* A card leaves the field. cause: the number the game gives, flags: 0x1000 a Tribute; combat: it was in the battle that destroys it. */
void host_left(unsigned int p, int z, int uid, int to, int cause, unsigned int flags, int destroyed, int combat, int by_opponent)
{
    HostCause *c = &host_moves[uid & (HOST_UIDS - 1)];
    int other;

    *c = host_now;
    if (combat && destroyed) {
        other = duel_special.act[0].uid == uid ? duel_special.act[1].uid : duel_special.act[0].uid;
        c->uid = other;
        c->id = other > 1 && other < HOST_UIDS ? duel.list[other].id : 0;
        c->p = 1 - p;
        c->why = HOST_BY_COMBAT;
    } else if (c->id == 0 && cause != 0) {
        c->id = cause;
        c->p = by_opponent ? 1 - p : p;
        c->why = HOST_BY_EFFECT;
    }
    if (flags & 0x1000) {
        c->why |= HOST_BY_TRIBUTE;
    }
    if (flags & 0x30) {
        c->why |= HOST_BY_MATERIAL;
    }
    c->from = host_zone_bit(z);
    if (!host_is_token(duel.list[uid].id) || destroyed) {
        host_tell_gone(uid, p, host_is_token(duel.list[uid].id) ? 0 : to, destroyed);
    }
}

/* A Summon begins. mode: 1 from the hand by the rule, 2 a flip, 3 a Special Summon; proper: it is what the monster asks for. */
void host_summoned(int uid, int id, int mode, int tributes, int proper)
{
    HostCause *c = &host_comes[uid & (HOST_UIDS - 1)];
    unsigned int at = duel_card_locate(uid);
    int icon = card_get_attribute_icon(id);

    if (mode != 3) {
        host_acts(0, 0);
    }
    *c = host_now;
    c->from = host_zone_bit((unsigned short)at >> 8 & 0xFF);
    c->how = mode == 1 ? (tributes ? HOST_HOW_TRIBUTE : HOST_HOW_NORMAL) : mode == 2 ? HOST_HOW_FLIP :
             HOST_HOW_SPECIAL | (proper && icon == 3 ? HOST_HOW_FUSION : 0) | (proper && icon == 2 ? HOST_HOW_RITUAL : 0);
}

/* The card an effect is about: what attacks, was Summoned, resolved, went away; for what happened to the card itself, the card that did it. */
static int host_culprit(DuelAct *a, int when, HostRef *r)
{
    int uid = 0;

    switch (when) {
    case HOST_WHEN_SPELL:
        uid = (unsigned int)a->idx >> 16;
        return host_find_uid(uid, r) && r->zone >= 5 && r->zone <= 10;
    case HOST_WHEN_THEY_ATTACK:
        return host_find_uid(duel_special.uid, r) && r->zone <= 4;
    case HOST_WHEN_THEY_SUMMON:
    case HOST_WHEN_WATCH_SUMMON:
        return host_find_uid(a->x.s_uid, r) && r->zone <= 4;
    case HOST_WHEN_DESTROYS:
        uid = a->x.s_uid;
        break;
    case HOST_WHEN_TARGETED:
        uid = a->idx & 0x1FF;
        break;
    case HOST_WHEN_OTHER_DESTROYED:
    case HOST_WHEN_OTHER_SENT:
    case HOST_WHEN_OTHER_BANISHED:
    case HOST_WHEN_OTHER_ATTACKS:
        uid = a->idx & 0x1FF;
        break;
    case HOST_WHEN_DESTROYED_BATTLE:
    case HOST_WHEN_DESTROYED:
    case HOST_WHEN_DESTROYED_EFFECT:
    case HOST_WHEN_TO_GRAVEYARD:
    case HOST_WHEN_LEAVES:
    case HOST_WHEN_BANISHED:
    case HOST_WHEN_DISCARDED:
    case HOST_WHEN_MILLED:
        uid = host_moves[a->uid].uid;
        if (uid == a->uid) {
            return 0;
        }
        break;
    }
    return uid > 1 && host_find_uid(uid, r);
}

static int host_filter_set(const unsigned char *f)
{
    int i;

    for (i = 0; i < HOST_FILTER_BYTES && f[i] == 0; i++) {
    }
    return i < HOST_FILTER_BYTES && !host_filter_any(f);
}

static int host_uid_fits(int uid, const unsigned char *f, unsigned int p)
{
    HostRef r;
    int ok;

    if (!host_filter_set(f)) {
        return 1;
    }
    if (uid <= 1 || !host_find_uid(uid, &r)) {
        return 0;
    }
    host_seen = 1;
    ok = host_filter(f, &r, p, 1);
    host_seen = 0;
    return ok;
}

/* Bytes 86 to 89 of program g: whose card did it (1 its player's, 2 the opponent's), why, from where, how. */
static int host_cause_fits(const HostCause *c, unsigned int p, const unsigned char *g)
{
    return (g[86] == 0 || (c->why != 0 && (c->p == p) == (g[86] == 1))) && (g[87] == 0 || (c->why & g[87])) && (g[88] == 0 || (c->from & g[88])) &&
           (g[89] == 0 || (c->how & g[89]));
}

/* The event is what program g asks for: byte 66 has the filter of the card that did it, or of the other card the event is about. */
static int host_cause_ok(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g)
{
    const HostCause *c;
    HostRef r;
    int uid, side;

    switch (g[0]) {
    case HOST_WHEN_DESTROYED_BATTLE:
    case HOST_WHEN_DESTROYED:
    case HOST_WHEN_DESTROYED_EFFECT:
    case HOST_WHEN_TO_GRAVEYARD:
    case HOST_WHEN_LEAVES:
    case HOST_WHEN_BANISHED:
    case HOST_WHEN_DISCARDED:
    case HOST_WHEN_MILLED:
        c = &host_moves[a->uid];
        return host_cause_fits(c, p, g) && host_uid_fits(c->uid, g + 66, p);
    case HOST_WHEN_NORMAL_SUMMON:
    case HOST_WHEN_SUMMON:
        c = &host_comes[a->uid];
        return host_cause_fits(c, p, g) && host_uid_fits(c->uid, g + 66, p);
    case HOST_WHEN_THEY_SUMMON:
    case HOST_WHEN_THEY_TRY:
    case HOST_WHEN_WATCH_SUMMON:
        return host_cause_fits(&host_comes[a->x.s_uid], p, g) && host_uid_fits(a->x.s_uid, g + 66, p);
    case HOST_WHEN_THEY_ACTIVATE:
        return b == 0 || host_uid_fits(b->uid, g + 66, p);
    case HOST_WHEN_SPELL:
        return host_uid_fits((unsigned int)a->idx >> 16, g + 66, p);
    case HOST_WHEN_TARGETED:
        return (g[86] == 0 || (host_find_uid(a->idx & 0x1FF, &r) && (r.p == p) == (g[86] == 1))) && host_uid_fits(a->idx & 0x1FF, g + 66, p);
    case HOST_WHEN_DESTROYS:
        return host_uid_fits(a->x.s_uid, g + 66, p);
    case HOST_WHEN_OTHER_DESTROYED:
    case HOST_WHEN_OTHER_SENT:
    case HOST_WHEN_OTHER_BANISHED:
    case HOST_WHEN_OTHER_ATTACKS:
        uid = a->idx & 0x1FF;
        if (g[0] != HOST_WHEN_OTHER_ATTACKS &&
            (!(a->idx & (g[0] == HOST_WHEN_OTHER_DESTROYED ? HOST_GONE_DESTROYED : g[0] == HOST_WHEN_OTHER_SENT ? HOST_GONE_GRAVE : HOST_GONE_BANISHED)) ||
             !host_cause_fits(&host_moves[uid], p, g))) {
            return 0;
        }
        side = (a->idx >> 9 & 1) == (int)p ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT;
        return (g[60] == HOST_SIDE_BOTH || g[60] == side) && host_uid_fits(uid, g + 66, p);
    case HOST_WHEN_PLAYER_DRAWS:
    case HOST_WHEN_PLAYER_GAINS:
    case HOST_WHEN_PLAYER_DAMAGED:
        side = (a->idx >> 9 & 1) == (int)p ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT;
        return (a->idx & 0xFF) == g[0] - HOST_WHEN_PLAYER_DRAWS + HOST_EVENT_DRAW && (g[60] == HOST_SIDE_BOTH || g[60] == side);
    }
    return 1;
}
