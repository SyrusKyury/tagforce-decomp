/* Effects of the player's own cards in the game's duel. Only for the port; included once, by src/libduel_eng/card_desc.c, after
   DuelCardDesc.

   A card of the game has its handlers in tables sorted by number. A card of the player has a few words (platform/pc/cards.c) that say
   when, what and how much, and one set of handlers here reads them. Everything a handler does goes through the functions the
   game's cards use, so protections, answers and the presentation are the game's.

   Where the moments come from: a summon posts its trigger in duel_ai_atk_update (kinds 6 normal, 7 flip, 8 special), a card that
   leaves the field in duel_088CC8EC (kind 0x16, one of the two cards of a battle). A manual effect is looked up in table 3. */
#ifndef HOST_EFFECTS_H
#define HOST_EFFECTS_H

int duel_088C4604(DuelAct *a, unsigned int p, int n);      /* damage by the effect of a */
void duel_088C5424(unsigned int p, int n);                 /* recover LP */
int duel_088C5510(unsigned int p, int n, int f);           /* draw */
int duel_act_can_affect(DuelAct *a, unsigned int p, int z, int arg);
int duel_088619FC(DuelAct *a, int b);                      /* "activate the effect?"; -1 no, 1 yes */
void duel_088C87A8(unsigned int p, int z, unsigned short id, unsigned short a, unsigned short b); /* note on a zone */

int duel_088D147C(DuelAct *a, unsigned int p, int z);            /* destroy one zone */
int duel_088D14B8(DuelAct *a, unsigned int p, int z);            /* the same, unless it is immune */
int duel_088D1684(DuelAct *a, unsigned int p, int z, int flags); /* banish */
int duel_088D1858(DuelAct *a, unsigned int p, int z);            /* return to the hand */
int duel_088C87D8(DuelAct *a, unsigned int p, int z, unsigned short id, int kind, unsigned short arg); /* entry on a zone, unless immune */
int duel_act_can_target(DuelAct *a, unsigned int p, int z);
int duel_088AA1C0(DuelAct *a, int b);                            /* choose one target: the person or the computer */
int duel_088A9008(DuelAct *a, int i, unsigned int *loc);         /* target i is still where it was */
int duel_0884E440(DuelAct *a, unsigned int p, int z);            /* and still what it has to be */

void duel_088C4564(unsigned int p, int n);                       /* pay LP */
void duel_08832710(unsigned int p, int n, int monster, int spell); /* discard n cards of the hand, chosen */
int duel_hand_can_discard(unsigned int p, int n, int uid, int monster, int type16);
void duel_088D1AC8(unsigned int p, int z);                       /* Tribute */
int duel_tributable(unsigned int p, unsigned int q, int z);

int duel_088BFF78(unsigned int p, int id, int what);             /* fills the list of cards to choose from: host_effect_list */
int duel_088BFFD8(unsigned int p, unsigned int id, int what);    /* counts it */
void duel_088BFC64(unsigned int p, int zone, unsigned int i);    /* one card more in it */
void duel_0884ACD8(unsigned int p, int msg);
void duel_0884C588(unsigned int p, int kind, int id, int what);  /* opens it: the person or the computer */
DuelCard *duel_0884C7CC(void);                                   /* the chosen card */
unsigned int duel_0884C804(void);                                /* and its pile */
void duel_088A8EA0(DuelAct *a, int p, int z, int uid);           /* a target in a pile */
unsigned int duel_act_target2(DuelAct *a, int i);                /* its instance */
int duel_grave_find_uid(unsigned int p, int uid);
int duel_grave_card_usable(unsigned int p, unsigned int q, int i); /* it can be Special Summoned from there */
int duel_count_free_monster_zones(unsigned int p);
int duel_phase_ok2(unsigned int p);                              /* p may Special Summon */
void duel_088263A8(unsigned int p, DuelCard *c, int faceup, unsigned int why); /* Special Summon */
int duel_088CB55C(unsigned int p, DuelCard *c, int f);           /* from the deck to the hand, shown */
int card_is_monster(int id);
int card_get_level(int id);
extern int duel_step;                                            /* of the effect that resolves: 0x80 first */
extern int duel_w_08914908;                                      /* of host_effect_use */

int duel_grave_count_monsters(unsigned int p);
int duel_count_monsters(unsigned int p);

int duel_088D15B4(DuelAct *a, unsigned int p, int z);            /* destroy the card of a negated link */
void duel_088CBAA4(unsigned int p, int z, int uid);              /* its effect is negated */
void duel_088C8B70(unsigned int p, unsigned short loc, unsigned short t); /* equips the card at loc to the monster at t */
int duel_088A6B5C(unsigned int p, int id);                       /* p has the materials of Fusion Monster id */
int duel_088A6E5C(DuelAct *a, int b);                            /* Fusion Spell: can be activated, resolves */
int duel_088A6F00(DuelAct *a, int b);
int duel_088B23AC(DuelAct *a, int b);                            /* Ritual Spell: the same */
int duel_088B2460(DuelAct *a);
unsigned int duel_act_apply(DuelAct *a, unsigned int mask, int kind, unsigned int flags); /* sends the zones of a mask to a pile */
void duel_088CABF4(unsigned int p, int i, int x);                /* hand card i to the Graveyard */
void duel_088CACF0(unsigned int p, DuelCard *c, int n);          /* banished from the hand */
void duel_088CA384(unsigned int p, int i, int f);                /* hand card i to the deck */
void duel_088CB400(unsigned int p, DuelCard *c, int a);          /* banished from the Graveyard */
int duel_088CA428(unsigned int p, unsigned int uid, int f);      /* from the Graveyard to the deck */
int duel_hand_find_uid(unsigned int p, int uid);
unsigned int duel_c_find_uid(unsigned int p, int uid);
int duel_zone_usable(unsigned int p, unsigned int z);
int duel_field_protected(unsigned int p, int z);                 /* it cannot be given up */
int duel_card_protected(int id, int uid);
int duel_088DFE24(int p, unsigned int q);                        /* p may banish from the Graveyard of q */
int duel_field_attr_is(unsigned int p, int z, int attribute);
int duel_field_level(unsigned int p, int z);
unsigned int duel_field_type(unsigned int p, int z);
int field_get_card(unsigned int p, int z);
unsigned int card_get_type(int id);
int card_get_kind(int id);
int card_get_prop5_hi(int id);
int duel_zone_count(unsigned int p, int z);

void duel_088C78E0(unsigned int p);
unsigned int duel_088D13CC(DuelAct *a, unsigned int mask);
void duel_cmd(unsigned short cmd, unsigned short a, unsigned short b, unsigned short c);
void duel_088AFD5C(int kind, unsigned int a);
void duel_088C625C(unsigned int p, int n, int opp);             /* the top n cards of the deck to the Graveyard */
void duel_088C626C(unsigned int p, unsigned int uid, int opp);  /* one card of the deck to the Graveyard */
int duel_088C97F0(DuelAct *a, unsigned int p, int z, int flip, int y);  /* changes the battle position */
void duel_088C9D24(DuelAct *a, unsigned int p, int z);          /* face-down Defense Position */
void duel_088C9344(DuelAct *a, unsigned int p, int z, int y);   /* face-up from face-down */
int duel_slot_ef098(unsigned int p, int z);                     /* its control can change */
int duel_card_dfac8(unsigned int p, int id, int field);         /* it can be Special Summoned */
int duel_rand(int n);
void duel_bzero(void *d, int n);
int card_get_atk(int id);
int card_get_def(int id);
unsigned int card_get_attribute(int id);
void duel_field_stats(unsigned int p, int z, DuelStats *st);
int host_field_attribute(unsigned int p, int z);

/* ---- the materials of a Summon. A monster can often be one of several materials, so the chosen ones are kept with every material they
   fit (a bit each), and a set is good when each of them can have one of its own. Such a set always grows to a whole one if there is
   one: no choice leads to a dead end. */
