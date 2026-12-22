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
unsigned int duel_088D13CC(DuelAct *a, unsigned int mask); /* destroy the zones of a mask */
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
void duel_088C78E0(unsigned int p);                              /* shuffle the deck */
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

/* The amount of effect e of player p now. Also called by duel_field_stats. */
int host_effect_amount(unsigned int e, unsigned int p)
{
    int n = HOST_EFFECT_AMOUNT(e);

    switch (HOST_EFFECT_PER(e)) {
    case HOST_PER_OWN_GRAVEYARD:
        return n * duel_grave_count_monsters(p);
    case HOST_PER_OWN_HAND:
        return n * (int)duel.players[p & 1].n_hand;
    case HOST_PER_THEIR_FIELD:
        return n * duel_count_monsters(1 - p);
    }
    return n;
}

static int host_card_rule(int id, int action)
{
    int i;

    for (i = 0; i < HOST_EFFECTS; i++) {
        if (HOST_EFFECT_ACTION(host_card_effect_at(id, i)) == action) {
            return 1;
        }
    }
    return 0;
}

int host_slot_rule(unsigned int p, int z, int action)
{
    DuelSlot *s = &duel.players[p & 1].field[z];
    unsigned int e;

    if (z > 4 || s->card.id == 0) {
        return 0;
    }
    if (SLOT_ACTIVE(s) && host_card_rule(s->card.id, action)) {
        return 1;
    }
    for (e = s->effects; e != 0; e = duel.effects[e].next) { /* its Equip Spells: entries of kind 10 */
        DuelSlot *q = &duel.players[EFF_PLAYER(&duel.effects[e]) & 1].field[EFF_ZONE(&duel.effects[e])];

        if ((duel.effects[e].kind & 0xF) == 10 && SLOT_ACTIVE(q) && host_card_rule(q->card.id, action)) {
            return 1;
        }
    }
    return 0;
}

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

/* The cards of p that card id lets him choose: Fusion Monsters (0), HOST_LIST_REVIVE, HOST_LIST_MATERIAL, or the monsters of the deck up
   to a level. The number of an archetype can stand above bit 16 (HOST_LIST_OF). */
