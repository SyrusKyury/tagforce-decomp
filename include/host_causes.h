/* Where an event comes from, for the cards of the player: which card did it, whose, why, from where, and how a monster was Summoned. Part of
   host_effects.h. The game's own events carry only a part of this, so it is written down at the moment a card moves, by instance. */

enum { HOST_BY_EFFECT = 1, HOST_BY_COST = 2, HOST_BY_TRIBUTE = 4, HOST_BY_MATERIAL = 8, HOST_BY_COMBAT = 16, HOST_BY_RULE = 32 /* none of these: a player does it, by the rules */ };
enum { HOST_HOW_NORMAL = 1, HOST_HOW_TRIBUTE = 2, HOST_HOW_FLIP = 4, HOST_HOW_SPECIAL = 8, HOST_HOW_FUSION = 16, HOST_HOW_RITUAL = 32 };
static void host_post_equips(unsigned int p, int z, int kind, int when, unsigned int ev);
enum { HOST_EVENT_DRAW = 1, HOST_EVENT_GAIN, HOST_EVENT_DAMAGE };

typedef struct HostCause {
    unsigned short id, uid;            /* the card that did it, 0 for a rule of the game */
    unsigned char p;                   /* whose */
    unsigned char why;                 /* HOST_BY_*, more than one can be true */
    unsigned char from;                /* HOST_ZONE_* */
    unsigned char how;                 /* HOST_HOW_* */
    unsigned char to;                  /* HOST_ZONE_* */
    unsigned short summon;             /* the number of the Summon, for the monsters used for it */
} HostCause;
#define HOST_UIDS 512
static HostCause host_moves[HOST_UIDS];                          /* the last time the card went away from somewhere */
static HostCause host_comes[HOST_UIDS];                          /* the last time it was Summoned */
static HostCause host_now;                                       /* the effect that is being paid for or resolves; it stays until another one, or a rule */

static HostCause host_turns[HOST_UIDS];                          /* the last time something else happened to it: control, position, negated */
#define HOST_HURTS 16
static HostCause host_points[HOST_HURTS];                        /* of the last events about the life points or draws of a player */
static int host_n_points;

#include "host_links.h"

/* The monster an Equip Spell was on last. */
static unsigned short host_worn[HOST_UIDS];
static void host_wear(int uid, unsigned int at)    /* at: player and zone * 256, 0xFFFF none */
{
    if (at != 0xFFFF && (at >> 8 & 0xFF) <= 4 && duel.players[at & 1].field[at >> 8 & 0xFF].card.id != 0) {
        host_worn[uid & (HOST_UIDS - 1)] = CARD_UID(duel.players[at & 1].field[at >> 8 & 0xFF].card);
    }
}

/* The monster this Equip Spell is on, or was on until it left: the game asks whether an effect can happen while the card is still there. */
static int host_wearer(int uid, HostRef *r)
{
    if (host_find_uid(uid, r) && r->zone >= 5 && r->zone <= 9) {
        unsigned int at = duel_slot_e1854(r->p, r->zone);

        if (at == 0xFFFF) {
            return 0;
        }
        host_wear(uid, at);
    }
    return host_worn[uid & (HOST_UIDS - 1)] != 0 && host_find_uid(host_worn[uid & (HOST_UIDS - 1)], r) && r->zone <= 4;
}

/* The monsters used for a Summon: Tributes, Fusion Materials, what a Summon of its own takes. summon 0: given up, the monster has yet to come. */
#define HOST_USED_MAX 256
static struct { unsigned short uid, id, summon; unsigned char p; int stat[6]; /* HOST_STAT_* as it was used */ } host_used[HOST_USED_MAX];
static unsigned int host_n_used, host_used_open;
static unsigned short host_summon_no;