#define HOST_MATERIALS_MAX 5
typedef struct HostPicks {
    int n;
    int field;                         /* one of them frees a monster zone */
    unsigned char fits[HOST_MATERIALS_MAX + 2];
    unsigned short uids[HOST_MATERIALS_MAX];
    unsigned char zones[HOST_MATERIALS_MAX];
} HostPicks;

static int host_picks_place(const HostPicks *k, int i, int *of, unsigned int *seen)
{
    int m;

    for (m = 0; m < HOST_MATERIALS_MAX; m++) {
        if ((k->fits[i] >> m & 1) && !(*seen >> m & 1)) {
            *seen |= 1 << m;
            if (of[m] < 0 || host_picks_place(k, of[m], of, seen)) {
                of[m] = i;
                return 1;
            }
        }
    }
    return 0;
}

/* The picks and one or two more (0: none) can all have a material of their own. */
static int host_picks_good(const HostPicks *k, unsigned int more, unsigned int more2)
{
    HostPicks t = *k;
    int of[HOST_MATERIALS_MAX] = { -1, -1, -1, -1, -1 };
    int i;

    if (more != 0) {
        t.fits[t.n++] = more;
    }
    if (more2 != 0) {
        t.fits[t.n++] = more2;
    }
    if (t.n > HOST_MATERIALS_MAX) {
        return 0;
    }
    for (i = 0; i < t.n; i++) {
        unsigned int seen = 0;

        if (!host_picks_place(&t, i, of, &seen)) {
            return 0;
        }
    }
    return 1;
}

static unsigned int host_material_fits_all(int id, int card, int race, int attribute, int level, int place)
{
    unsigned int m = 0;
    int i;

    for (i = 0; i < host_card_materials(id); i++) {
        m |= host_material_fits(id, i, card, race, attribute, level, place) << i;
    }
    return m;
}

int host_field_attribute(unsigned int p, int z)
{
    int i;

    for (i = 1; i <= 7; i++) {
        if (duel_field_attr_is(p, z, i)) {
            return i;
        }
    }
    return 0;
}

/* ---- Fusion Summon: the game's own code (effects_088A67D8.c) asks here for the Fusion Monsters of the player */
extern int duel_w_089149E8;                                      /* the Fusion Monster */
static HostPicks host_fusion;

void host_fusion_start(void)
{
    host_fusion.n = 0;
}

int host_fusion_material(int card, int race, int attribute, int level, int take)
{
    /* wherever it is: the materials of a contact fusion say nothing about places, and the game looks in the hand and on the field */
    unsigned int m = host_material_fits_all(duel_w_089149E8, card, race, attribute, level, ~0);

    if (m == 0 || !host_picks_good(&host_fusion, m, 0)) {
        return 0;
    }
    if (take != 0) {
        host_fusion.fits[host_fusion.n++] = m;
    }
    return 1;
}

/* ---- a Summon of its own: from the hand, or from the extra deck without a card (contact fusion) */
#define HOST_LIST_MATERIAL 0x200
typedef struct HostWayCard {
    unsigned short uid;
    unsigned char zone;                /* 0-4, 0xB hand, 0xE Graveyard */
    unsigned char i;                   /* in the hand or the Graveyard */
    unsigned char fits;
} HostWayCard;
static HostWayCard host_way_cards[256];
static HostPicks host_way;

static int host_way_add(int n, int id, DuelCard *c, int zone, int i, int race, int attribute, int level, int place)
{
    HostWayCard *w = &host_way_cards[n];

    w->uid = CARD_UID(*c);
    w->zone = zone;
    w->i = i;
    w->fits = host_material_fits_all(id, c->id, race, attribute, level, place);
    return w->fits != 0 && n < 255;
}

/* Everything of p that can be a material of monster id (instance uid, which cannot be its own). */
static int host_way_find(unsigned int p, int id, int uid)
{
    DuelPlayer *pl = &duel.players[p & 1];
    int extra = host_card_way(id) == HOST_WAY_EXTRA;
    int n = 0;
    int i;

    for (i = 0; i <= 4; i++) {
        if (pl->field[i].card.id != 0 && !duel_field_protected(p, i)) {
            n += host_way_add(n, id, &pl->field[i].card, i, 0, duel_field_type(p, i), host_field_attribute(p, i), duel_field_level(p, i), HOST_PLACE_FIELD);
        }
    }
    for (i = 0; !extra && i < (int)pl->n_hand; i++) {
        DuelCard *c = &pl->hand[i];

        if (CARD_UID(*c) != uid && card_is_monster(c->id) && !duel_card_protected(c->id, CARD_UID(*c))) {
            n += host_way_add(n, id, c, 0xB, i, card_get_type(c->id), card_get_kind(c->id), card_get_level(c->id), HOST_PLACE_HAND);
        }
    }
    for (i = 0; !extra && i < (int)pl->n_grave; i++) {
        DuelCard *c = &pl->grave[i];

        if (card_is_monster(c->id) && (host_card_consume(id) != HOST_CONSUME_BANISH || duel_088DFE24(p, p))) {
            n += host_way_add(n, id, c, 0xE, i, card_get_type(c->id), card_get_kind(c->id), card_get_level(c->id), HOST_PLACE_GRAVEYARD);
        }
    }
    return n;
}

static int host_way_frees(unsigned int p, HostWayCard *w)
{
    return w->zone <= 4 && duel_zone_usable(p, w->zone);
}

/* Card k of n can be the next material: with a full field one of them has to come from the field. */
static int host_way_fits(unsigned int p, int n, int k)
{
    HostWayCard *w = &host_way_cards[k];
    int i;

    for (i = 0; i < host_way.n; i++) {
        if (host_way.uids[i] == w->uid) {
            return 0;
        }
    }
    if (!host_picks_good(&host_way, w->fits, 0)) {
        return 0;
    }
    if (host_way.field || host_way_frees(p, w) || duel_count_free_monster_zones(p) != 0) {
        return 1;
    }
    for (i = 0; i < n; i++) {
        if (i != k && host_way_frees(p, &host_way_cards[i]) && host_picks_good(&host_way, w->fits, host_way_cards[i].fits)) {
            return 1;
        }
    }
    return 0;
}

static void host_way_take(unsigned int p, HostWayCard *w)
{
    host_way.field |= host_way_frees(p, w);
    host_way.uids[host_way.n] = w->uid;
    host_way.zones[host_way.n] = w->zone;
    host_way.fits[host_way.n++] = w->fits;
}

static void host_way_clear(void)
{
    host_way.n = host_way.field = 0;
}

int host_way_open(unsigned int p, int uid)
{
    int id = duel.list[uid].id;
    int extra = host_card_way(id) == HOST_WAY_EXTRA;
    int n;
    int i;

    if (duel.turn_player != p || (duel.phase != 2 && duel.phase != 4)) {
        return 0;
    }
    if ((extra ? (int)duel_c_find_uid(p, uid) : duel_hand_find_uid(p, uid)) < 0) {
        return 0;
    }
    if (host_card_way_when(id) != HOST_WAY_ALWAYS && duel_count_monsters(p) != 0) {
        return 0;
    }
    if (host_card_way_when(id) == HOST_WAY_ONLY_THEIRS && duel_count_monsters(1 - p) == 0) {
        return 0;
    }
    if (host_card_materials(id) == 0) {
        host_way_clear();
        return duel_count_free_monster_zones(p) != 0;
    }
    host_way_clear();
    n = host_way_find(p, id, uid);
    for (i = 0; i < n; i++) {
        if (host_way_fits(p, n, i)) {
            host_way_take(p, &host_way_cards[i]);
        }
    }
    i = host_way.n;
    host_way_clear();
    return i == host_card_materials(id);
}