#define HOST_LIST_OF(n) ((n) << 16)
#define HOST_LIST_FUSION 0
#define HOST_LIST_REVIVE 0x100
void host_effect_list(unsigned int p, int id, int what)
{
    int group = what >> 16;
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

    if (what == HOST_LIST_REVIVE) {
        for (i = 0; i < duel.players[p & 1].n_grave; i++) {
            if (card_is_monster(duel.players[p & 1].grave[i].id) && host_in_archetype(duel.players[p & 1].grave[i].id, group) && duel_grave_card_usable(p, p, i)) {
                duel_088BFC64(p, 0xE, i);
            }
        }
        return;
    }
    for (i = 0; i < (unsigned int)duel.players[p & 1].n_d; i++) {
        int c = duel.players[p & 1].zone_d[i].id;

        if (card_is_monster(c) && card_get_level(c) <= what && host_in_archetype(c, group)) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

static int host_effect_moment(DuelAct *a)
{
    return a->b3_4 == 3 ? HOST_MOMENT_MANUAL : a->b3_4 == 0 ? HOST_MOMENT_ACTIVATED : a->kind;
}

static unsigned int host_effect_of(DuelAct *a)
{
    return host_card_effect(a->id, host_effect_moment(a));
}

/* the archetype its cards have to be of, for the lists */
static int host_effect_group(DuelAct *a)
{
    return HOST_LIST_OF(host_card_group(a->id, host_effect_moment(a)));
}

/* the player the effect belongs to */
static unsigned int host_effect_owner(DuelAct *a)
{
    return a->player ^ a->opp;
}

static unsigned int host_effect_monsters(DuelAct *a, unsigned int p)
{
    unsigned int m = 0;
    int z;

    for (z = 0; z <= 4; z++) {
        if (duel.players[p & 1].field[z].card.id != 0 && duel_act_can_affect(a, p, z, 1) != 0) {
            m |= 1 << (z + p * 16);
        }
    }
    return m;
}

static int host_effect_targeted(unsigned int e)
{
    return HOST_EFFECT_ACTION(e) >= HOST_ACTION_DESTROY_ONE && HOST_EFFECT_ACTION(e) <= HOST_ACTION_DESTROY_SPELL_TRAP;
}

/* what can be chosen: a monster, or a Spell or Trap, of the opponent, or a face-up monster of the player to make it stronger */
static int host_effect_target(DuelAct *a, unsigned int p, int z)
{
    int own = p == host_effect_owner(a);
    int action = HOST_EFFECT_ACTION(host_effect_of(a));

    if (z > 10 || (z > 4) != (action == HOST_ACTION_DESTROY_SPELL_TRAP) || duel_act_can_target(a, p, z) == 0) {
        return 0;
    }
    if (action != HOST_ACTION_BOOST_ATK && action != HOST_ACTION_BOOST_DEF) {
        return !own;
    }
    return own && duel.players[p & 1].field[z].faceup && host_in_archetype(duel.players[p & 1].field[z].card.id, host_card_group(a->id, host_effect_moment(a))) &&
           !(p == a->player && z == a->zone && HOST_COST_KIND(host_card_cost(a->id, host_effect_moment(a))) == HOST_COST_TRIBUTE);
}

/* the note of host_effect_use: kind 1, a stronger monster has entries of kind 2 with the same number */
static int host_effect_used(DuelAct *a)
{
    unsigned int e;

    for (e = duel.players[a->player].field[a->zone].effects; e != 0; e = duel.effects[e].next) {
        if ((duel.effects[e].kind & 0xF) == 1 && duel.effects[e].src == a->id) {
            return 1;
        }
    }
    return 0;
}

/* p can pay */
static int host_effect_affordable(DuelAct *a, unsigned int p)
{
    unsigned int c = host_card_cost(a->id, host_effect_moment(a));

    switch (HOST_COST_KIND(c)) {
    case HOST_COST_LIFE:
        return duel.players[p & 1].lp > (int)HOST_COST_AMOUNT(c);
    case HOST_COST_DISCARD:
        return duel_hand_can_discard(p, HOST_COST_AMOUNT(c), a->uid, 0, 0); /* a Spell cannot pay with itself */
    case HOST_COST_TRIBUTE:
        return duel_tributable(p, a->player, a->zone);
    }
    return 1;
}

/* a Spell or Trap: what the opponent has just done (b: the link of the chain it answers) is what it waits for */
static int host_effect_moment_ok(DuelAct *a, DuelAct *b, unsigned int p)
{
    switch (HOST_EFFECT_WHEN(host_effect_of(a))) {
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
static int host_effect_culprit(DuelAct *a, unsigned int e, unsigned int *q)
{
    int attacker = HOST_EFFECT_ACTION(e) == HOST_ACTION_DESTROY_ATTACKER;
    int z = attacker ? duel_special.zone[0] : a->x.s_zone;
    unsigned int uid = attacker ? duel_special.uid : a->x.s_uid;

    *q = attacker ? duel_special.player[0] : a->x.s_player;
    return z >= 0 && z <= 4 && duel.players[*q & 1].field[z].card.id != 0 && CARD_UID(duel.players[*q & 1].field[z].card) == uid ? z : -1;
}

static int host_effect_cond(DuelAct *a, int b)
{
    unsigned int e = host_effect_of(a);
    unsigned int p = host_effect_owner(a);
    unsigned int q;
    int z;

    if (e == 0 || !host_effect_moment_ok(a, (DuelAct *)b, p)) {
        return 0;
    }
    /* once per turn: the note is on the zone until the end of the turn */
    if (a->b3_4 == 3 && host_effect_used(a)) {
        return 0;
    }
    if (!host_effect_affordable(a, p)) {
        return 0;
    }
    switch (HOST_EFFECT_ACTION(e)) {
    case HOST_ACTION_DESTROY_ALL:
        return host_effect_monsters(a, 1 - p) != 0;
    case HOST_ACTION_REVIVE:
        return duel_phase_ok2(p) != 0 && duel_088BFFD8(p, a->id, HOST_LIST_REVIVE | host_effect_group(a)) != 0 &&
               (duel_count_free_monster_zones(p) != 0 || HOST_COST_KIND(host_card_cost(a->id, host_effect_moment(a))) == HOST_COST_TRIBUTE);
    case HOST_ACTION_SEARCH:
        return duel_088BFFD8(p, a->id, HOST_EFFECT_AMOUNT(e) | host_effect_group(a)) != 0;
    case HOST_ACTION_DESTROY_ATTACKER:
    case HOST_ACTION_DESTROY_SUMMONED:
        z = host_effect_culprit(a, e, &q);
        return z >= 0 && duel_act_can_affect(a, q, z, 1) != 0;
    case HOST_ACTION_NEGATE:
        return 1;
    case HOST_ACTION_FUSION:
        return duel_088A6E5C(a, b);
    case HOST_ACTION_RITUAL:
        return duel_088B23AC(a, b);
    }
    if (host_effect_targeted(e)) {
        return 1;                                  /* the engine counts what can be chosen */
    }
    if (HOST_EFFECT_PER(e) == HOST_PER_OWN_HAND && duel_hand_find_uid(p, a->uid) >= 0) {
        return duel.players[p & 1].n_hand > 1;     /* a Spell of the hand will not be there any more */
    }
    return host_effect_amount(e, p) > 0;
}

/* the player may refuse */
static int host_effect_ask(DuelAct *a, int b)
{
    return HOST_EFFECT_OPTIONAL(host_effect_of(a)) ? duel_088619FC(a, b) : 1;
}

/* one monster of the own Graveyard; 0 while the list is open */
static int host_effect_choose_dead(DuelAct *a)
{
    unsigned int p = host_effect_owner(a);

    switch (duel_w_08914908) {
    case 0:
        duel_0884ACD8(p, 0x5E);
        duel_w_08914908++;
        return 0;
    case 1:
        duel_0884C588(p, 6, a->id, HOST_LIST_REVIVE | host_effect_group(a));
        duel_w_08914908++;
        return 0;
    }
    duel_088A8EA0(a, duel_0884C7CC()->owner, duel_0884C804(), CARD_UID(*duel_0884C7CC()));
    return 1;
}

/* the target is chosen, the cost is paid and the turn's use is spent when it is activated: a negated effect is used up too */
static int host_effect_use(DuelAct *a, int b)
{
    unsigned int cost = host_card_cost(a->id, host_effect_moment(a));
    unsigned int p = host_effect_owner(a);

    if (host_effect_targeted(host_effect_of(a)) && duel_088AA1C0(a, b) == 0) {
        return 0;
    }
    if (HOST_EFFECT_ACTION(host_effect_of(a)) == HOST_ACTION_REVIVE && host_effect_choose_dead(a) == 0) {
        return 0;
    }
    switch (HOST_COST_KIND(cost)) {
    case HOST_COST_LIFE:
        duel_088C4564(p, HOST_COST_AMOUNT(cost));
        break;
    case HOST_COST_DISCARD:
        duel_08832710(p, HOST_COST_AMOUNT(cost), 0, 0);
        break;
    case HOST_COST_TRIBUTE:
        duel_088D1AC8(a->player, a->zone);
        return 1;                                  /* the zone is free: nothing to write on it */
    }
    if (a->b3_4 == 3) {
        duel_088C87A8(a->player, a->zone, a->id, 1, 0);
    }
    return 1;
}

static void host_effect_on_target(DuelAct *a, unsigned int e, unsigned int p, int z)
{
    switch (HOST_EFFECT_ACTION(e)) {
    case HOST_ACTION_DESTROY_ONE:
    case HOST_ACTION_DESTROY_SPELL_TRAP:
        duel_088D147C(a, p, z);
        break;
    case HOST_ACTION_BANISH_ONE:
        duel_088D1684(a, p, z, 0);
        break;
    case HOST_ACTION_RETURN_ONE:
        duel_088D1858(a, p, z);
        break;
    case HOST_ACTION_BOOST_ATK:
        duel_088C87D8(a, p, z, a->id, 2, HOST_EFFECT_AMOUNT(e));
        break;
    case HOST_ACTION_BOOST_DEF:
        duel_088C87D8(a, p, z, a->id, 2, HOST_EFFECT_AMOUNT(e) | HOST_BOOST_DEF);
        break;
    }
}

static void host_effect_revive(DuelAct *a, unsigned int p)
{
    int i = a->n_targets != 0 ? duel_grave_find_uid(p, duel_act_target2(a, 0)) : -1;

    if (i >= 0 && duel_count_free_monster_zones(p) != 0 && duel_phase_ok2(p) != 0) {
        duel_088263A8(p, &duel.players[p & 1].grave[i], 1, a->id << 16);
    }
}

/* The next step of the engine's effects, 0 = done. */
static int host_effect_search(DuelAct *a, unsigned int p, int what)
{
    switch (duel_step) {
    case 0x80:
        if (duel_088BFF78(p, a->id, what) == 0) {
            return 0;
        }
        duel_0884ACD8(p, 0x5E);
        return 0x7F;
    case 0x7F:
        duel_0884C588(p, 6, a->id, what);
        return 0x7E;
    case 0x7E:
        duel_088CB55C(p, duel_0884C7CC(), 1);
        return 0x7D;
    case 0x7D:
        duel_088C78E0(p);
        break;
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

static int host_effect_resolve(DuelAct *a, int b)
{
    unsigned int e = host_effect_of(a);
    unsigned int p = host_effect_owner(a);
    int n = host_effect_amount(e, p);              /* counted now: the field may have changed since the activation */
    unsigned int at;
    unsigned int q;
    int z;

    if (host_effect_targeted(e)) {
        if (duel_088A9008(a, 0, &at) != 0 && duel_0884E440(a, at & 0xFF, at >> 8 & 0xFF) != 0) {
            host_effect_on_target(a, e, at & 0xFF, at >> 8 & 0xFF);
        }
        return 0;
    }

    switch (HOST_EFFECT_ACTION(e)) {
    case HOST_ACTION_DAMAGE:
        duel_088C4604(a, 1 - p, n);
        break;
    case HOST_ACTION_GAIN_LP:
        duel_088C5424(p, n);
        break;
    case HOST_ACTION_DRAW:
        duel_088C5510(p, n, 1);
        break;
    case HOST_ACTION_DESTROY_ALL:
        duel_088D13CC(a, host_effect_monsters(a, 1 - p));
        break;
    case HOST_ACTION_REVIVE:
        host_effect_revive(a, p);
        break;
    case HOST_ACTION_SEARCH:
        return host_effect_search(a, p, HOST_EFFECT_AMOUNT(e) | host_effect_group(a));
    case HOST_ACTION_DESTROY_ATTACKER:
    case HOST_ACTION_DESTROY_SUMMONED:
        z = host_effect_culprit(a, e, &q);
        if (z >= 0) {
            duel_088D14B8(a, q, z);
        }
        break;
    case HOST_ACTION_NEGATE:
        host_effect_negate(a, (DuelAct *)b);
        break;
    case HOST_ACTION_FUSION:
        return duel_088A6F00(a, b);
    case HOST_ACTION_RITUAL:
        return duel_088B2460(a);
    }
    return 0;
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
    unsigned int e = host_effect_of(a);            /* b3_4: 0 activates a Spell or Trap, 1 on the field, 2 where it went, 3 by hand */

    if (a->b3_4 == 0 && host_card_kind(a->id) < HOST_CARD_SPELL) {
        return 0;
    }
    if (e == 0) {
        return a->b3_4 != 0 ? 0 : card_get_prop5_hi(a->id) == 3 ? &equip : &stays;
    }
    return host_effect_targeted(e) ? &targeted : &plain;
}

#endif