static void host_use(int uid, unsigned int p, int summon)
{
    unsigned int i;

    for (i = host_used_open; summon == 0 && i < host_n_used; i++) {
        if (host_used[i % HOST_USED_MAX].uid == uid) {
            return;
        }
    }
    i = host_n_used++ % HOST_USED_MAX;
    host_used[i].uid = uid;
    host_used[i].id = duel.list[uid].id;
    host_used[i].p = p & 1;
    host_used[i].summon = summon;
    {
        HostRef r;
        HostNote was;
        int k;

        duel_bzero(host_used[i].stat, sizeof host_used[i].stat);
        if (host_find_uid(uid, &r)) {
            host_look(&was, &r, 1);
            for (k = 0; k < 6; k++) {
                host_used[i].stat[k] = was.stat[k];
            }
        }
    }
}

static void host_did_by(int what, unsigned int p, int uid, const HostCause *c);

static void host_cause_card(HostCause *c, int uid, unsigned int p, int why)
{
    duel_bzero(c, sizeof *c);
    if (uid > 1 && uid < HOST_UIDS) {
        c->uid = uid;
        c->id = duel.list[uid].id;
        c->p = p & 1;
        c->why = why;
    }
}

void host_acts(void *act, int pays)
{
    DuelAct *a = act;

    if (host_now.uid != (a != 0 && a->id != 0 ? a->uid : 0) || (host_now.why == HOST_BY_COST) != (host_now.uid != 0 && pays)) {
        host_used_open = host_n_used;              /* what another effect gave up was for something else */
    }
    host_now.id = host_now.uid = host_now.p = host_now.why = 0;
    if (a != 0 && a->id != 0) {
        host_tribute_by(a->id);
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

/* The card c of q, in the hand, in the Graveyard or banished, waits there for things of this kind. */
static void host_tell_pile(int kind, unsigned int q, int zone, DuelCard *c, unsigned int ev)
{
    int uid = CARD_UID(*c), n;
    const unsigned char *g;

    if (host_card_slot(c->id) < 0 || host_told[uid] >= HOST_EVENTS_MAX) {
        return;
    }
    for (n = 0; (g = host_card_program_nth(c->id, kind, n)) != 0; n++) {
        if ((g[1] & HOST_PROGRAM_BANISHED) == HOST_PROGRAM_PLACE(zone) &&
            duel_0884F30C((q & 1) << 31 | (unsigned int)kind << 25 | 2 << 21 | (unsigned int)zone << 16 | c->id, uid, ev) != 0) {
            host_told[uid]++;
            return;
        }
    }
}

static void host_tell_piles(int kind, int not, unsigned int ev)
{
    int i, k;

    for (i = 0; i < 2; i++) {
        unsigned int q = duel.turn_player ^ i;
        DuelPlayer *pl = &duel.players[q & 1];

        for (k = 0; k < (int)pl->n_hand; k++) {
            if ((int)CARD_UID(pl->hand[k]) != not) {
                host_tell_pile(kind, q, 0xB, &pl->hand[k], ev);
            }
        }
        for (k = 0; k < (int)pl->n_grave; k++) {
            if ((int)CARD_UID(pl->grave[k]) != not) {
                host_tell_pile(kind, q, 0xE, &pl->grave[k], ev);
            }
        }
        for (k = 0; k < (int)pl->n_f; k++) {
            if ((int)CARD_UID(pl->zone_f[k]) != not) {
                host_tell_pile(kind, q, 0xF, &pl->zone_f[k], ev);
            }
        }
    }
}

static int host_may_tell(int uid)
{
    if (host_told_turn != (int)duel.turn) {
        duel_bzero(host_told, sizeof host_told);
        host_told_turn = duel.turn;
    }
    return host_told[uid] < HOST_EVENTS_MAX;
}

static void host_tell(int kind, int not, unsigned int ev)
{
    int i, z;

    host_may_tell(0);
    for (i = 0; i < 2; i++) {
        for (z = 0; z <= 10; z++) {
            unsigned int q = duel.turn_player ^ i;
            DuelSlot *s = &duel.players[q & 1].field[z];
            int uid = CARD_UID(s->card);

            if (s->card.id != 0 && uid != not && !(duel.zone_off >> (z + (q & 1) * 16) & 1) && host_giver(uid, 0) != 0 && host_may_tell(uid)) {
                host_told[uid] += host_post_given(q, z, kind, 0, ev);
            }
            if (s->card.id == 0 || uid == not || !SLOT_ACTIVE(s) || (duel.zone_off >> (z + (q & 1) * 16) & 1) || (z > 4 && card_is_monster(s->card.id)) ||
                host_card_program_nth(host_copy_of(s), kind, 0) == 0 || host_told[uid] >= HOST_EVENTS_MAX) {
                continue;
            }
            if (duel_0884F30C((q & 1) << 31 | (unsigned int)kind << 25 | 1 << 21 | z << 16 | host_copy_of(s), uid, ev) != 0) {
                host_told[uid]++;
            }
        }
    }
    host_tell_piles(kind, not, ev);
    if (kind == HOST_MOMENT_GONE || kind == HOST_MOMENT_PLAYER) {
        host_window(kind, ev);
    }
}

static void host_tell_one(int kind, unsigned int q, int z, unsigned int ev)
{
    DuelSlot *s = &duel.players[q & 1].field[z];

    if (s->card.id != 0 && SLOT_ACTIVE(s) && host_card_program_nth(host_copy_of(s), kind, 0) != 0 && host_may_tell(CARD_UID(s->card)) &&
        duel_0884F30C((q & 1) << 31 | (unsigned int)kind << 25 | 1 << 21 | z << 16 | host_copy_of(s), CARD_UID(s->card), ev) != 0) {
        host_told[CARD_UID(s->card)]++;
    }
    host_post_given(q, z, kind, 0, ev);
}

#define HOST_GONE_DESTROYED (1 << 10)
#define HOST_GONE_GRAVE (1 << 11)
#define HOST_GONE_BANISHED (1 << 12)
#define HOST_GONE_HAND (1 << 13)
#define HOST_GONE_DECK (1 << 14)
#define HOST_GONE_BATTLES (1 << 15)    /* not gone: it battles, its position has changed; a chain is over, with so many links for the card */
#define HOST_GONE_POSITION (1 << 16)
#define HOST_GONE_CHAIN (1 << 17)
/* The card itself, in the pile it has come to. */
static void host_tell_self(int kind, int uid, int zone, unsigned int ev)
{
    DuelCard c = duel.list[uid];

    if (host_card_program_nth(c.id, kind, 0) != 0 && host_may_tell(uid) &&
        duel_0884F30C((unsigned int)c.owner << 31 | (unsigned int)kind << 25 | 2 << 21 | (unsigned int)zone << 16 | c.id, uid, ev) != 0) {
        host_told[uid]++;
    }
}

static void host_tell_gone(int uid, unsigned int p, int from, int to, int destroyed)
{
    if (to == 0xB || (to == 0xD && from != 0xD)) {
        host_tell_self(to == 0xB ? HOST_MOMENT_TO_HAND : HOST_MOMENT_TO_DECK, uid, to, uid);
    }
    if (destroyed || to == 0xE || to == 0xF || ((to == 0xB || to == 0xD) && from != 0xD)) {
        host_tell(HOST_MOMENT_GONE, uid, uid | (p & 1) << 9 | (destroyed ? HOST_GONE_DESTROYED : 0) | (to == 0xE ? HOST_GONE_GRAVE : 0) | (to == 0xF ? HOST_GONE_BANISHED : 0) |
                                         (to == 0xB ? HOST_GONE_HAND : 0) | (to == 0xD ? HOST_GONE_DECK : 0));
    }
}

void host_player_event(int what, unsigned int p, int n)
{
    if (what >= 2) {
        host_player_did(what == 2 ? HOST_DID_GAINED : HOST_DID_DAMAGED, p, n);
        if (what > 2) {
            host_player_did(what == 4 ? HOST_DID_BATTLE_DAMAGED : HOST_DID_EFFECT_DAMAGED, p, n);
            what = 3;
        }
    }
    if (n > 0) {
        host_points[++host_n_points % HOST_HURTS] = host_now;
        host_tell(HOST_MOMENT_PLAYER, host_now.why != HOST_BY_COMBAT && host_now.uid != 0 ? host_now.uid : -1, what | (p & 1) << 9 | (unsigned int)(host_n_points % HOST_HURTS) << 16);
    }
}

void host_attack_declared(unsigned int p, int uid)
{
    host_acts(0, 0);                               /* a battle: no effect does what happens in it */
    host_did(HOST_DID_ATTACKED, p, uid);
    if (duel_atk_direct == 0 && duel_atk_tz <= 4 && duel_atk_tz >= 0) {
        HostCause c;

        host_cause_card(&c, uid, p, HOST_BY_COMBAT);
        host_did_by(HOST_DID_WAS_ATTACKED, 1 - p, CARD_UID(duel.players[(1 - p) & 1].field[duel_atk_tz].card), &c);
        host_tell_one(HOST_MOMENT_ATTACKED, 1 - p, duel_atk_tz, uid | (p & 1) << 9);
    }
    host_post_equips(p, duel_special.zone[0], HOST_MOMENT_ATTACK, HOST_WHEN_ATTACKS, 1);
    host_post_given(p, duel_special.zone[0], HOST_MOMENT_ATTACK, HOST_WHEN_ATTACKS, 1);
    host_tell(HOST_MOMENT_ATTACKER, uid, uid | (p & 1) << 9);
}

static int host_is_token(int id);

int host_hand_tribute;

/* A card that was not on the field goes somewhere (duel_cmd). flags: those of the game, 0x10 and 0x20 for a Fusion Material. */
void host_moved(unsigned int p, int uid, int from, int to, unsigned int flags)
{
    HostCause *c = &host_moves[uid & (HOST_UIDS - 1)];

    if (from < 0xB || from > 0xF || to < 0xB || from == to) {
        return;
    }
    host_links_leave(uid, p);
    *c = host_now;
    if (flags & 0x30) {
        c->why |= HOST_BY_MATERIAL;
        host_use(uid, p, 0);
    }
    if (host_hand_tribute) {
        c->why |= HOST_BY_TRIBUTE;
        host_use(uid, p, 0);
        host_did(HOST_DID_TRIBUTED, p, uid);
    }
    c->from = host_zone_bit(from);
    c->to = host_zone_bit(to);
    host_did(to == 0xE ? HOST_DID_SENT : to == 0xF ? HOST_DID_WAS_BANISHED : to == 0xB && from != 0xD ? HOST_DID_TO_HAND : to == 0xD ? HOST_DID_TO_DECK : 0, p, uid);
    if (from == 0xB && to == 0xE && !(flags & 0x30) && !host_hand_tribute) {
        host_did(HOST_DID_DISCARDED, p, uid);
    }
    host_tell_gone(uid, p, from, to, 0);
}

/* A card leaves the field. cause: the number the game gives, flags: 0x1000 a Tribute; combat: it was in the battle that destroys it. */
void host_left(unsigned int p, int z, int uid, int to, int cause, unsigned int flags, int destroyed, int combat, int by_opponent)
{
    HostCause *c = &host_moves[uid & (HOST_UIDS - 1)];
    int other;

    host_links_leave(uid, p);
    host_counters_leave(uid, p, z);
    host_uncall(uid);
    host_blocks_leave(uid);
    host_uncopy(uid);
    host_thrown[uid & (HOST_UIDS - 1)] = 0;
    host_ungive(uid);
    host_gemini_leaves(uid);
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
    if ((flags & 0x30) || ((flags & 0x1000) && host_now.why == HOST_BY_EFFECT)) {
        host_use(uid, p, 0);
    }
    c->from = host_zone_bit(z);
    c->to = host_zone_bit(to);
    host_did(HOST_DID_LEFT, p, uid);
    if (destroyed) {
        host_did(HOST_DID_WAS_DESTROYED, p, uid);
        if (combat && z <= 4 && c->uid > 1) {
            host_did(HOST_DID_DESTROYED_MONSTER, c->p, c->uid);
        }
    }
    if (flags & 0x1000) {
        host_did(HOST_DID_TRIBUTED, p, uid);
    }
    host_did(to == 0xE ? HOST_DID_SENT : to == 0xF ? HOST_DID_WAS_BANISHED : to == 0xB ? HOST_DID_TO_HAND : to == 0xD ? HOST_DID_TO_DECK : 0, p, uid);
    if (!host_is_token(duel.list[uid].id) || destroyed) {
        host_tell_gone(uid, p, z, host_is_token(duel.list[uid].id) ? 0 : to, destroyed);
    }
    host_leaving = 0;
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
    host_gemini_comes(uid);
    *c = host_now;
    c->from = host_zone_bit((unsigned short)at >> 8 & 0xFF);
    c->how = mode == 1 ? (tributes ? HOST_HOW_TRIBUTE : HOST_HOW_NORMAL) : mode == 2 ? HOST_HOW_FLIP :
             HOST_HOW_SPECIAL | (proper && icon == 3 ? HOST_HOW_FUSION : 0) | (proper && icon == 2 ? HOST_HOW_RITUAL : 0);
    c->to = HOST_ZONE_MONSTER;
    if (++host_summon_no == 0) {
        host_summon_no = 1;
    }
    c->summon = host_summon_no;
    for (; host_used_open < host_n_used; host_used_open++) {
        if (mode >= 3) {
            host_used[host_used_open % HOST_USED_MAX].summon = host_summon_no;
        }
    }
}

void host_summon_uses(const unsigned short *uids, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        if (i == 0 || uids[i] != uids[i - 1]) {    /* one that counts as two */
            host_use(uids[i], duel.list[uids[i]].owner, host_summon_no);
        }
    }
    host_used_open = host_n_used;
}

/* ---- to a card that stays where it is */
void host_battle_hurts(unsigned int p, int z)
{
    if (z < 0) {
        host_acts(0, 0);
    } else {
        host_cause_card(&host_now, CARD_UID(duel.players[p & 1].field[z].card), p, HOST_BY_COMBAT);
    }
}

/* s: its place as it is now, p,z: where it will be when the game has carried out the command. */
static void host_turned(int what, int kind, const DuelSlot *s, unsigned int p, int z, const HostCause *c, int tell)
{
    int uid = CARD_UID(s->card);

    host_turns[uid & (HOST_UIDS - 1)] = *c;
    host_did_by(what, p, uid, c);
    if (tell && s->card.id != 0 && SLOT_ACTIVE(s) && host_card_program_nth(host_copy_of(s), kind, 0) != 0 && host_may_tell(uid) &&
        duel_0884F30C((p & 1) << 31 | (unsigned int)kind << 25 | 1 << 21 | z << 16 | host_copy_of(s), uid, uid) != 0) {
        host_told[uid]++;
    }
}

void host_control_moves(unsigned int from, int fz, unsigned int p, int z)
{
    if (z <= 4) {
        host_turned(HOST_DID_CONTROL, HOST_MOMENT_CONTROL, &duel.players[from & 1].field[fz], p, z, &host_now, 1);
    }
}

void host_position_changes(unsigned int p, int z, int id, int turned)
{
    HostCause c = host_now;

    if (id == 0 || id != c.id) {                   /* its player, or a card that acts outside of a chain */
        duel_bzero(&c, sizeof c);
        if (id != 0) {
            c.id = id;
            c.p = p;
            c.why = HOST_BY_EFFECT;
        }
    }
    host_turned(HOST_DID_POSITION, HOST_MOMENT_POSITION, &duel.players[p & 1].field[z], p, z, &c, !turned);
    if (!turned) {
        host_tell(HOST_MOMENT_GONE, CARD_UID(duel.players[p & 1].field[z].card), CARD_UID(duel.players[p & 1].field[z].card) | (p & 1) << 9 | HOST_GONE_POSITION);
    }
}

/* A link of the chain does nothing. */
void host_link_negated(void *act, void *by)
{
    DuelAct *a = act, *b = by;
    HostCause c;
    HostRef r;

    host_cause_card(&c, b != 0 ? b->uid : 0, b != 0 ? b->player ^ b->opp : 0, HOST_BY_EFFECT);
    if (a->uid <= 1 || !host_find_uid(a->uid, &r)) {
        return;
    }
    if (r.zone <= 10) {
        host_turned(HOST_DID_NEGATED, HOST_MOMENT_NEGATED, &duel.players[r.p & 1].field[r.zone], r.p, r.zone, &c, 1);
    } else {
        host_turns[a->uid & (HOST_UIDS - 1)] = c;
        host_did_by(HOST_DID_NEGATED, a->player ^ a->opp, a->uid, &c);
        host_tell_self(HOST_MOMENT_NEGATED, a->uid, r.zone, a->uid);
    }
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
    case HOST_WHEN_ATTACKED:
    case HOST_WHEN_BATTLES:
    case HOST_WHEN_BATTLED:
    case HOST_WHEN_OTHER_TO_HAND:
    case HOST_WHEN_OTHER_TO_DECK:
    case HOST_WHEN_OTHER_BATTLES:
    case HOST_WHEN_OTHER_POSITION:
        uid = a->idx & 0x1FF;
        break;
    case HOST_WHEN_CONTROL:
    case HOST_WHEN_POSITION:
    case HOST_WHEN_NEGATED:
        uid = host_turns[a->uid].uid;
        break;
    case HOST_WHEN_PLAYER_GAINS:
    case HOST_WHEN_PLAYER_DAMAGED:
        uid = host_points[(unsigned int)a->idx >> 16 & (HOST_HURTS - 1)].uid;
        break;
    case HOST_WHEN_TO_HAND:
    case HOST_WHEN_TO_DECK:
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

static int host_uid_fits(DuelAct *a, int uid, const unsigned char *f, unsigned int p)
{
    HostRef r;
    HostAsker old;
    int ok;

    if (!host_filter_set(f)) {
        return 1;
    }
    if (uid <= 1 || !host_find_uid(uid, &r)) {
        return 0;
    }
    old = host_ask(a->uid, a);
    host_seen = 1;
    ok = host_filter(f, &r, p, 1);
    host_seen = 0;
    host_asker = old;
    return ok;
}

/* A card that did something or was used is what filter f says: as it is now, or as it is printed when it is nowhere any more. asker: whose effect asks. */
static int host_was_fits(DuelAct *a, int uid, int id, unsigned int owner, const unsigned char *f, unsigned int p, int now)
{
    HostAsker old;
    HostRef r;
    int ok;

    if (uid <= 1 || !host_find_uid(uid, &r) || host_ref_card(&r)->id != id) {
        host_ghost.id = id;
        r.p = owner;
        r.zone = HOST_GHOST;
        r.i = 0;
        r.uid = uid;
    }
    old = host_ask(a->uid, now ? a : 0);
    host_seen = 1;
    ok = host_filter(f, &r, p, now);
    host_seen = 0;
    host_asker = old;
    return ok;
}

/* Cause c is what a block says (HOST_CAUSE_BLOCK), with the zones it goes to and the two filters. */
static int host_cause_fits(DuelAct *a, unsigned int p, const HostCause *c, const unsigned char *b, int to, const unsigned char *doer, const unsigned char *used, int now)
{
    unsigned int i, n;

    if (b[0] == 3 ? c->uid <= 1 || c->uid != a->uid : b[0] != 0 && (c->why == 0 || (c->p == p) != (b[0] == 1))) {
        return 0;
    }
    if ((b[1] != 0 && !((c->why != 0 ? c->why : HOST_BY_RULE) & b[1])) || (b[2] != 0 && !(c->from & b[2])) || (b[3] != 0 && !(c->how & b[3])) || (to != 0 && !(c->to & to))) {
        return 0;
    }
    if (host_filter_set(doer) && (c->id == 0 || !host_was_fits(a, c->uid, c->id, c->p, doer, p, now))) {
        return 0;
    }
    if (!host_filter_set(used)) {
        return 1;
    }
    for (i = host_n_used, n = 0; c->summon != 0 && i > 0 && n < HOST_USED_MAX; i--, n++) {
        int k = (i - 1) % HOST_USED_MAX;

        if (host_used[k].summon == c->summon && host_was_fits(a, host_used[k].uid, host_used[k].id, host_used[k].p, used, p, now)) {
            return 1;
        }
    }
    return 0;
}

/* The event is what program g asks for: byte 66 has the filter of the other card the event is about. */
static int host_event_from(DuelAct *a, unsigned int p, const unsigned char *g, const HostCause *c)
{
    return host_cause_fits(a, p, c, g + HOST_CAUSE_BLOCK, g[HOST_CAUSE_TO], g + HOST_CAUSE_DOER, g + HOST_CAUSE_USED, 1);
}

/* The activation b targets what program g asks for. */
static int host_aims_fit(DuelAct *a, DuelAct *b, const unsigned char *g, unsigned int p)
{
    int i, how = g[HOST_PROGRAM_AIMS];
    HostRef r;

    for (i = 0; how != HOST_AIMS_ANY && i < b->n_targets && i < 5; i++) {
        int uid = duel_act_target2(b, i);

        if (how == HOST_AIMS_SELF ? uid == a->uid : uid > 1 && host_find_uid(uid, &r) && (how == HOST_AIMS_CARD || (r.zone <= 10 && r.p == p)) && host_uid_fits(a, uid, g + HOST_CAUSE_USED, p)) {
            return 1;
        }
    }
    return how == HOST_AIMS_ANY;
}

static int host_does(DuelAct *b, unsigned int p);
static int host_target_fits(DuelAct *a, const unsigned char *g, unsigned int p);

/* The activation b does one of the things program g asks for. */
static int host_does_fit(DuelAct *b, const unsigned char *g, unsigned int p)
{
    return g[HOST_PROGRAM_DOES] == 0 || (host_does(b, p) & g[HOST_PROGRAM_DOES]) != 0;
}

/* "A Spell has resolved": a Trap counts only when the filter says which cards, by a kind, an archetype or a name ("a "Spice" card"). */
static int host_spell_or_named(DuelAct *a, const unsigned char *f)
{
    HostRef r;

    return !host_find_uid((unsigned int)a->idx >> 16, &r) || card_get_type(host_ref_card(&r)->id) != 0x17 || f[0] != 0 || f[6] != 0 || HOST_S16(f + 16) != 0;
}

static int host_cause_ok(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g)
{
    HostCause c;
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
    case HOST_WHEN_TO_HAND:
    case HOST_WHEN_TO_DECK:
    case HOST_WHEN_DRAWN:
        return host_event_from(a, p, g, &host_moves[a->uid]);
    case HOST_WHEN_CONTROL:
    case HOST_WHEN_POSITION:
    case HOST_WHEN_NEGATED:
        return host_event_from(a, p, g, &host_turns[a->uid]);
    case HOST_WHEN_FLIPPED:
        c = host_now;
        if (a->kind == HOST_MOMENT_FLIP_SUMMON || a->kind == HOST_MOMENT_FLIPPED_BATTLE) {
            duel_bzero(&c, sizeof c);
            c.why = a->kind == HOST_MOMENT_FLIPPED_BATTLE ? HOST_BY_COMBAT : 0;
        }
        return host_event_from(a, p, g, &c);
    case HOST_WHEN_NORMAL_SUMMON:
    case HOST_WHEN_SUMMON:
        return host_event_from(a, p, g, &host_comes[a->uid]);
    case HOST_WHEN_THEY_SUMMON:
    case HOST_WHEN_THEY_TRY:
    case HOST_WHEN_WATCH_SUMMON:
        return host_event_from(a, p, g, &host_comes[a->x.s_uid]) && host_uid_fits(a, a->x.s_uid, g + 66, p);
    case HOST_WHEN_ATTACKED:
    case HOST_WHEN_BATTLES:
    case HOST_WHEN_BATTLED:
        return host_uid_fits(a, a->idx & 0x1FF, g + 66, p);
    case HOST_WHEN_THEY_ACTIVATE:
        return b == 0 || (host_uid_fits(a, b->uid, g + 66, p) && host_aims_fit(a, b, g, p) && host_does_fit(b, g, p));
    case HOST_WHEN_SPELL:
        return host_spell_or_named(a, g + 66) && host_uid_fits(a, (unsigned int)a->idx >> 16, g + 66, p);
    case HOST_WHEN_TARGETED:
        return host_event_from(a, p, g, &host_turns[a->uid]);
    case HOST_WHEN_DESTROYS:
        return host_uid_fits(a, a->x.s_uid, g + 66, p);
    case HOST_WHEN_OTHER_DESTROYED:
    case HOST_WHEN_OTHER_SENT:
    case HOST_WHEN_OTHER_BANISHED:
    case HOST_WHEN_OTHER_TO_HAND:
    case HOST_WHEN_OTHER_TO_DECK:
    case HOST_WHEN_OTHER_ATTACKS:
        if (g[0] == HOST_WHEN_OTHER_ATTACKS && !host_target_fits(a, g, p)) {
            return 0;
        }
        uid = a->idx & 0x1FF;
        if (g[0] != HOST_WHEN_OTHER_ATTACKS &&
            ((a->idx & (HOST_GONE_BATTLES | HOST_GONE_POSITION | HOST_GONE_CHAIN)) || !(a->idx & (g[0] == HOST_WHEN_OTHER_DESTROYED ? HOST_GONE_DESTROYED : g[0] == HOST_WHEN_OTHER_SENT ? HOST_GONE_GRAVE : g[0] == HOST_WHEN_OTHER_TO_HAND ? HOST_GONE_HAND :
                          g[0] == HOST_WHEN_OTHER_TO_DECK ? HOST_GONE_DECK : HOST_GONE_BANISHED)) ||
             !host_event_from(a, p, g, &host_moves[uid]))) {
            return 0;
        }
        side = (a->idx >> 9 & 1) == (int)p ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT;
        return (g[60] == HOST_SIDE_BOTH || g[60] == side) && host_uid_fits(a, uid, g + 66, p);
    case HOST_WHEN_OTHER_BATTLES:
    case HOST_WHEN_OTHER_POSITION:
        uid = a->idx & 0x1FF;
        side = (a->idx >> 9 & 1) == (int)p ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT;
        return (a->idx & (g[0] == HOST_WHEN_OTHER_BATTLES ? HOST_GONE_BATTLES : HOST_GONE_POSITION)) && (g[60] == HOST_SIDE_BOTH || g[60] == side) && host_uid_fits(a, uid, g + 66, p) &&
               (g[0] == HOST_WHEN_OTHER_BATTLES || host_event_from(a, p, g, &host_turns[uid]));
    case HOST_WHEN_CHAIN_OVER:
        return (a->idx & HOST_GONE_CHAIN) != 0;
    case HOST_WHEN_THEY_ATTACK:
        return host_target_fits(a, g, p);
    case HOST_WHEN_PLAYER_DRAWS:
    case HOST_WHEN_PLAYER_GAINS:
    case HOST_WHEN_PLAYER_DAMAGED:
        side = (a->idx >> 9 & 1) == (int)p ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT;
        return (a->idx & 0xFF) == g[0] - HOST_WHEN_PLAYER_DRAWS + HOST_EVENT_DRAW && (g[60] == HOST_SIDE_BOTH || g[60] == side) &&
               host_event_from(a, p, g, &host_points[(unsigned int)a->idx >> 16 & (HOST_HURTS - 1)]);
    }
    return 1;
}

static int host_used_sum(DuelAct *a, unsigned int p, const unsigned char *f, int stat)
{
    int i, k, n = 0, summon = host_comes[a->uid & (HOST_UIDS - 1)].summon;

    for (i = 0; summon != 0 && i < (int)host_n_used && i < HOST_USED_MAX; i++) {
        k = (host_n_used - 1 - i) % HOST_USED_MAX;
        if (host_used[k].summon == summon && host_was_fits(a, host_used[k].uid, host_used[k].id, host_used[k].p, f, p, 0)) {
            n += stat == 0 ? 1 : host_used[k].stat[stat];
        }
    }
    return n;
}

static int host_used_uids(int uid, int *out)
{
    int i, n = 0, summon = host_comes[uid & (HOST_UIDS - 1)].summon;

    for (i = 0; summon != 0 && i < (int)host_n_used && i < HOST_USED_MAX && n < HOST_NOTES; i++) {
        if (host_used[(host_n_used - 1 - i) % HOST_USED_MAX].summon == summon) {
            out[n++] = host_used[(host_n_used - 1 - i) % HOST_USED_MAX].uid;
        }
    }
    return n;
}