static void host_way_consume(unsigned int p, int uid, int how)
{
    int i = duel_hand_find_uid(p, uid);

    if (i >= 0) {
        if (how == HOST_CONSUME_BANISH) {
            duel_088CACF0(p, &duel.players[p & 1].hand[i], 0);
        } else if (how == HOST_CONSUME_DECK) {
            duel_088CA384(p, i, 0);
        } else {
            duel_088CABF4(p, i, 0);
        }
    } else if ((i = duel_grave_find_uid(p, uid)) >= 0) {
        if (how == HOST_CONSUME_BANISH) {
            duel_088CB400(p, &duel.players[p & 1].grave[i], 0);
        } else {
            duel_088CA428(p, uid, 0);
        }
    }
}

/* The steps of duel_summon_run: 0 goes on, 1 the monster can come, -1 it does not. */
int host_way_step(void)
{
    unsigned int p = duel_summon.player;
    int id = duel_summon.id;
    int how = host_card_consume(id);
    int step = duel_summon.step++;
    int uid;
    int n;
    int i;

    if (step == 0) {
        if (!host_way_open(p, duel_summon.uid)) {
            return -1;
        }
        if (host_card_materials(id) == 0) {
            duel_summon.step = 0x10;
            return 0;
        }
        duel_0884ACD8(p, 0x5E);
    } else if (step < 0x10 && (step & 1)) {                      /* two steps for each material */
        duel_0884C588(p, 6, id, HOST_LIST_MATERIAL);
    } else if (step < 0x10) {
        uid = CARD_UID(*duel_0884C7CC());
        n = host_way_find(p, id, duel_summon.uid);
        for (i = 0; i < n; i++) {
            if (host_way_cards[i].uid == uid && host_way_fits(p, n, i)) {
                host_way_take(p, &host_way_cards[i]);
                break;
            }
        }
        if (i == n) {
            return -1;                                           /* nothing has been given up yet */
        }
        if (host_way.n == host_card_materials(id)) {
            duel_summon.step = 0x10;
        }
    } else if (step == 0x10) {                                   /* those of the field together */
        unsigned int m = 0;

        for (i = 0; i < host_way.n; i++) {
            if (host_way.zones[i] <= 4) {
                m |= 1 << (host_way.zones[i] + p * 16);
            }
        }
        if (m != 0) {
            DuelAct t = { 0 };

            t.player = p;
            duel_act_apply(&t, m, how == HOST_CONSUME_BANISH ? 0xF : how == HOST_CONSUME_DECK ? 0xD : 0xE, 0);
        }
    } else if (step - 0x11 < host_way.n) {                       /* then the others, one by one: their places move */
        if (host_way.zones[step - 0x11] > 4) {
            host_way_consume(p, host_way.uids[step - 0x11], how);
        }
    } else {
        if (how == HOST_CONSUME_DECK && step == 0x11 + host_way.n) {
            duel_088C78E0(p);
            return 0;
        }
        duel_summon.n = 0;
        return 1;
    }
    return 0;
}

/* The cards of p that card id lets him choose: Fusion Monsters (0), HOST_LIST_MATERIAL, or those a program has just put in
   host_offer (HOST_LIST_PICKS), of either player. */
#define HOST_LIST_FUSION 0
#define HOST_LIST_PICKS 0x400
typedef struct HostRef {
    unsigned char p, zone;             /* 0-10 on the field, 0xB hand, 0xD deck, 0xE Graveyard, 0xF banished */
    unsigned short i, uid;
} HostRef;
#define HOST_REFS 256
static HostRef host_offer[HOST_REFS];
static int host_offered;

void host_effect_list(unsigned int p, int id, int what)
{
    unsigned int i;
    int n;

    what &= 0xFFFF;
    if (what == HOST_LIST_FUSION) {
        for (i = 0; i < (unsigned int)duel_zone_count(p, 0xC); i++) {
            if (duel_088A6B5C(p, duel.players[p & 1].zone_c[i].id)) {
                duel_088BFC64(p, 0xC, i);
            }
        }
        return;
    }
    if (what == HOST_LIST_MATERIAL) {
        n = host_way_find(p, id, duel_summon.uid);
        for (i = 0; i < (unsigned int)n; i++) {
            if (host_way_fits(p, n, i)) {
                duel_088BFC64(p, host_way_cards[i].zone, host_way_cards[i].i);
            }
        }
        return;
    }
    if (what == HOST_LIST_PICKS) {
        for (i = 0; i < (unsigned int)host_offered; i++) {
            duel_088BFC64(host_offer[i].p, host_offer[i].zone, host_offer[i].i);
        }
    }
}

/* ---- the programs (include/host_cards.h; platform/web/ui/lib/game_cards.js has their layout) */
#define HOST_U16(b) ((unsigned int)(b)[0] | (unsigned int)(b)[1] << 8)
#define HOST_S16(b) ((int)(short)HOST_U16(b))
#define HOST_U32(b) (HOST_U16(b) | HOST_U16((b) + 2) << 16)
#define HOST_STEP(g, k) ((g) + HOST_PROGRAM_HEAD + (k) * HOST_PROGRAM_STEP)

static DuelCard *host_ref_card(const HostRef *r)
{
    DuelPlayer *pl = &duel.players[r->p & 1];

    switch (r->zone) {
    case 0xB:
        return &pl->hand[r->i];
    case 0xD:
        return &pl->zone_d[r->i];
    case 0xE:
        return &pl->grave[r->i];
    case 0xF:
        return &pl->zone_f[r->i];
    }
    return &pl->field[r->zone].card;
}

static int host_filter_any(const unsigned char *f)
{
    return !(f[0] | f[1] | f[2] | f[3] | f[4] | f[5] | f[6] | f[7]) && HOST_U16(f + 8) == 0 && HOST_U16(f + 10) == 0xFFFF && HOST_U16(f + 12) == 0 &&
           HOST_U16(f + 14) == 0xFFFF && HOST_U16(f + 16) == 0;
}

/* The card of player r->p matches the filter of a player p's effect. now: with the ATK and DEF it has at this moment (the continuous
   effects look at the printed ones, they are part of that count themselves). */
static int host_filter(const unsigned char *f, const HostRef *r, unsigned int p, int now)
{
    DuelCard *c = host_ref_card(r);
    int id = c->id;
    int field = r->zone <= 10;
    int up = field && duel.players[r->p & 1].field[r->zone].faceup != 0;
    int monster = card_is_monster(id);
    unsigned int n;
    int kinds;

    if (f[7] != 0) {
        if ((f[7] & 3) != 0 && (!field || up != ((f[7] & 1) != 0))) {
            return 0;
        }
        if ((f[7] & 12) != 0 && (!field || r->zone > 4 || (duel.players[r->p & 1].field[r->zone].pos != 0) != ((f[7] & 8) != 0))) {
            return 0;
        }
    }
    /* what a face-down card of the opponent is cannot be asked */
    if (field && !up && r->p != p &&
        ((f[0] != 0 && !(f[0] == 15 && r->zone <= 4)) || f[1] || f[2] || f[3] || f[4] || f[5] || f[6] || HOST_U16(f + 8) || HOST_U16(f + 10) != 0xFFFF ||
         HOST_U16(f + 12) || HOST_U16(f + 14) != 0xFFFF || HOST_U16(f + 16))) {
        return 0;
    }
    if (f[0] != 0) {
        static const unsigned char of_frame[16] = { 1, 2, 4, 6, 8, 10, 2, 2, 2, 1, 0, 0, 0, 16, 32, 0 };

        kinds = of_frame[card_get_attribute(id) & 15];
        if (!(kinds & f[0])) {
            return 0;
        }
    }
    if ((f[1] || f[2] || f[4] || f[5] || HOST_U16(f + 8) || HOST_U16(f + 10) != 0xFFFF || HOST_U16(f + 12) || HOST_U16(f + 14) != 0xFFFF) && !monster) {
        return 0;
    }
    if (f[1] && f[1] != (field && up && r->zone <= 4 ? host_field_attribute(r->p, r->zone) : card_get_kind(id))) {
        return 0;
    }
    if (f[2] && f[2] != (field && up && r->zone <= 4 ? (duel_field_type(r->p, r->zone) & 0xFFFF) : card_get_type(id))) {
        return 0;
    }
    if (f[3] && (monster || !(f[3] >> card_get_prop5_hi(id) & 1))) {
        return 0;
    }
    if (f[4] || f[5]) {
        n = field && r->zone <= 4 ? duel_field_level(r->p, r->zone) : card_get_level(id);
        if ((f[4] && n < f[4]) || (f[5] && n > f[5])) {
            return 0;
        }
    }
    if (HOST_U16(f + 8) || HOST_U16(f + 10) != 0xFFFF || HOST_U16(f + 12) || HOST_U16(f + 14) != 0xFFFF) {
        int atk = card_get_atk(id), def = card_get_def(id);

        if (now && up && r->zone <= 4) {
            DuelStats st;

            duel_field_stats(r->p, r->zone, &st);
            atk = st.atk;
            def = st.def;
        }
        if (atk < (int)HOST_U16(f + 8) * 10 || (HOST_U16(f + 10) != 0xFFFF && atk > (int)HOST_U16(f + 10) * 10) ||
            def < (int)HOST_U16(f + 12) * 10 || (HOST_U16(f + 14) != 0xFFFF && def > (int)HOST_U16(f + 14) * 10)) {
            return 0;
        }
    }
    if (f[6] && !host_in_archetype(id, f[6])) {
        return 0;
    }
    n = HOST_U16(f + 16);
    if (n != 0 && (n <= HOST_CARDS_MAX ? host_card_slot(id) != (int)n - 1 : id != (int)n)) {
        return 0;
    }
    return 1;
}

/* The card that resolves, where it is: it is never among the cards it picks, nor among those a hand is counted by. */
static int host_is_self(DuelAct *a, const HostRef *r)
{
    return r->uid == a->uid;
}

/* The cards of the zones of a side that match, into out (0: only counted). */
static int host_collect(DuelAct *a, unsigned int p, int side, int zones, const unsigned char *f, int now, HostRef *out)
{
    static const unsigned char order[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0xB, 0xD, 0xE, 0xF };
    int n = 0;
    int s;
    unsigned int k;
    int i;

    for (s = 0; s < 2; s++) {
        unsigned int q = s ? 1 - p : p;

        if (side != HOST_SIDE_BOTH && side != (s ? HOST_SIDE_OPPONENT : HOST_SIDE_SELF)) {
            continue;
        }
        for (k = 0; k < sizeof order; k++) {
            DuelPlayer *pl = &duel.players[q & 1];
            int zone = order[k];
            int bit = zone <= 4 ? HOST_ZONE_MONSTER : zone <= 10 ? HOST_ZONE_SPELL_TRAP : zone == 0xB ? HOST_ZONE_HAND :
                      zone == 0xD ? HOST_ZONE_DECK : zone == 0xE ? HOST_ZONE_GRAVEYARD : HOST_ZONE_BANISHED;
            int count = zone <= 10 ? pl->field[zone].card.id != 0 : zone == 0xB ? (int)pl->n_hand : zone == 0xD ? pl->n_d :
                        zone == 0xE ? (int)pl->n_grave : (int)pl->n_f;

            if (!(zones & bit)) {
                continue;
            }
            for (i = 0; i < count; i++) {
                HostRef r;

                r.p = q;
                r.zone = zone;
                r.i = i;
                r.uid = CARD_UID(*host_ref_card(&r));
                if ((zone == 0xB && host_is_self(a, &r)) || ((f[7] & 16) && host_is_self(a, &r)) || !host_filter(f, &r, p, now)) {
                    continue;
                }
                if (out != 0 && n < HOST_REFS) {
                    out[n] = r;
                }
                n++;
            }
        }
    }
    return out != 0 && n > HOST_REFS ? HOST_REFS : n;
}

/* The number of action s for player p now. */
static int host_step_amount(DuelAct *a, unsigned int p, const unsigned char *s, int now)
{
    int n = HOST_S16(s + 8);

    return s[6] ? n * host_collect(a, p, s[5], s[6], s + 36, now, 0) : n;
}

/* A card verb can do something to the card. */
static int host_verb_fits(DuelAct *a, unsigned int p, int verb, const HostRef *r)
{
    DuelCard *c = host_ref_card(r);
    DuelSlot *slot = &duel.players[r->p & 1].field[r->zone <= 10 ? r->zone : 0];

    if (host_is_self(a, r) && r->zone > 4) { /* a monster can choose itself on the field ("other" says no) */
        return 0;
    }
    if (r->zone <= 10 && duel_act_can_affect(a, r->p, r->zone, 1) == 0) {
        return 0;
    }
    switch (verb) {
    case HOST_VERB_SUMMON:
        if (!card_is_monster(c->id)) {
            return 0;
        }
        return r->zone == 0xE ? duel_grave_card_usable(p, r->p, r->i) != 0 : duel_card_dfac8(p, c->id, 0) != 0;
    case HOST_VERB_ATK:
    case HOST_VERB_DEF:
    case HOST_VERB_FACE_DOWN:
        return r->zone <= 4 && slot->faceup != 0;
    case HOST_VERB_FACE_UP:
        return r->zone <= 4 && slot->faceup == 0;
    case HOST_VERB_POSITION:
        return r->zone <= 4;
    case HOST_VERB_CONTROL:
        return r->zone <= 4 && r->p != p && duel_slot_ef098(r->p, r->zone) != 0 && duel_count_free_monster_zones(p) != 0;
    case HOST_VERB_BANISH:
        return r->zone != 0xE || duel_088DFE24(p, r->p) != 0;
    }
    return 1;
}

/* The cards action s can take now, into host_offer; seen: a bit for each instance that is done. */
static int host_step_cards(DuelAct *a, unsigned int p, const unsigned char *s, const unsigned char *seen)
{
    int n = host_collect(a, p, s[1], s[4], s + 16, 1, host_offer);
    int i, k = 0;

    for (i = 0; i < n; i++) {
        HostRef *r = &host_offer[i];

        if ((seen == 0 || !(seen[r->uid >> 3] >> (r->uid & 7) & 1)) && host_verb_fits(a, p, s[0], r)) {
            host_offer[k++] = *r;
        }
    }
    return host_offered = k;
}

static int host_effect_moment(DuelAct *a)
{
    return a->b3_4 == 3 ? HOST_MOMENT_MANUAL : a->b3_4 == 0 ? HOST_MOMENT_ACTIVATED : a->kind;
}

static const unsigned char *host_program_of(DuelAct *a)
{
    return host_card_program(a->id, host_effect_moment(a));
}

/* the player the effect belongs to */
static unsigned int host_effect_owner(DuelAct *a)
{
    return a->player ^ a->opp;
}

/* The first action asks for one card on the field: a target, chosen at the activation. */
static int host_effect_targeted(const unsigned char *g)
{
    const unsigned char *s = HOST_STEP(g, 0);

    return g != 0 && s[2] == HOST_PICK_CHOOSE && s[3] == 1 && s[4] != 0 && (s[4] & ~(HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP)) == 0 &&
           s[0] >= HOST_VERB_DESTROY && s[0] <= HOST_VERB_CONTROL;
}

static int host_effect_target(DuelAct *a, unsigned int p, int z)
{
    const unsigned char *g = host_program_of(a);
    const unsigned char *s;
    unsigned int own = host_effect_owner(a);
    HostRef r;

    if (g == 0 || z > 10) {
        return 0;
    }
    s = HOST_STEP(g, 0);
    if (!(s[4] & (z > 4 ? HOST_ZONE_SPELL_TRAP : HOST_ZONE_MONSTER)) || (s[1] != HOST_SIDE_BOTH && s[1] != (p == own ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) ||
        duel_act_can_target(a, p, z) == 0) {
        return 0;
    }
    r.p = p;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(duel.players[p & 1].field[z].card);
    /* the card that is Tributed to pay cannot be the target */
    if (g[3] == HOST_COST_TRIBUTE_SELF && p == a->player && z == a->zone) {
        return 0;
    }
    return host_filter(s + 16, &r, own, 1) && host_verb_fits(a, own, s[0], &r);
}

/* the note of host_effect_use: kind 1 with 0; a change of control is kind 1 with 2 and the player */
static int host_effect_used(DuelAct *a)
{
    unsigned int e;

    for (e = duel.players[a->player].field[a->zone].effects; e != 0; e = duel.effects[e].next) {
        if ((duel.effects[e].kind & 0xF) == 1 && duel.effects[e].src == a->id && duel.effects[e].arg == 0) {
            return 1;
        }
    }
    return 0;
}

/* The cards of p that can pay the cost, into host_offer. */
static int host_cost_cards(DuelAct *a, unsigned int p, const unsigned char *g, const unsigned char *seen)
{
    int zones = g[3] == HOST_COST_DISCARD ? HOST_ZONE_HAND : g[3] == HOST_COST_TRIBUTE ? HOST_ZONE_MONSTER :
                g[3] == HOST_COST_BANISH_GRAVE ? HOST_ZONE_GRAVEYARD : HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP;
    int n = host_collect(a, p, HOST_SIDE_SELF, zones, g + 16, 1, host_offer);
    int i, k = 0, t;

    for (i = 0; i < n; i++) {
        HostRef *r = &host_offer[i];

        if (host_is_self(a, r) || (seen != 0 && (seen[r->uid >> 3] >> (r->uid & 7) & 1))) {
            continue;
        }
        for (t = 0; t < a->n_targets && t < 5 && duel_act_target2(a, t) != r->uid; t++) {
        }
        if (t < a->n_targets && t < 5) {
            continue;
        }
        if (g[3] == HOST_COST_TRIBUTE && !duel_tributable(p, p, r->zone)) {
            continue;
        }
        if (g[3] == HOST_COST_BANISH_GRAVE && !duel_088DFE24(p, p)) {
            continue;
        }
        host_offer[k++] = *r;
    }
    return host_offered = k;
}

/* p can pay */
static int host_effect_affordable(DuelAct *a, unsigned int p, const unsigned char *g)
{
    int n = HOST_U16(g + 4);

    switch (g[3]) {
    case HOST_COST_NONE:
    case HOST_COST_TRIBUTE_SELF:
        return g[3] == HOST_COST_NONE || duel_tributable(p, a->player, a->zone);
    case HOST_COST_LIFE:
        return duel.players[p & 1].lp > n;
    case HOST_COST_DISCARD:
        if (!duel_hand_can_discard(p, n, a->uid, 0, 0)) { /* a Spell cannot pay with itself */
            return 0;
        }
        break;
    }
    return host_cost_cards(a, p, g, 0) >= n;
}

/* a Spell or Trap: what the opponent has just done (b: the link of the chain it answers) is what it waits for */
static int host_effect_moment_ok(DuelAct *a, DuelAct *b, unsigned int p, int when)
{
    switch (when) {
    case HOST_WHEN_THEY_ATTACK:
        return a->kind == HOST_MOMENT_ATTACK && a->idx != 0 && (unsigned int)duel_special.player[0] != p;
    case HOST_WHEN_THEY_SUMMON:
        return a->kind >= HOST_MOMENT_NORMAL_SUMMON && a->kind <= HOST_MOMENT_SPECIAL_SUMMON && a->x.s_player != p;
    case HOST_WHEN_THEY_ACTIVATE:
        return b != 0 && (unsigned int)(b->player ^ b->opp) != p;
    }
    return 1;
}

/* the monster that attacks or has just been Summoned, 0-4, or -1 when it is gone. q: its player */
static int host_effect_culprit(DuelAct *a, int when, unsigned int *q)
{
    int attacker = when == HOST_WHEN_THEY_ATTACK;
    int z = attacker ? duel_special.zone[0] : a->x.s_zone;
    unsigned int uid = attacker ? duel_special.uid : a->x.s_uid;

    *q = attacker ? duel_special.player[0] : a->x.s_player;
    return z >= 0 && z <= 4 && duel.players[*q & 1].field[z].card.id != 0 && CARD_UID(duel.players[*q & 1].field[z].card) == uid ? z : -1;
}

static int host_effect_cond(DuelAct *a, int b)
{
    const unsigned char *g = host_program_of(a);
    const unsigned char *s;
    unsigned int p = host_effect_owner(a);
    unsigned int q;
    int z, n;

    if (g == 0 || !host_effect_moment_ok(a, (DuelAct *)b, p, g[0])) {
        return 0;
    }
    /* once per turn: the note is on the zone until the end of the turn */
    if (a->b3_4 == 3 && host_effect_used(a)) {
        return 0;
    }
    if (g[6] != HOST_IF_NONE) {
        n = g[6] == HOST_IF_LIFE ? duel.players[(g[7] == HOST_SIDE_OPPONENT ? 1 - p : p) & 1].lp : host_collect(a, p, g[7], g[9], g + 36, 1, 0);
        if (g[8] ? n > (int)HOST_U16(g + 10) : n < (int)HOST_U16(g + 10)) {
            return 0;
        }
    }
    if (!host_effect_affordable(a, p, g)) {
        return 0;
    }
    s = HOST_STEP(g, 0);
    switch (s[0]) {
    case HOST_VERB_FUSION:
        return duel_088A6E5C(a, b);
    case HOST_VERB_RITUAL:
        return duel_088B23AC(a, b);
    case HOST_VERB_NEGATE:
        return 1;
    case HOST_VERB_DAMAGE:
    case HOST_VERB_GAIN_LP:
    case HOST_VERB_DRAW:
    case HOST_VERB_MILL:
        return host_step_amount(a, p, s, 1) > 0;
    case HOST_VERB_SUMMON:
        if (duel_phase_ok2(p) == 0 || (duel_count_free_monster_zones(p) == 0 && g[3] != HOST_COST_TRIBUTE && g[3] != HOST_COST_TRIBUTE_SELF &&
                                       g[3] != HOST_COST_SEND_FIELD)) {
            return 0;
        }
        break;
    }
    if (s[2] == HOST_PICK_CULPRIT) {
        z = host_effect_culprit(a, g[0], &q);
        return z >= 0 && duel_act_can_affect(a, q, z, 1) != 0;
    }
    if (s[2] == HOST_PICK_SELF || host_effect_targeted(g)) {
        return 1;                                  /* the engine counts what can be chosen */
    }
    return host_step_cards(a, p, s, 0) != 0;
}

/* the player may refuse */
static int host_effect_ask(DuelAct *a, int b)
{
    return HOST_EFFECT_OPTIONAL(HOST_U32(host_program_of(a))) ? duel_088619FC(a, b) : 1;
}

static void host_see(unsigned char *seen, unsigned int uid)
{
    seen[uid >> 3] |= 1 << (uid & 7);
}

/* The card of host_offer the list has given back, -1 when it is none of them. */
static int host_chosen(void)
{
    unsigned int uid = CARD_UID(*duel_0884C7CC());
    int i;

    for (i = 0; i < host_offered; i++) {
        if (host_offer[i].uid == uid) {
            return i;
        }
    }
    return -1;
}

static void host_move(unsigned int p, const HostRef *r, int to)
{
    DuelCard *c = host_ref_card(r);
    unsigned int to_p = to == 0xB ? c->owner : r->p;
    unsigned int at = to == 0xB ? duel.players[to_p & 1].n_hand : 0;

    duel_cmd(0x3F, (r->uid & 0x3FF) << 6 | ((r->p & 1) | r->zone << 1), (at & 0x3FF) << 6 | ((c->owner & 1) | (to & 0x1F) << 1), 0);
    duel_088AFD5C(0x24, 0);
}

/* One card that is not on the field. */
static void host_apply_pile(DuelAct *a, unsigned int p, int verb, const HostRef *r)
{
    DuelCard *c = host_ref_card(r);

    switch (verb) {
    case HOST_VERB_BANISH:
        if (r->zone == 0xB) {
            duel_088CACF0(r->p, c, 0);
        } else if (r->zone == 0xE) {
            duel_088CB400(r->p, c, 0);
        } else {
            host_move(p, r, 0xF);
        }
        break;
    case HOST_VERB_SEND:
        if (r->zone == 0xB) {
            duel_088CABF4(r->p, r->i, 0);
        } else {
            duel_088C626C(r->p, r->uid, r->p != p);
        }
        break;
    case HOST_VERB_TO_HAND:
        if (r->zone == 0xD) {
            duel_088CB55C(r->p, c, 1);
        } else {
            host_move(p, r, 0xB);
        }
        break;
    case HOST_VERB_TO_DECK:
        if (r->zone == 0xB) {
            duel_088CA384(r->p, r->i, 0);
        } else if (r->zone == 0xE) {
            duel_088CA428(r->p, r->uid, 0);
        } else {
            host_move(p, r, 0xD);
        }
        break;
    case HOST_VERB_SUMMON:
        if (duel_count_free_monster_zones(p) != 0 && duel_phase_ok2(p) != 0) {
            duel_088263A8(p, c, 1, a->id << 16);
        }
        break;
    }
}

/* The cards of the field in refs, together. */
static void host_apply_field(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *refs, int count)
{
    int verb = s[0];
    int amount = verb == HOST_VERB_ATK || verb == HOST_VERB_DEF ? host_step_amount(a, p, s, 1) : 0;
    unsigned int m = 0;
    int i;

    for (i = 0; i < count; i++) {
        unsigned int q = refs[i].p;
        int z = refs[i].zone;
        unsigned int points = amount < 0 ? -amount : amount;

        if (z > 10) {
            continue;
        }
        m |= 1 << (z + q * 16);
        switch (verb) {
        case HOST_VERB_RULE:                       /* until the end of the turn: an entry of kind 4 */
            duel_088C87D8(a, q, z, a->id, 4, HOST_U32(s + 12) & 0xFFFF);
            break;
        case HOST_VERB_ATK:
        case HOST_VERB_DEF:
            if (s[7] >> 1) {                       /* becomes N, doubled or halved: the difference from what it is now */
                DuelStats st;
                int cur, delta;

                duel_field_stats(q, z, &st);
                cur = verb == HOST_VERB_ATK ? st.atk : st.def;
                delta = s[7] >> 1 == 1 ? HOST_S16(s + 8) - cur : s[7] >> 1 == 2 ? cur : -(cur / 2);
                amount = delta;
                points = delta < 0 ? -delta : delta;
            }
            if (points != 0) {
                duel_088C87D8(a, q, z, a->id, s[7] & 1 ? 3 : 2, (points > 0x3FFF ? 0x3FFF : points) | (amount < 0 ? HOST_BOOST_DOWN : 0) |
                                                     (verb == HOST_VERB_DEF ? HOST_BOOST_DEF : 0));
            }
            break;
        case HOST_VERB_POSITION:
            duel_088C97F0(a, q, z, !duel.players[q & 1].field[z].faceup, 0);
            break;
        case HOST_VERB_FACE_DOWN:
            duel_088C9D24(a, q, z);
            break;
        case HOST_VERB_FACE_UP:
            duel_088C9344(a, q, z, 1);
            break;
        case HOST_VERB_CONTROL:
            duel_088C87D8(a, q, z, a->id, 1, 2 | p);
            break;
        }
    }
    if (m == 0) {
        return;
    }
    switch (verb) {
    case HOST_VERB_DESTROY:
        duel_088D13CC(a, m);
        break;
    case HOST_VERB_BANISH:
        duel_act_apply(a, m, 0xF, 0);
        break;
    case HOST_VERB_SEND:
        duel_act_apply(a, m, 0xE, 0);
        break;
    case HOST_VERB_TO_HAND:
        duel_act_apply(a, m, 0xB, 0);
        break;
    case HOST_VERB_TO_DECK:
        duel_act_apply(a, m, 0xD, 0);
        break;
    }
}

static void host_apply(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r)
{
    if (r->zone <= 10) {
        host_apply_field(a, p, s, r, 1);
    } else {
        host_apply_pile(a, p, s[0], r);
    }
}

/* The card itself, wherever it has gone. */
static int host_self_ref(DuelAct *a, HostRef *r)
{
    int i;

    r->uid = a->uid;
    r->i = 0;
    for (r->p = 0; r->p < 2; r->p++) {
        DuelPlayer *pl = &duel.players[r->p];

        for (i = 0; i <= 10; i++) {
            if (pl->field[i].card.id != 0 && CARD_UID(pl->field[i].card) == a->uid) {
                r->zone = i;
                return 1;
            }
        }
        if ((i = duel_grave_find_uid(r->p, a->uid)) >= 0) {
            r->zone = 0xE;
            r->i = i;
            return 1;
        }
    }
    return 0;
}

/* b: the link before this one */
static void host_effect_negate(DuelAct *a, DuelAct *b)
{
    if (b == 0) {
        return;
    }
    b->b4_1 = b->b4_2 = 1;
    b->b4_3 = !card_is_monster(b->id);         /* the card goes to the Graveyard: a monster stays */
    duel_088CBAA4(b->player, b->zone, b->uid);
    if (!card_is_monster(b->id) && b->zone <= 10) {
        duel_088D15B4(a, b->player, b->zone);
    }
}

/* What is left of an activation, or of the resolution of one. */
static struct {
    int k;                             /* action */
    int phase;                         /* of a card that is being chosen */
    int tossed;                        /* the coin or the die of the effect was thrown */
    int left;                          /* cards still to choose */
    int shuffle;                       /* a bit for each deck to shuffle at the end */
    unsigned char seen[64];
} host_run;

static void host_run_next(void)
{
    host_run.k++;
    host_run.phase = host_run.left = 0;
    duel_bzero(host_run.seen, sizeof host_run.seen);
}

/* The game's steps: 0x80 first, 0x7F while there is more to do. */
static int host_effect_resolve(DuelAct *a, int b)
{
    const unsigned char *g = host_program_of(a);
    const unsigned char *s;
    unsigned int p = host_effect_owner(a);
    unsigned int q;
    HostRef r;
    int i, n, z, verb;

    if (duel_step == 0x80) {
        duel_bzero(&host_run, sizeof host_run);
    }
    if (g == 0) {
        return 0;
    }
    if (host_run.k >= g[2]) {
        for (i = 0; i < 2; i++) {
            if (host_run.shuffle >> i & 1) {
                duel_088C78E0(i);
            }
        }
        return 0;
    }
    /* a coin or a die decides whether anything happens; the game shows the throw */
    if (g[12] != 0 && !host_run.tossed) {
        host_run.tossed = 1;
        if (g[12] == 1) {
            n = duel_rand(2);
            duel_cmd((p ? 0x8000 : 0) | 0x5C, a->id, 1 | 1 << 8, n);
        } else {
            n = duel_rand(6) + 1;
            duel_cmd((p ? 0x8000 : 0) | 0x5D, a->id, n, 0);
        }
        if (g[12] == 1 ? n == 0 : n < g[13]) {
            host_run.k = g[2];                 /* nothing left to do */
        }
        return 0x7F;
    }
    s = HOST_STEP(g, host_run.k);
    verb = s[0];
    switch (verb) {
    case HOST_VERB_FUSION:
        return duel_088A6F00(a, b);
    case HOST_VERB_RITUAL:
        return duel_088B2460(a);
    case HOST_VERB_NEGATE:
        host_effect_negate(a, (DuelAct *)b);
        break;
    case HOST_VERB_DAMAGE:
    case HOST_VERB_GAIN_LP:
    case HOST_VERB_DRAW:
    case HOST_VERB_MILL:
        n = host_step_amount(a, p, s, 1);          /* counted now: the field may have changed since the activation */
        for (i = 0; i < 2 && n > 0; i++) {
            if (s[1] != HOST_SIDE_BOTH && s[1] != i) {
                continue;
            }
            q = i == HOST_SIDE_SELF ? p : 1 - p;
            if (verb == HOST_VERB_DAMAGE) {
                duel_088C4604(a, q, n);
            } else if (verb == HOST_VERB_GAIN_LP) {
                duel_088C5424(q, n);
            } else if (verb == HOST_VERB_DRAW) {
                duel_088C5510(q, n, 1);
            } else {
                duel_088C625C(q, n, q != p);
            }
        }
        break;
    default:
        if (s[2] == HOST_PICK_SELF) {
            if (host_self_ref(a, &r)) {
                host_apply(a, p, s, &r);
            }
            break;
        }
        if (s[2] == HOST_PICK_CULPRIT) {
            z = host_effect_culprit(a, g[0], &q);
            if (z >= 0 && duel_act_can_affect(a, q, z, 1) != 0) {
                r.p = q;
                r.zone = z;
                r.i = 0;
                r.uid = CARD_UID(duel.players[q & 1].field[z].card);
                if (verb == HOST_VERB_DESTROY) {
                    duel_088D14B8(a, q, z);
                } else {
                    host_apply(a, p, s, &r);
                }
            }
            break;
        }
        if (host_run.k == 0 && host_effect_targeted(g)) {
            unsigned int at;

            if (duel_088A9008(a, 0, &at) != 0 && duel_0884E440(a, at & 0xFF, at >> 8 & 0xFF) != 0) {
                r.p = at & 0xFF;
                r.zone = at >> 8 & 0xFF;
                r.i = 0;
                r.uid = CARD_UID(duel.players[r.p & 1].field[r.zone].card);
                host_apply(a, p, s, &r);
                if (verb == HOST_VERB_TO_DECK) {
                    host_run.shuffle |= 1 << r.p;
                }
            }
            break;
        }
        if (host_run.phase == 1) {                             /* the list opens */
            duel_0884C588(p, 6, a->id, HOST_LIST_PICKS);
            host_run.phase = 2;
            return 0x7F;
        }
        n = host_step_cards(a, p, s, host_run.seen);
        if (s[2] == HOST_PICK_ALL) {
            int field = 0;

            while (field < n && host_offer[field].zone > 10) {
                field++;
            }
            if (field < n) {                                   /* those of the field together */
                for (i = 0; i < n; i++) {
                    if (host_offer[i].zone <= 10) {
                        host_see(host_run.seen, host_offer[i].uid);
                        if (verb == HOST_VERB_TO_DECK) {
                            host_run.shuffle |= 1 << host_offer[i].p;
                        }
                    }
                }
                host_apply_field(a, p, s, host_offer, n);
                return 0x7F;
            }
            i = 0;                                             /* the others one by one: their places move */
        } else {
            if (host_run.phase == 0) {
                host_run.left = s[3];
            }
            if (s[2] == HOST_PICK_CHOOSE) {
                if (host_run.phase != 2) {
                    if (n != 0) {
                        duel_0884ACD8(p, 0x5E);
                        host_run.phase = 1;
                        return 0x7F;
                    }
                }
                i = host_run.phase == 2 ? host_chosen() : -1;
                if (i < 0) {
                    n = 0;
                }
            } else {
                i = n != 0 ? duel_rand(n) : 0;
                host_run.phase = 3;
            }
        }
        if (n == 0) {
            break;
        }
        r = host_offer[i];
        host_see(host_run.seen, r.uid);
        host_apply(a, p, s, &r);
        if (verb == HOST_VERB_TO_DECK || (r.zone == 0xD && (verb == HOST_VERB_TO_HAND || verb == HOST_VERB_SUMMON || verb == HOST_VERB_BANISH || verb == HOST_VERB_SEND))) {
            host_run.shuffle |= 1 << r.p;
        }
        if (s[2] == HOST_PICK_ALL) {
            return 0x7F;
        }
        if (--host_run.left > 0) {
            if (host_run.phase == 2) {
                host_run.phase = 4;                            /* choose the next one */
            }
            return 0x7F;
        }
        break;
    }
    host_run_next();
    return 0x7F;
}

/* The activation: the target, then the cost; both are used up even by an effect that is negated. */
static struct {
    int stage;
    int phase;
    int paid;
    unsigned char seen[64];
} host_pay;

static int host_effect_use(DuelAct *a, int b)
{
    const unsigned char *g = host_program_of(a);
    unsigned int p = host_effect_owner(a);
    int n, i;

    if (duel_w_08914908 == 0) {
        duel_bzero(&host_pay, sizeof host_pay);
    }
    if (g == 0) {
        return 1;
    }
    if (host_pay.stage == 0) {
        if (host_effect_targeted(g) && duel_088AA1C0(a, b) == 0) {
            return 0;
        }
        host_pay.stage = 1;
        duel_w_08914908 = 100;
    }
    n = HOST_U16(g + 4);
    switch (g[3]) {
    case HOST_COST_LIFE:
        duel_088C4564(p, n);
        break;
    case HOST_COST_TRIBUTE_SELF:
        duel_088D1AC8(a->player, a->zone);
        return 1;                                  /* the zone is free: nothing to write on it */
    case HOST_COST_DISCARD:
        if (host_filter_any(g + 16)) {             /* any card: the game asks for them on the hand itself */
            duel_08832710(p, n, 0, 0);
            break;
        }
        /* fall through */
    case HOST_COST_TRIBUTE:
    case HOST_COST_BANISH_GRAVE:
    case HOST_COST_SEND_FIELD:
        if (host_pay.paid >= n) {
            break;
        }
        if (host_pay.phase == 0) {
            if (host_cost_cards(a, p, g, host_pay.seen) == 0) {
                break;
            }
            duel_0884ACD8(p, 0x5E);
            host_pay.phase = 1;
            return 0;
        }
        if (host_pay.phase == 1) {
            host_cost_cards(a, p, g, host_pay.seen);
            duel_0884C588(p, 6, a->id, HOST_LIST_PICKS);
            host_pay.phase = 2;
            return 0;
        }
        host_cost_cards(a, p, g, host_pay.seen);
        i = host_chosen();
        if (i < 0) {
            break;
        }
        host_see(host_pay.seen, host_offer[i].uid);
        if (g[3] == HOST_COST_TRIBUTE) {
            duel_088D1AC8(host_offer[i].p, host_offer[i].zone);
        } else if (g[3] == HOST_COST_DISCARD) {
            duel_088CABF4(p, host_offer[i].i, 0);
        } else if (g[3] == HOST_COST_BANISH_GRAVE) {
            duel_088CB400(p, host_ref_card(&host_offer[i]), 0);
        } else {
            duel_act_apply(a, 1 << (host_offer[i].zone + p * 16), 0xE, 0);
        }
        host_pay.paid++;
        host_pay.phase = 0;
        if (host_pay.paid < n) {
            return 0;
        }
        break;
    }
    if (a->b3_4 == 3) {
        duel_088C87A8(a->player, a->zone, a->id, 1, 0);
    }
    return 1;
}

/* ---- what the continuous effects do, for duel_field_stats and host_slot_rule */

/* Adds what the passive actions of card q,i give to monster p,z through the picks of `pick`. */
static void host_stats_add(unsigned int p, int z, unsigned int q, int i, int when, int pick, int *atk, int *def)
{
    DuelCard *source = &duel.players[q & 1].field[i].card;
    DuelAct a = { 0 };
    HostRef r;
    int e, k;

    a.id = source->id;
    a.player = q;
    a.zone = i;
    a.uid = CARD_UID(*source);
    r.p = p;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(duel.players[p & 1].field[z].card);
    for (e = 0; e < HOST_EFFECTS; e++) {
        const unsigned char *g = host_card_program_at(a.id, e);

        for (k = 0; g != 0 && g[0] == when && k < g[2]; k++) {
            const unsigned char *s = HOST_STEP(g, k);

            if (s[2] != pick || (s[0] != HOST_VERB_ATK && s[0] != HOST_VERB_DEF)) {
                continue;
            }
            if (pick == HOST_PICK_ALL && ((s[1] != HOST_SIDE_BOTH && s[1] != (p == q ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) ||
                                          ((s[16 + 7] & 16) && r.uid == a.uid) || !host_filter(s + 16, &r, q, 0))) {
                continue;
            }
            *(s[0] == HOST_VERB_ATK ? atk : def) += host_step_amount(&a, q, s, 0);
        }
    }
}

void host_stats_own(unsigned int p, int z, int *atk, int *def)
{
    host_stats_add(p, z, p, z, HOST_WHEN_ALWAYS, HOST_PICK_SELF, atk, def);
}

void host_stats_field(unsigned int p, int z, unsigned int q, int i, int *atk, int *def)
{
    host_stats_add(p, z, q, i, HOST_WHEN_ALWAYS, HOST_PICK_ALL, atk, def);
}

void host_stats_equip(unsigned int p, int z, unsigned int q, int i, int *atk, int *def)
{
    host_stats_add(p, z, q, i, HOST_WHEN_EQUIPPED, HOST_PICK_EQUIPPED, atk, def);
}

/* a passive action of card q,i gives the rule to monster p,z */
static int host_rule_from(unsigned int p, int z, unsigned int q, int i, int when, int pick, int rule)
{
    DuelCard *source = &duel.players[q & 1].field[i].card;
    HostRef r;
    int e, k;

    r.p = p;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(duel.players[p & 1].field[z].card);
    for (e = 0; e < HOST_EFFECTS; e++) {
        const unsigned char *g = host_card_program_at(source->id, e);

        for (k = 0; g != 0 && g[0] == when && k < g[2]; k++) {
            const unsigned char *s = HOST_STEP(g, k);

            if (s[2] != pick || s[0] != HOST_VERB_RULE || !(HOST_U32(s + 12) >> rule & 1)) {
                continue;
            }
            if (pick != HOST_PICK_ALL || ((s[1] == HOST_SIDE_BOTH || s[1] == (p == q ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) &&
                                          !((s[16 + 7] & 16) && r.uid == CARD_UID(*source)) && host_filter(s + 16, &r, q, 0))) {
                return 1;
            }
        }
    }
    return 0;
}

int host_slot_rule(unsigned int p, int z, int rule)
{
    static int inside;                 /* a filter asks the game for the monster's type, which asks for rules */
    DuelSlot *s = &duel.players[p & 1].field[z];
    unsigned int e;
    unsigned int q;
    int i, found = 0;

    if (z > 4 || s->card.id == 0) {
        return 0;
    }
    for (e = s->effects; e != 0; e = duel.effects[e].next) { /* rules an effect gave until the end of the turn */
        if ((duel.effects[e].kind & 0xF) == 4 && host_card_slot(duel.effects[e].src) >= 0 && duel.effects[e].arg >> rule & 1) {
            return 1;
        }
    }
    if (SLOT_ACTIVE(s) && (host_card_rule(s->card.id, rule) || host_rule_from(p, z, p, z, HOST_WHEN_ALWAYS, HOST_PICK_SELF, rule))) {
        return 1;
    }
    if (rule != HOST_RULE_UNAFFECTED_BY_SPELLS) { /* not from a Spell: it would not reach the monster either */
        for (e = s->effects; e != 0; e = duel.effects[e].next) { /* its Equip Spells: entries of kind 10 */
            unsigned int sp = EFF_PLAYER(&duel.effects[e]) & 1;
            int sz = EFF_ZONE(&duel.effects[e]);

            if ((duel.effects[e].kind & 0xF) == 10 && SLOT_ACTIVE(&duel.players[sp].field[sz]) &&
                (host_card_rule(duel.players[sp].field[sz].card.id, rule) || host_rule_from(p, z, sp, sz, HOST_WHEN_EQUIPPED, HOST_PICK_EQUIPPED, rule))) {
                return 1;
            }
        }
    }
    if (inside) {
        return 0;
    }
    inside = 1;
    for (q = 0; q < 2 && !found; q++) {
        for (i = 0; i <= 10 && !found; i++) {
            if (duel.players[q].field[i].card.id != 0 && SLOT_ACTIVE(&duel.players[q].field[i]) && (rule != HOST_RULE_UNAFFECTED_BY_SPELLS || i <= 4)) {
                found = host_rule_from(p, z, q, i, HOST_WHEN_ALWAYS, HOST_PICK_ALL, rule);
            }
        }
    }
    inside = 0;
    return found;
}

/* An Equip Spell: any face-up monster. The game keeps the link, and sends the Spell away when the monster leaves. */
static int host_equip_target(DuelAct *a, unsigned int p, int z)
{
    return z <= 4 && duel_act_can_target(a, p, z) != 0 && duel.players[p & 1].field[z].card.id != 0 && duel.players[p & 1].field[z].faceup != 0;
}

static int host_equip_use(DuelAct *a, int b)
{
    return duel_088AA1C0(a, b);
}

static int host_equip_resolve(DuelAct *a, int b)
{
    unsigned int at;

    if (a->uid != CARD_UID(duel.players[a->player].field[a->zone].card)) {
        return 0;
    }
    if (duel_088A9008(a, 0, &at) != 0 && duel_0884E440(a, at & 0xFF, at >> 8 & 0xFF) != 0) {
        duel_088C8B70(a->player, a->player | a->zone << 8, at);
    } else {
        a->b4_3 = 1;                                             /* to the Graveyard */
    }
    return 0;
}

/* A Continuous or Field Spell only has to be there. */
static int host_stay_resolve(DuelAct *a, int b)
{
    return 0;
}

static DuelCardDesc *host_effect_desc(DuelAct *a)
{
    /* with a filter for targets the engine wants at least one before it activates the effect */
    static DuelCardDesc plain = { 0, host_effect_resolve, 0, host_effect_cond, host_effect_ask, host_effect_use };
    static DuelCardDesc targeted = { 0, host_effect_resolve, host_effect_target, host_effect_cond, host_effect_ask, host_effect_use };
    static DuelCardDesc equip = { 0, host_equip_resolve, host_equip_target, 0, 0, host_equip_use };
    static DuelCardDesc stays = { 0, host_stay_resolve, 0, 0, 0, 0 };
    const unsigned char *g = host_program_of(a);   /* b3_4: 0 activates a Spell or Trap, 1 on the field, 2 where it went, 3 by hand */

    if (a->b3_4 == 0 && host_card_kind(a->id) < HOST_CARD_SPELL) {
        return 0;
    }
    if (g == 0) {
        return a->b3_4 != 0 ? 0 : card_get_prop5_hi(a->id) == 3 ? &equip : &stays;
    }
    return host_effect_targeted(g) ? &targeted : &plain;
}

#endif
