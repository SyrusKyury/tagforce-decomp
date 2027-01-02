/* Effects of the player's own cards in the game's duel. Only for the port; included once, by src/libduel_eng/card_desc.c, after
   DuelCardDesc.

   A card of the game has its handlers in tables sorted by number. A card of the player has a few words (platform/pc/cards.c) that say
   when, what and how much, and one set of handlers here reads them. Everything a handler does goes through the functions the
   game's cards use, so protections, answers and the presentation are the game's.

   Where the moments come from: a summon posts its trigger in duel_ai_atk_update (kinds 6 normal, 7 flip, 8 special), a card that
   leaves the field in duel_088CC8EC (kind 0x16, one of the two cards of a battle). A manual effect is looked up in table 3. */
#ifndef HOST_EFFECTS_H
#define HOST_EFFECTS_H

#include "host_script.h"
#include "host_clips.h"
#include "host_choices.h"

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
int card_get_special_group(int id);
int card_get_level(int id);
extern int duel_step;                                            /* of the effect that resolves: 0x80 first */
extern int duel_w_08914908;                                      /* of host_effect_use */

int duel_grave_count_monsters(unsigned int p);
int duel_count_monsters(unsigned int p);

int duel_088D15B4(DuelAct *a, unsigned int p, int z);            /* destroy the card of a negated link */
void duel_088CBAA4(unsigned int p, int z, int uid);              /* its effect is negated */
void duel_088C8B78(unsigned int p, unsigned short loc, unsigned short t, int k);
unsigned short duel_slot_e1854(unsigned int p, int z);           /* the monster a card is equipped to, 0xFFFF none */
unsigned short duel_slot_src_attr8(unsigned int p, int z, int active);
int duel_has_st_12be(unsigned int p);                            /* Toon World */
void duel_088C8B70(unsigned int p, unsigned short loc, unsigned short t); /* equips the card at loc to the monster at t */
int duel_088A6B5C(unsigned int p, int id);                       /* p has the materials of Fusion Monster id */
int duel_088A6E5C(DuelAct *a, int b);                            /* Fusion Spell: can be activated, resolves */
int duel_088A6F00(DuelAct *a, int b);
int duel_088B23AC(DuelAct *a, int b);                            /* Ritual Spell: the same */
int duel_088B2460(DuelAct *a);
unsigned int duel_act_apply(DuelAct *a, unsigned int mask, int kind, unsigned int flags); /* sends the zones of a mask to a pile */
/* From the hand to the Graveyard. (duel_088CABF4 shows a Tribute.) */
void duel_088CAB04(unsigned int p, int i, int by_opponent);      /* discarded by an effect */
void duel_088CABA8(unsigned int p, int i);                       /* discarded as a cost */
void duel_088CAE24(unsigned int p, DuelCard *c, int a);          /* sent. Also: a material; one of the Graveyard is banished */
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
int duel_088D1BEC(unsigned int p, int z, int q, int id);              /* sends it to the Graveyard, by card id of q */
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
void duel_088C77EC(unsigned int p, int uid);
void duel_088C4508(unsigned int p, int id);
int duel_088D1438(unsigned int p, int z, int a, int b);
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
int duel_0884F30C(unsigned int code, int uid, int arg);          /* posts an effect: 1 when it can be activated */
void duel_08832960(unsigned int p, int id, int value);            /* the other player reads what was declared: a type (0x1357), an attribute (0x171F) */
void duel_08832974(unsigned int p, int id, int value);            /* a name (0x1368), a kind of card (0x15A5) */
int duel_0884AF34(int msg, int mask);                             /* asks for a type */
int duel_0884AF48(int msg, unsigned short n, unsigned short mask);             /* for an attribute */
int duel_0884AFD8(int msg, unsigned short b, unsigned int low, unsigned int high);
void duel_0884ADAC(int msg, int a, int b, int c, int d, unsigned int on);
int duel_0884AD18(int msg);                                      /* a question with yes and no; duel_w_08919624 has the answer */
extern int duel_w_08919624;
extern int duel_player_type[2];
extern unsigned int duel_view_player;
void duel_088C452C(unsigned int p, int n);                       /* the life points become n */
void duel_088C7DD4(unsigned int p, unsigned int bit, unsigned int on);   /* a flag of a player */
void duel_088C77D4(unsigned int p, unsigned short id, unsigned short kind, unsigned short arg); /* note on a player */
void duel_088C7810(unsigned int p, unsigned int on);             /* the hand of p is shown, or hidden again */
void duel_088C7B90(int n);                                       /* waits */
void duel_08835978(int (*fn)());                                 /* lets the person look around until a button */
int duel_slot_e68a0(unsigned int p, int z);                      /* counters on a card */
int card_get_group_value_1983(int id);                           /* how many it can have */
void duel_088CC284(unsigned int p, int z, int n);                /* puts or removes them */
int duel_first_free_zone(unsigned int p);
int duel_pick_st_zone(unsigned int p);
void duel_0882619C(unsigned int p, DuelCard *c, int faceup, int kind, unsigned int why); /* Special Summon: 0 attack, 1 defense, 2 as chosen */
void duel_088CA184(int from, int to);                            /* a card of the field to another zone */
void duel_088CA270(unsigned int p, int a, int b);                /* two monsters change places */
int duel_088C7548(unsigned int p, int i, int set);               /* hand card i to a Spell and Trap Zone */
int duel_act_immune(DuelAct *a, unsigned int p, int z);
void duel_088C7BA4(void);
void duel_088C7CF0(void);

/* ---- the materials of a Summon. A monster can often be one of several materials, so the chosen ones are kept with every material they
   fit (a bit each), and a set is good when each of them can have one of its own. Such a set always grows to a whole one if there is
   one: no choice leads to a dead end. */
#define HOST_MATERIALS_MAX 5
typedef struct HostPicks {
    int n;
    int field;                         /* one of them frees a monster zone */
    unsigned short fits[HOST_MATERIALS_MAX + 2];       /* from bit 8 on: those it can stand for as a substitute */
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
static int host_picks_each(const HostPicks *k)
{
    int of[HOST_MATERIALS_MAX] = { -1, -1, -1, -1, -1 };
    int i;

    for (i = 0; i < k->n; i++) {
        unsigned int seen = 0;

        if (!host_picks_place(k, i, of, &seen)) {
            return 0;
        }
    }
    return 1;
}

static int host_picks_good(const HostPicks *k, unsigned int more, unsigned int more2)
{
    HostPicks t = *k;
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
    if (host_picks_each(&t)) {
        return 1;
    }
    for (i = 0; i < t.n; i++) {                    /* one of them, no more, is a substitute */
        unsigned int own = t.fits[i];

        if (own >> 8) {
            t.fits[i] = own >> 8;
            if (host_picks_each(&t)) {
                return 1;
            }
            t.fits[i] = own;
        }
    }
    return 0;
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

/* stands: the game lets it stand for a material that is named, and nothing takes that from it now */
int host_fusion_material(int card, int race, int attribute, int level, int take, int stands)
{
    /* wherever it is: the materials of a contact fusion say nothing about places, and the game looks in the hand and on the field */
    unsigned int m = host_material_fits_all(duel_w_089149E8, card, race, attribute, level, ~0);

    if (stands) {
        m |= host_card_substitutes(duel_w_089149E8) << 8;
    }
    if (m == 0 || !host_picks_good(&host_fusion, m, 0)) {
        return 0;
    }
    if (take != 0) {
        host_fusion.fits[host_fusion.n++] = m;
    }
    return 1;
}

/* ---- the three "Hex-Sealed Fusion" monsters of the game with a Fusion Monster of the player. They give up themselves and the other materials on the field:
   the monster is one material that is named, and the monster has to let it be (host_card_substitutes). */
static HostPicks host_sealed;

static int host_sealed_first(HostPicks *k, int fusion)
{
    k->n = 1;
    k->fits[0] = host_card_substitutes(fusion) << 8;
    return k->fits[0] != 0;
}

static int host_sealed_adds(HostPicks *k, int fusion, unsigned int p, int z, int take)
{
    unsigned int m = host_material_fits_all(fusion, host_field_name(p, z, field_get_card(p, z)), duel_field_type(p, z), host_field_attribute(p, z), duel_field_level(p, z), ~0);

    if (k->n >= host_card_materials(fusion) || m == 0 || !host_use_ok(p, z, HOST_USE_FUSION, fusion) || !host_picks_good(k, m, 0)) {
        return 0;
    }
    if (take) {
        k->fits[k->n++] = m;
    }
    return 1;
}

/* Can it come with the monsters at these n places (the player, the zone << 8)? The first one of p called hex is the one that is used. */
int host_sealed_can(unsigned int p, int hex, int fusion, const unsigned int *places, int n)
{
    HostPicks k;
    int i, self = 0;

    if (!host_sealed_first(&k, fusion)) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        unsigned int q = places[i] & 0xFF, z = places[i] >> 8 & 0xFF;

        if (!self && q == (p & 1) && duel.players[q].field[z].card.id == hex) {
            self = 1;
        } else {
            host_sealed_adds(&k, fusion, q, z, 1);
        }
    }
    return k.n >= host_card_materials(fusion);
}

/* The next monster that is given up for a->w[0]; a->w[2] is how many are gone already. */
int host_sealed_fits(DuelAct *a, unsigned int p, int z, int take)
{
    if (a->w[2] == 0 && !host_sealed_first(&host_sealed, a->w[0])) {
        return 0;
    }
    return a->uid != CARD_UID(duel.players[p & 1].field[z].card) && host_sealed_adds(&host_sealed, a->w[0], p, z, take);
}

/* ---- a Summon of its own: from the hand, or from the extra deck without a card (contact fusion) */
#define HOST_LIST_PICKS 0x400
#define HOST_AS_MATERIAL 0x10          /* the mark the game gives a card it sends away for a Fusion Summon */
typedef struct HostWayCard {
    unsigned short uid;
    unsigned char zone;                /* 0-4, 0xB hand, 0xE Graveyard */
    unsigned char i;                   /* in the hand or the Graveyard */
    unsigned char fits;
} HostWayCard;
static HostWayCard host_way_cards[256];
static HostPicks host_way;

static int host_way_add(int n, int id, unsigned int p, DuelCard *c, int zone, int i, int race, int attribute, int level, int place)
{
    HostWayCard *w = &host_way_cards[n];

    w->uid = CARD_UID(*c);
    w->zone = zone;
    w->i = i;
    w->fits = host_material_fits_all(id, place == HOST_PLACE_FIELD ? host_field_name(p, zone, c->id) : place == HOST_PLACE_GRAVEYARD ? host_grave_name(p, i) : c->id, race, attribute, level, place);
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
        if (pl->field[i].card.id != 0 && !duel_field_protected(p, i) && (!extra || host_use_ok(p, i, HOST_USE_FUSION, id))) {
            n += host_way_add(n, id, p, &pl->field[i].card, i, 0, duel_field_type(p, i), host_field_attribute(p, i), duel_field_level(p, i), HOST_PLACE_FIELD);
        }
    }
    for (i = 0; !extra && i < (int)pl->n_hand; i++) {
        DuelCard *c = &pl->hand[i];

        if (CARD_UID(*c) != uid && card_is_monster(c->id) && !duel_card_protected(c->id, CARD_UID(*c))) {
            n += host_way_add(n, id, p, c, 0xB, i, card_get_type(c->id), card_get_kind(c->id), card_get_level(c->id), HOST_PLACE_HAND);
        }
    }
    for (i = 0; !extra && i < (int)pl->n_grave; i++) {
        DuelCard *c = &pl->grave[i];

        if (card_is_monster(c->id) && (host_card_consume(id) != HOST_CONSUME_BANISH || duel_088DFE24(p, p))) {
            n += host_way_add(n, id, p, c, 0xE, i, card_get_type(c->id), card_get_kind(c->id), card_get_level(c->id), HOST_PLACE_GRAVEYARD);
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

static int host_own_way(int id);
static int host_own_open(unsigned int p, int uid);
static int host_own_step(void);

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
    if (host_forbids_summon(p, id, HOST_FORBID_SPECIAL_SUMMON)) {
        return 0;
    }
    if (host_own_way(id)) {
        return host_own_open(p, uid);
    }
    if (host_card_way_when(id) == HOST_WAY_TOON_WORLD) {
        if (!duel_has_st_12be(p)) {
            return 0;
        }
    } else if (host_card_way_when(id) != HOST_WAY_ALWAYS && duel_count_monsters(p) != 0) {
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
            duel_088CAE24(p, &duel.players[p & 1].hand[i], 0);
        }
    } else if ((i = duel_grave_find_uid(p, uid)) >= 0) {
        if (how == HOST_CONSUME_BANISH) {
            duel_088CB400(p, &duel.players[p & 1].grave[i], 0);
        } else {
            duel_088CA428(p, uid, 0);
        }
    }
}

typedef struct HostRef {
    unsigned char p, zone;             /* 0-10 on the field, 0xB hand, 0xD deck, 0xE Graveyard, 0xF banished */
    unsigned short i, uid;
} HostRef;
#define HOST_REFS 256
static HostRef host_offer[HOST_REFS];
static int host_offered;

/* ---- a person chooses one card of host_offer: on the field and in the hand with the game's cursor, elsewhere from the list of cards */
extern unsigned int duel_ai_player;
extern unsigned int duel_w_0891964C;                             /* what the cursor chose: player, zone + index */
extern int duel_w_08919650, duel_w_08919654;
void duel_08835978(int (*fn)());                                 /* the cursor, on what fn answers 0x800 to */
int duel_08835AC0(void);                                         /* it chose a card */

enum { HOST_PICK_BY_LIST, HOST_PICK_BY_CURSOR, HOST_PICK_WHERE, HOST_PICK_BY_BATCH, HOST_PICK_BY_VOTE /* the computer: include/host_computer.h */ };
static int host_votes(unsigned int p);
static int hc_pick(unsigned int p);
static int hc_chosen(DuelAct *a, DuelAct *b, int action);
static int hc_effect(DuelAct *a, DuelAct *b, const unsigned char *g, int *step);
static const unsigned char *hc_for;            /* the action whose cards are chosen now, 0: cards to give up */
static DuelAct *hc_act;
static int hc_uid;
static int hc_on_card(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r);
/* Several cards that are not on the field are chosen together, in one list; the code that asks for one after the other then gets them from here. */
#define HOST_BATCH 32
static struct {
    int want, up_to;                   /* how many the next choice is for; "up to" so many */
    int asked;                         /* the list for them is open */
    int n, at;
    unsigned short uids[HOST_BATCH];
} host_batch;
DuelCard *duel_0884CCBC(int k);        /* the k-th that was chosen */
int duel_0884CBC4(int i);              /* the order in which card i of the list was chosen, 0 = it was not */

static void host_batch_clear(void) { host_batch.want = host_batch.up_to = host_batch.asked = host_batch.n = host_batch.at = 0; }
static int host_batch_waits(void) { return host_batch.at < host_batch.n; }
static int host_batch_over(void) { return host_batch.n != 0 && host_batch.at >= host_batch.n; }

static struct {
    int by;
    int n;
    HostRef refs[HOST_REFS];           /* host_offer is used for other questions while the cursor is out */
} host_pick;

static const unsigned short *host_words(const char *s)
{
    static unsigned short out[64];
    int i;

    for (i = 0; i < 63 && s[i] != 0; i++) {
        out[i] = s[i];
    }
    out[i] = 0;
    return out;
}

typedef struct {                       /* the list that the game's windows show, duel_dlg_cards from +8 on */
    int before[2], first, n;
    struct { unsigned short text : 13, off : 1, on : 1, unused : 1, pad; } e[HOST_MENU_MAX];
} HostMenu;
int *duel_list2_get(void);

/* Choice i of a menu; on: it can be used now. */
static void host_menu_set(int i, const unsigned short *text, int on)
{
    HostMenu *m = (HostMenu *)duel_list2_get();
    int k;

    for (k = 0; k < HOST_MENU_LETTERS - 1 && text[k] != 0; k++) {
        host_menu_text[i][k] = text[k];
    }
    k -= k > 0 && text[k - 1] == '?';              /* the text is a question where there is only a yes and a no */
    host_menu_text[i][k] = 0;
    m->e[i].text = HOST_MENU_TEXT + i;
    m->e[i].off = 0;
    m->e[i].on = on != 0;
    m->e[i].unused = 0;
}

static void host_menu_show(int n, int msg)
{
    HostMenu *m = (HostMenu *)duel_list2_get();

    m->n = n;
    m->first = 0;
    duel_host_call(0x31, 3, msg, 0);
}

static void host_menu_open(unsigned short *text[HOST_MENU_MAX], int n, unsigned int on, int msg)
{
    int i;

    for (i = 0; i < n; i++) {
        host_menu_set(i, text[i], on >> i & 1);
    }
    host_menu_show(n, msg);
}


static int host_pick_at(unsigned int p, int z, int i)
{
    int k;

    if (z <= 10) {
        z += i;
        i = 0;
    }
    for (k = 0; k < host_pick.n; k++) {
        if (host_pick.refs[k].p == (p & 1) && host_pick.refs[k].zone == z && host_pick.refs[k].i == i) {
            return 0x800;
        }
    }
    return 0;
}

/* 1: the choice is open and host_pick_uid has it at the next step. 0: first it has to be said where, call it again then. A face-down card of
   the opponent is never in the list, which shows what every card is. */
static int host_pick_open(unsigned int p, int id)
{
    int i, k = 0, table = 0, hidden = 0, field = 0;

    if (host_batch_waits()) {
        host_pick.by = HOST_PICK_BY_BATCH;
        return 1;
    }
    if (host_votes(p) && host_offered > 0) {
        hc_uid = host_offer[hc_pick(p)].uid;
        host_pick.by = HOST_PICK_BY_VOTE;
        return 1;
    }
    for (i = 0; i < host_offered; i++) {
        field |= host_offer[i].zone <= 10;
    }
    k = host_batch.want < host_offered ? host_batch.want : host_offered;
    k = k > HOST_BATCH - 1 ? HOST_BATCH - 1 : k;
    if (k > 1 && !field && duel_player_type[p] != 1) {
        host_batch.asked = 1;
        host_pick.by = HOST_PICK_BY_LIST;
        duel_0884C588(p, (host_batch.up_to ? 0x27 : 6) + k, id, HOST_LIST_PICKS);
        return 1;
    }
    k = 0;
    for (i = 0; i < host_offered; i++) {
        const HostRef *r = &host_offer[i];

        table += r->zone <= 10 || (r->zone == 0xB && r->p == p);
        hidden |= r->zone <= 10 && r->p != p && duel.players[r->p & 1].field[r->zone].faceup == 0;
    }
    if (duel_player_type[p] == 1 || table == 0 || (table < host_offered && !hidden)) {
        host_pick.by = HOST_PICK_BY_LIST;
    } else if (table == host_offered) {
        host_pick.by = HOST_PICK_BY_CURSOR;
    } else if (host_pick.by != HOST_PICK_WHERE) {
        host_pick.by = HOST_PICK_WHERE;
        duel_0884AD18((int)host_words("Choose a card on the field?"));
        return 0;
    } else {
        host_pick.by = duel_w_08919624 != 0 ? HOST_PICK_BY_CURSOR : HOST_PICK_BY_LIST;
        for (i = 0; i < host_offered; i++) {
            if (host_pick.by == HOST_PICK_BY_CURSOR || host_offer[i].zone > 10) {
                host_offer[k++] = host_offer[i];
            }
        }
        host_offered = k;
    }
    if (host_pick.by == HOST_PICK_BY_LIST) {
        duel_0884C588(p, 6, id, HOST_LIST_PICKS);
        return 1;
    }
    for (host_pick.n = 0; host_pick.n < host_offered; host_pick.n++) {
        host_pick.refs[host_pick.n] = host_offer[host_pick.n];
    }
    duel_08835978(host_pick_at);
    duel_ai_player = p;
    return 1;
}

/* The card, -1 when the cursor came back without one: then the question is asked again. */
static int host_pick_uid(void)
{
    int k, z = duel_w_08919650, i = duel_w_08919654;

    if (host_pick.by == HOST_PICK_BY_VOTE) {
        host_pick.by = HOST_PICK_BY_LIST;
        return hc_uid;
    }
    if (host_pick.by == HOST_PICK_BY_BATCH) {
        host_pick.by = HOST_PICK_BY_LIST;
        return host_batch.uids[host_batch.at++];
    }
    if (host_batch.asked) {
        host_batch.asked = 0;
        for (k = 0; k < HOST_BATCH; k++) {
            for (i = 0; i < host_offered && duel_0884CBC4(i) != k + 1; i++) {
            }
            if (i >= host_offered) {
                break;
            }
            host_batch.uids[host_batch.n++] = CARD_UID(*duel_0884CCBC(k + 1));
        }
        host_batch.at = 1;
        return host_batch.n != 0 ? host_batch.uids[0] : (int)CARD_UID(*duel_0884C7CC());
    }
    if (host_pick.by == HOST_PICK_BY_LIST) {
        return CARD_UID(*duel_0884C7CC());
    }
    host_pick.by = HOST_PICK_BY_LIST;
    if (duel_08835AC0()) {
        if (z <= 10) {
            z += i;
            i = 0;
        }
        for (k = 0; k < host_pick.n; k++) {
            if (host_pick.refs[k].p == (duel_w_0891964C & 1) && host_pick.refs[k].zone == z && host_pick.refs[k].i == i) {
                return host_pick.refs[k].uid;
            }
        }
    }
    return -1;
}

/* After one of "up to N" cards. */
static void host_pick_more(void)
{
    duel_0884AD18((int)host_words("Choose another card?"));
}

static void host_use(int uid, unsigned int p, int summon);

/* The steps of duel_summon_run: 0 goes on, 1 the monster can come, -1 it does not. */
int host_way_step(void)
{
    unsigned int p = duel_summon.player;
    int id = duel_summon.id;
    int how = host_card_consume(id);
    int step;
    int uid;
    int n;
    int i;

    if (host_own_way(id)) {
        return host_own_step();
    }
    step = duel_summon.step++;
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
        n = host_way_find(p, id, duel_summon.uid);
        host_offered = 0;
        for (i = 0; i < n; i++) {
            if (host_way_fits(p, n, i)) {
                HostRef *r = &host_offer[host_offered++];

                r->p = p;
                r->zone = host_way_cards[i].zone;
                r->i = r->zone > 10 ? host_way_cards[i].i : 0;
                r->uid = host_way_cards[i].uid;
            }
        }
        host_pick_open(p, id);
    } else if (step < 0x10) {
        uid = host_pick_uid();
        if (uid < 0) {                                           /* nothing was chosen: once more */
            duel_summon.step = step - 1;
            return 0;
        }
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
            host_use(host_way.uids[i], p, 0);
            if (host_way.zones[i] <= 4) {
                m |= 1 << (host_way.zones[i] + p * 16);
            }
        }
        if (m != 0) {
            DuelAct t = { 0 };

            t.player = p;
            duel_act_apply(&t, m, how == HOST_CONSUME_BANISH ? 0xF : how == HOST_CONSUME_DECK ? 0xD : 0xE, host_card_way(id) == HOST_WAY_EXTRA ? HOST_AS_MATERIAL : 0);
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

/* The cards of p that card id lets him choose: Fusion Monsters (0), or those a program has just put in
   host_offer (HOST_LIST_PICKS), of either player. */
#define HOST_LIST_FUSION 0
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
    if (what == HOST_LIST_PICKS) {
        for (i = 0; i < (unsigned int)host_offered; i++) {
            duel_088BFC64(host_offer[i].p, host_offer[i].zone, host_offer[i].i);
        }
    }
}

int card_is_attribute9(int id);        /* a Token */
int card_id_remap(int id);             /* the next number of a card with more pictures */

/* The game's Token whose place a Token of an effect takes: its own numbers are written on the zone. */
#define HOST_TOKEN 0x14F9

/* The Token of an action, the "one card" of its filter: a card of the player or a Token of the game, whose first number leads to the others
   when it has more pictures (i: which one of those the action brings). Without one HOST_TOKEN. 0: that card is not there. */
static int host_token_plain(const unsigned char *s)
{
    return s[16 + 16] == 0 && s[16 + 17] == 0;
}

#define HOST_SKIPS_TURN 0x1356
#define HOST_NOTE_DAMAGE 0xA000                    /* a note on a player: | HOST_BY_* << 4 | HOST_DAMAGE_* */
#define HOST_NOTE_SUMMONS 0xB000                   /* | which action << 4, + 1, when it is only for some monsters | how many Normal Summons more */

static int host_token_of(const unsigned char *s, int i)
{
    int n = s[16 + 16] | s[16 + 17] << 8;

    if (host_token_plain(s)) {
        return HOST_TOKEN;
    }
    if (n <= HOST_CARDS_MAX) {
        n = host_card_duel_number(n - 1);
        return host_card_limits(n) & HOST_IS_TOKEN ? n : 0;
    }
    while (i-- > 0) {
        n = card_id_remap(n);
    }
    return card_is_attribute9(n) ? n : 0;
}

/* ---- the programs (include/host_cards.h; platform/web/ui/lib/game_cards.js has their layout) */
#define HOST_U16(b) ((unsigned int)(b)[0] | (unsigned int)(b)[1] << 8)
#define HOST_S16(b) ((int)(short)HOST_U16(b))
#define HOST_U32(b) (HOST_U16(b) | HOST_U16((b) + 2) << 16)
#define HOST_STEP(g, k) ((g) + HOST_PROGRAM_HEAD + (k) * HOST_PROGRAM_STEP)

#define HOST_GHOST 0x11                /* a card that is nowhere any more: only what is printed on it */
static DuelCard host_ghost;
#define HOST_IN_BATTLE 0x10            /* a zone: the two cards of a battle are kept apart until it has sent them away */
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
    case 0xC:
        return &pl->zone_c[r->i];
    case HOST_GHOST:
        return &host_ghost;
    case HOST_IN_BATTLE:
        return &duel_special.slot[r->i & 1].card;
    }
    return &pl->field[r->zone].card;
}

static int host_filter_any(const unsigned char *f)
{
    return !(f[0] | f[1] | f[2] | f[3] | f[4] | f[5] | f[6] | f[7]) && HOST_U16(f + 8) == 0 && HOST_U16(f + 10) == 0xFFFF && HOST_U16(f + 12) == 0 &&
           HOST_U16(f + 14) == 0xFFFF && HOST_U16(f + 16) == 0 && f[18] == 0 && f[19] == 0;
}

typedef struct HostCardMark {           /* DuelCard with b15 and b16 as one field: not 0 when the card went where it is as a Fusion Material */
    unsigned int low : 15;
    unsigned int material : 2;
    unsigned int high : 15;
} HostCardMark;

/* The card of player r->p matches the filter of a player p's effect. now: with the ATK and DEF it has at this moment (the continuous
   effects look at the printed ones, they are part of that count themselves). */
#define HOST_RULE_ENTRY(rule) ((rule) / 12 << 12)
/* The kind of an entry: while the monster stays, or until the end of the turn and of byte 91 turns more. A rule has only the second one, with 15 turns for "stays" (duel_effects_tick). */
#define HOST_LASTS(s) ((s)[7] & 1 ? 3 : 2 | (s)[HOST_STEP_TURNS] << 4)
#define HOST_RULE_LASTS(s) (4 | ((s)[7] & 1 ? 15 : (s)[HOST_STEP_TURNS]) << 4)
static int host_seen;                  /* an effect looks at the card it has chosen: also at a face-down one */
static const unsigned char *host_asked;    /* the program that is asked whether it can happen: looking for it again would ask it again */
/* The card whose effect asks: other cards can be compared with it, and with those its effect is about. a: 0 for a continuous effect. */
typedef struct HostAsker {
    int uid;
    DuelAct *a;
} HostAsker;
static HostAsker host_asker;
static HostAsker host_ask(int uid, DuelAct *a)     /* the one before, to put it back: the numbers of a card can ask other effects */
{
    HostAsker old = host_asker;

    host_asker.uid = uid;
    host_asker.a = a;
    return old;
}
static int host_like_fits(const unsigned char *f, const HostRef *r, int now);
/* The two monsters of a battle while the damage is calculated: 0 attacks. Their ATK and DEF are those before what holds only in this battle: else it would ask for itself. */
static struct {
    int on;
    int uid[2];                        /* 0: a direct attack */
    int atk[2], def[2];
    int asks;                          /* + 1: which of them has the effect that asks about the other */
    int direct;                        /* an effect made it a direct attack */
} host_fight;
static int host_was(const unsigned char *f, const HostRef *r);
static int host_is_shown(int uid);
static int host_ref_name(const HostRef *r);
static int host_name_wanted(const unsigned char *s);
static void host_call(int uid, int id, int until);
static int host_filter(const unsigned char *f, const HostRef *r, unsigned int p, int now)
{
    DuelCard *c = host_ref_card(r);
    int id = c->id;
    int field = r->zone <= 10;
    int up = field && duel.players[r->p & 1].field[r->zone].faceup != 0;
    int monster = card_is_monster(id), trap = !monster && r->zone <= 4;      /* a Trap that is a monster now */
    unsigned int n;
    int kinds;

    if ((f[18] & HOST_FILTER_MATERIAL) && ((r->zone != 0xE && r->zone != 0xF) || ((HostCardMark *)c)->material == 0)) {
        return 0;
    }
    if (f[7] != 0) {
        if ((f[7] & 3) != 0 && (!field || up != ((f[7] & 1) != 0))) {
            return 0;
        }
        if ((f[7] & 12) != 0 && (!field || r->zone > 4 || (duel.players[r->p & 1].field[r->zone].pos != 0) != ((f[7] & 8) != 0))) {
            return 0;
        }
    }
    /* what a face-down card of the opponent is cannot be asked */
    if (field && !up && r->p != p && !host_seen && !host_is_shown(r->uid) &&
        ((f[0] != 0 && !(f[0] == 15 && r->zone <= 4)) || f[1] || f[2] || f[3] || f[4] || f[5] || f[6] || HOST_U16(f + 8) || HOST_U16(f + 10) != 0xFFFF ||
         HOST_U16(f + 12) || HOST_U16(f + 14) != 0xFFFF || HOST_U16(f + 16) || (HOST_LIKE(f) && !(HOST_LIKE(f) == HOST_LIKE_SHOWN && (f[18] & HOST_LIKE_COLUMN))))) {
        return 0;
    }
    if (f[0] != 0) {
        static const unsigned char of_frame[16] = { 1, 2, 4, 6, 8, 10, 2, 2, 2, 1, 0, 0, 0, 16, 32, 0 };

        kinds = of_frame[card_get_attribute(id) & 15] | (trap ? 2 : 0);
        if (r->zone <= 4 ? host_gemini_asleep(r->p, r->zone) : r->zone == 0xE && host_card_class(id) == HOST_CLASS_GEMINI) {
            kinds = 1;
        } else if (monster && card_get_special_group(id) == 1) {      /* of the game's list, or host_card_flips */
            kinds |= HOST_KIND_FLIP;
        }
        if (!(kinds & f[0])) {
            return 0;
        }
    }
    monster |= trap;
    if ((f[1] || f[2] || f[4] || (f[5] & 15) || HOST_U16(f + 8) || HOST_U16(f + 10) != 0xFFFF || HOST_U16(f + 12) || HOST_U16(f + 14) != 0xFFFF) && !monster) {
        return 0;
    }
    if (f[1] && !host_attribute_in(field && up && r->zone <= 4 ? host_field_attribute(r->p, r->zone) : card_get_kind(id), f[1])) {
        return 0;
    }
    if (f[2] && !host_in_set(field && up && r->zone <= 4 ? (duel_field_type(r->p, r->zone) & 0xFFFF) : card_get_type(id), f[2])) {
        return 0;
    }
    if (f[3] && (monster || !(f[3] >> card_get_prop5_hi(id) & 1))) {
        return 0;
    }
    if (HOST_WAS(f) && !host_was(f, r)) {
        return 0;
    }
    if ((f[4] | f[5]) & 15) {
        n = field && r->zone <= 4 ? duel_field_level(r->p, r->zone) : card_get_level(id);
        if (n < (f[4] & 15u) || ((f[5] & 15) && n > (f[5] & 15u))) {
            return 0;
        }
    }
    if (HOST_U16(f + 8) || HOST_U16(f + 10) != 0xFFFF || HOST_U16(f + 12) || HOST_U16(f + 14) != 0xFFFF) {
        int atk = card_get_atk(id), def = card_get_def(id);

        if (trap && host_trap_monster(id) != 0) {
            atk = HOST_S16(host_trap_monster(id) + 8);
            def = HOST_U16(host_trap_monster(id) + 14);
        }
        if (now && up && r->zone <= 4) {
            DuelStats st;

            duel_field_stats(r->p, r->zone, &st);
            atk = st.atk;
            def = st.def;
        }
        if (host_fight.asks != 0 && r->uid == host_fight.uid[2 - host_fight.asks]) {
            atk = host_fight.atk[2 - host_fight.asks];
            def = host_fight.def[2 - host_fight.asks];
        }
        if (atk < (int)HOST_U16(f + 8) * 10 || (HOST_U16(f + 10) != 0xFFFF && atk > (int)HOST_U16(f + 10) * 10) ||
            def < (int)HOST_U16(f + 12) * 10 || (HOST_U16(f + 14) != 0xFFFF && def > (int)HOST_U16(f + 14) * 10)) {
            return 0;
        }
    }
    if (f[6] && !host_in_archetype(host_ref_name(r), f[6])) {
        return 0;
    }
    n = HOST_U16(f + 16);
    if (n != 0 && !host_card_in(host_ref_name(r), n)) {
        return 0;
    }
    return HOST_LIKE(f) == 0 || host_like_fits(f, r, now);
}

/* As host_filter, for an effect of card uid. */
static int host_filter_as(int uid, const unsigned char *f, const HostRef *r, unsigned int p, int now)
{
    HostAsker old = host_ask(uid, 0);
    int ok = host_filter(f, r, p, now);

    host_asker = old;
    return ok;
}

/* A continuous effect asks: with the printed numbers, since it can change those of now. */
static int host_filter_of(int uid, const unsigned char *f, const HostRef *r, unsigned int p)
{
    return host_filter_as(uid, f, r, p, 0);
}

/* The card that resolves, where it is: it is never among the cards it picks, nor among those a hand is counted by. */
static int host_is_self(DuelAct *a, const HostRef *r)
{
    return r->uid == a->uid;
}

static int host_taken;                 /* cards an action has already taken from the top of a deck */
static int host_top;                   /* only the first cards of a deck count, 0 = all of them */

/* The cards of the zones of a side that match, into out (0: only counted). */
static int host_collect(DuelAct *a, unsigned int p, int side, int zones, const unsigned char *f, int now, HostRef *out)
{
    HostAsker old = host_ask(a->uid, a);
    static const unsigned char order[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0xB, 0xD, 0xE, 0xF, 0xC };
    static unsigned short host_counted[HOST_REFS];
    int n = 0, names = 0;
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
                      zone == 0xD ? HOST_ZONE_DECK : zone == 0xE ? HOST_ZONE_GRAVEYARD : zone == 0xF ? HOST_ZONE_BANISHED : HOST_ZONE_EXTRA;
            int count = zone <= 10 ? pl->field[zone].card.id != 0 : zone == 0xB ? (int)pl->n_hand : zone == 0xD ? pl->n_d :
                        zone == 0xE ? (int)pl->n_grave : zone == 0xF ? (int)pl->n_f : pl->n_18;

            if (!(zones & bit)) {
                continue;
            }
            if (zone == 0xD && host_top != 0 && count > host_top) {
                count = host_top;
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
                if (out == 0 && (f[7] & HOST_NAMES_DIFFER)) {      /* counted: each name once */
                    int id = host_ref_name(&r), j;

                    for (j = 0; j < names && host_counted[j] != id; j++) {
                    }
                    if (j < names) {
                        continue;
                    }
                    if (names < HOST_REFS) {
                        host_counted[names++] = id;
                    }
                }
                if (out != 0 && n < HOST_REFS) {
                    out[n] = r;
                }
                n++;
            }
        }
    }
    host_asker = old;
    return out != 0 && n > HOST_REFS ? HOST_REFS : n;
}

int duel_count_free_st_zones(unsigned int p);
static int host_zones_free(unsigned int q, const unsigned char *s);
static void host_block(DuelAct *a, unsigned int q, const unsigned char *s, int n);
static int host_same_column(const HostRef *r, const HostRef *of);
static void host_blocks_leave(int uid);
static void host_uncopy(int uid);
static void host_given_start(void);
static void host_give(int uid, int id, int until);
static void host_ungive(int uid);
static int host_giver(int uid, int n);
static int host_is_given(DuelAct *a, int moment);
static int host_slot_acts(const DuelSlot *s);
static const unsigned char *host_slot_program(unsigned int q, int i, int e, int *id);
static int host_slot_next(unsigned int q, int i, int e, int place);
static int host_post_given(unsigned int p, int z, int kind, int when, unsigned int ev);
#define HOST_GIVEN_EACH 2              /* cards one monster can have effects of; the last ones: include/host_given.h */
#define HOST_SLOT_EFFECTS (HOST_EFFECTS * (1 + HOST_GIVEN_EACH))
static unsigned char host_thrown[512];                        /* HOST_UIDS cards of the field: the last throw + 1 */
static void host_copies_start(void);
static void host_copy(int uid, int id, int until);
static void host_blocks_start(void);
#include "host_counters.h"

/* The counters on the card itself. */
static const unsigned char *host_program_of(DuelAct *a);
static int host_counters(DuelAct *a, int kind)
{
    return a->zone <= 10 && CARD_UID(duel.players[a->player].field[a->zone].card) == a->uid ? host_counters_on(a->player, a->zone, kind) : 0;
}

/* What a card was when an action chose it, or when the effect began: its numbers are still needed after it has left. */
typedef struct HostNote {
    int uid, id, name;                 /* name: the card whose name it has */
    int race, attribute;
    int stat[6];                       /* HOST_STAT_* */
    short counters[HOST_COUNTERS + 1];  /* of each kind, and of all of them */
    int zone;
    unsigned int fits;                 /* a bit for each action: the card is what its condition asks for */
} HostNote;
#define HOST_NOTES 16
static struct {
    int on;                            /* only while the effect resolves */
    const unsigned char *g;            /* that effect, and its player */
    unsigned int p;
    int step;                          /* + 1: the action that chose the cards */
    int n;
    int count, die;                    /* cards the actions have taken, also those there is no room for; the result of the die */
    HostNote chosen[HOST_NOTES];
    int n_before;                      /* those the action before this one chose */
    HostNote before[HOST_NOTES];
    int uid;                           /* the card whose effect it is */
    HostNote self, culprit, other;
} host_notes;

/* The cards that have paid for an activation, until it resolves: how many, and their numbers together. */
typedef struct HostPaid {
    int uid, n;
    int stat[6];
    HostNote cards[HOST_NOTES];
} HostPaid;
static HostPaid host_paid[16];
static int host_paid_at;

static HostPaid *host_paid_of(int uid)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (host_paid[i].uid == uid && uid != 0) {
            return &host_paid[i];
        }
    }
    return 0;
}

static void host_paid_start(int uid)
{
    HostPaid *h = host_paid_of(uid);

    if (h == 0) {
        h = &host_paid[host_paid_at++ % 16];
    }
    duel_bzero(h, sizeof *h);
    h->uid = uid;
}

static int host_find_uid(int uid, HostRef *r);
static int host_run_step(void);
static int host_note_face_up(const HostRef *r);
int host_field_attribute(unsigned int p, int z);
static int host_culprit(DuelAct *a, int when, HostRef *r);
static int host_about(DuelAct *a, int when, int other, HostRef *r);      /* host_culprit, or with other the other card of the event: include/host_does.h */
static int host_link_number(DuelAct *a, const unsigned char *g);
static int host_never_linked(int uid);
static int host_battle_is(DuelAct *a, unsigned int p, const unsigned char *c, const unsigned char *f);
static int host_wearer(int uid, HostRef *r);
static int host_attack_on(void);
static unsigned short host_worn[512];              /* include/host_causes.h */

/* now: with what changes them; the continuous effects ask for the others only, their own answer is a part of these */
static void host_look(HostNote *note, const HostRef *r, int now)
{
    int id = host_ref_card(r)->id, monster = card_is_monster(id);
    int *v = note->stat;
    int k;

    note->uid = r->uid;
    note->id = id;
    note->race = monster ? card_get_type(id) : 0;
    note->attribute = monster ? card_get_kind(id) : 0;
    v[HOST_STAT_LIFE] = 0;
    v[HOST_STAT_ATK] = v[HOST_STAT_BASE_ATK] = monster ? card_get_atk(id) : 0;
    v[HOST_STAT_DEF] = v[HOST_STAT_BASE_DEF] = monster ? card_get_def(id) : 0;
    v[HOST_STAT_LEVEL] = monster ? card_get_level(id) : 0;
    if (r->zone <= 4 && duel.players[r->p & 1].field[r->zone].faceup != 0) {
        v[HOST_STAT_LEVEL] = duel_field_level(r->p, r->zone);
        note->race = duel_field_type(r->p, r->zone) & 0xFFFF;
        note->attribute = host_field_attribute(r->p, r->zone);
        if (now) {
            DuelStats st;

            duel_field_stats(r->p, r->zone, &st);
            v[HOST_STAT_ATK] = st.atk;
            v[HOST_STAT_DEF] = st.def;
            v[HOST_STAT_BASE_ATK] = st.batk;
            v[HOST_STAT_BASE_DEF] = st.bdef;
        }
        for (k = 0; host_fight.asks != 0 && k < 2; k++) {
            if (r->uid == host_fight.uid[k]) {
                v[HOST_STAT_ATK] = host_fight.atk[k];
                v[HOST_STAT_DEF] = host_fight.def[k];
            }
        }
    }
    for (k = 0; k < 6; k++) {
        v[k] = v[k] < 0 ? 0 : v[k];
    }
    note->zone = r->zone;
    note->name = host_ref_name(r);
    note->fits = 0;
    for (k = 0; k <= HOST_COUNTERS; k++) {
        note->counters[k] = host_counters_of(r, k < HOST_COUNTERS ? k : HOST_COUNTER_ANY);
    }
}

#include "host_show.h"

static void host_note(HostNote *note, const HostRef *r, int now)
{
    int k;

    host_look(note, r, now);
    if (now && host_notes.on) {
        HostAsker old = host_ask(host_notes.uid, 0);

        host_seen = 1;
        for (k = 0; k < host_notes.g[2]; k++) {
            const unsigned char *s = HOST_STEP(host_notes.g, k);

            if (s[84] != 0 && host_filter(s + 64, r, host_notes.p, 1)) {
                note->fits |= 1u << k;
            }
        }
        host_seen = 0;
        host_asker = old;
    }
}

/* Card `from` names card id in its text. Of the cards of the game those the code of their effects looks for (docs/related-cards.md). */
static int host_names(int from, int id)
{
    static const unsigned short pairs[][2] = {
        { 0xFB6, 0x146E }, { 0x10E4, 0xFE4 }, { 0x10E4, 0xFE5 }, { 0x1529, 0x1534 }, { 0x15E0, 0xFA7 }, { 0x1642, 0x1643 }, { 0x165A, 0x1644 }, { 0x167E, 0xFC9 },
        { 0x1741, 0x173D }, { 0x17AF, 0x1788 }, { 0x185D, 0x185C }, { 0x187E, 0x186B }, { 0x18A3, 0x18A4 }, { 0x1907, 0x1906 }, { 0x19B5, 0x19A8 }, { 0x1A0C, 0x1A05 },
        { 0x1A1A, 0x19F6 }, { 0x1A76, 0x1A70 }
    };
    int out[HOST_NAMES_MAX] = { 0 };
    int i, n = host_card_slot(from) >= 0 ? host_card_names(from, out) : card_id_remap_1a6c(from, out);

    for (i = 0; i < n; i++) {
        if (card_same_name(out[i], id)) {
            return 1;
        }
    }
    for (i = 0; i < (int)(sizeof pairs / sizeof pairs[0]); i++) {
        if (pairs[i][0] == from && card_same_name(pairs[i][1], id)) {
            return 1;
        }
    }
    return 0;
}

static int host_like_stat(int way, int mine, int theirs)
{
    return way == 0 || (way == 1 ? mine > theirs : way == 2 ? mine < theirs : mine == theirs);
}

/* `is` is, compared with `to`, what filter f says. */
static int host_like_one(const unsigned char *f, const HostNote *is, const HostNote *to)
{
    int named = HOST_LIKE_NAMED(f), k;

    if (named != 0 && !((named & 1) && host_names(to->id, is->name)) && !((named & 2) && host_names(is->id, to->name))) {
        return 0;
    }
    if (((f[18] >> 6) | (f[19] & (HOST_LIKE_RACE | HOST_LIKE_ATTRIBUTE | 15))) != 0 && !(card_is_monster(is->id) && card_is_monster(to->id))) {
        return 0;
    }
    if (!host_like_stat(f[18] >> 6, is->stat[HOST_STAT_LEVEL], to->stat[HOST_STAT_LEVEL]) || !host_like_stat(f[19] & 3, is->stat[HOST_STAT_ATK], to->stat[HOST_STAT_ATK]) ||
        !host_like_stat(f[19] >> 2 & 3, is->stat[HOST_STAT_DEF], to->stat[HOST_STAT_DEF])) {
        return 0;
    }
    if (((f[19] & HOST_LIKE_RACE) && is->race != to->race) || ((f[19] & HOST_LIKE_ATTRIBUTE) && is->attribute != to->attribute) ||
        ((f[19] & HOST_LIKE_NAME) && !card_same_name(is->name, to->name))) {
        return 0;
    }
    if (f[19] & HOST_LIKE_ARCHETYPE) {
        for (k = 1; k <= 32 && !(host_in_archetype(is->name, k) && host_in_archetype(to->name, k)); k++) {
        }
        return k <= 32;
    }
    return 1;
}

static int host_like_fits(const unsigned char *f, const HostRef *r, int now)
{
    const HostNote *to = 0;
    HostNote is, one;
    HostRef other;
    int uid = host_asker.uid, n = 1, i, there;

    switch (HOST_LIKE(f)) {
    case HOST_LIKE_SHOWN:
        if (f[18] & HOST_LIKE_COLUMN) {
            return r->uid != uid && host_find_uid(uid, &other) && host_same_column(r, &other);
        }
        return !host_notes.on || host_is_shown(r->uid);
    case HOST_LIKE_DECLARED:
        if (!host_notes.on && host_asked != 0) {   /* the effect itself is going to declare it */
            for (i = 0; i < host_asked[2]; i++) {
                if (HOST_STEP(host_asked, i)[0] == HOST_VERB_DECLARE) {
                    return 1;
                }
            }
        }
        if ((f[18] & 16) && host_notes.on && !host_is_shown(r->uid)) {
            return 0;
        }
        host_look(&is, r, now);
        return host_declared_fits(uid, &is);
    case HOST_OF_SELF:
        there = host_find_uid(uid, &other);
        if ((!there || !host_note_face_up(&other)) && host_notes.on && host_notes.self.uid == uid) {
            to = &host_notes.self;
        } else if (there) {
            host_look(&one, &other, now);
            to = &one;
        }
        break;
    case HOST_OF_EACH:                             /* the monster that changes, for the one it battles */
        if (host_fight.asks != 0 && host_find_uid(host_fight.uid[host_fight.asks - 1], &other)) {
            host_look(&one, &other, now);
            to = &one;
        }
        break;
    case HOST_OF_CULPRIT:
        if (host_notes.on) {
            to = host_notes.culprit.uid != 0 ? &host_notes.culprit : 0;
        } else if (host_asker.a != 0) {
            const unsigned char *g = host_asked != 0 ? host_asked : host_program_of(host_asker.a);

            if (g != 0 && host_culprit(host_asker.a, g[0], &other)) {
                host_look(&one, &other, now);
                to = &one;
            }
        }
        break;
    case HOST_OF_CHOSEN:
        if (!host_notes.on) {                      /* not known yet */
            return 1;
        }
        /* the action that chooses compares with those chosen before it, any other one with the chosen ones */
        to = host_notes.step == host_run_step() ? host_notes.before : host_notes.chosen;
        n = to == host_notes.before ? host_notes.n_before : host_notes.n;
        break;
    case HOST_OF_PAID:
        if (!host_notes.on) {
            return 1;
        }
        to = host_paid_of(uid) != 0 ? host_paid_of(uid)->cards : 0;
        n = to == 0 ? 0 : host_paid_of(uid)->n > HOST_NOTES ? HOST_NOTES : host_paid_of(uid)->n;
        break;
    }
    host_look(&is, r, now);
    for (i = 0; to != 0 && i < n; i++) {
        if (host_like_one(f, &is, &to[i])) {
            return 1;
        }
    }
    return 0;
}

static int host_note_face_up(const HostRef *r)
{
    return r->zone <= 4 && duel.players[r->p & 1].field[r->zone].faceup != 0;
}

/* The condition of action k: the card is, or is not, what it says. One that has moved since is judged by what it was. */
static int host_note_fits(const HostNote *note, int k)
{
    HostAsker old;
    HostRef r;
    int fits;

    if (note->uid == 0) {
        return 0;
    }
    if (!host_find_uid(note->uid, &r) || (r.zone > 4 ? 5 : 0) != (note->zone > 4 ? 5 : 0)) {
        return note->fits >> k & 1;
    }
    old = host_ask(host_notes.uid, 0);
    host_seen = 1;
    fits = host_filter(HOST_STEP(host_notes.g, k) + 64, &r, host_notes.p, 1);
    host_seen = 0;
    host_asker = old;
    return fits;
}

static int host_step_wanted(int k)
{
    const unsigned char *s = HOST_STEP(host_notes.g, k);
    int fits, i;

    switch (s[84]) {
    case HOST_OF_SELF:
        fits = host_note_fits(&host_notes.self, k);
        break;
    case HOST_OF_CULPRIT:
        fits = host_note_fits(&host_notes.culprit, k);
        break;
    case HOST_OF_OTHER:
        fits = host_note_fits(&host_notes.other, k);
        break;
    case HOST_OF_CHOSEN:
        for (i = 0; i < host_notes.n && host_note_fits(&host_notes.chosen[i], k); i++) {
        }
        if (host_notes.n == 0) {
            return 0;                              /* no card was chosen: neither is it nor is it not */
        }
        fits = i == host_notes.n;
        break;
    case HOST_OF_EACH: {                           /* the monster this Equip Spell is on */
        HostAsker old;
        HostRef r;

        if (!host_wearer(host_notes.uid, &r)) {
            return 0;
        }
        old = host_ask(host_notes.uid, 0);
        fits = host_filter(s + 64, &r, host_notes.p, 1);
        host_asker = old;
        break;
    }
    default:
        return 1;
    }
    return fits != (s[85] & 1);
}

/* The number of card uid: the one of now while it is face-up on the field, else that of the note, else the printed one. */
static int host_note_stat(const HostNote *n, int stat)
{
    int kind = HOST_STAT_KIND(stat);

    return HOST_STAT(stat) != HOST_STAT_COUNTERS ? n->stat[HOST_STAT(stat)] : n->counters[kind < HOST_COUNTERS ? kind : HOST_COUNTERS];
}

static int host_stat_of(int uid, int stat, const HostNote *note, int now)
{
    HostNote is;
    HostRef r;
    int there = host_find_uid(uid, &r);

    if ((!there || !host_note_face_up(&r)) && host_notes.on && note != 0 && note->uid == uid) {
        return host_note_stat(note, stat);
    }
    if (!there) {
        return 0;
    }
    host_note(&is, &r, now);
    /* the counters that an action before has taken away are still counted: "for each one that was removed" */
    if (HOST_STAT(stat) == HOST_STAT_COUNTERS && host_notes.on && note != 0 && note->uid == uid && host_note_stat(note, stat) > host_note_stat(&is, stat)) {
        return host_note_stat(note, stat);
    }
    return host_note_stat(&is, stat);
}


/* Of the cards used for the last Summon of card uid that fit filter f: how many (stat 0), or the sum of a number of theirs. include/host_causes.h */
static int host_used_sum(DuelAct *a, unsigned int p, const unsigned char *f, int stat);
static int host_used_uids(int uid, int *out);
static int host_event_points(unsigned int p, const unsigned char *g);

static int host_a_level(int n) { return n < 1 ? 1 : n > 12 ? 12 : n; }

/* The number of action s for player p now; each: the monster it changes, or 0. */
static int host_step_amount(DuelAct *a, unsigned int p, const unsigned char *s, int now, const HostRef *each)
{
    int n = HOST_S16(s + 8), v = 0, i;
    HostRef r;
    const unsigned char *g;

    switch (s[10]) {
    case HOST_OF_NOTHING:
        switch (s[6]) {
        case HOST_ZONE_COUNTERS:
            return n * host_counters(a, HOST_STAT_KIND(s[11]));
        case HOST_PER_PAID:                        /* before that is known: at least one */
            return n * (host_paid_of(a->uid) != 0 && host_notes.on ? host_paid_of(a->uid)->n : 1);
        case HOST_PER_CHOSEN:
            return n * (host_notes.on ? host_notes.count : 1);
        case HOST_PER_DIE:
            return n * (host_notes.on ? host_notes.die : 1);
        case HOST_PER_USED:
            return n * host_used_sum(a, p, s + 36, 0);
        case HOST_PER_LINK:
            return n * host_link_number(a, host_asked != 0 ? host_asked : host_program_of(a));
        }
        return s[6] ? n * host_collect(a, p, s[5], s[6], s + 36, now, 0) : n;
    case HOST_OF_SELF:
        v = host_stat_of(a->uid, s[11], &host_notes.self, now);
        break;
    case HOST_OF_EACH:
        v = each != 0 ? host_stat_of(each->uid, s[11], 0, now) : 0;
        break;
    case HOST_OF_CHOSEN:
        for (i = 0; host_notes.on && i < host_notes.n; i++) {
            v += host_stat_of(host_notes.chosen[i].uid, s[11], &host_notes.chosen[i], now);
        }
        break;
    case HOST_OF_CULPRIT:
        if (host_notes.on) {
            v = host_notes.culprit.uid != 0 ? host_stat_of(host_notes.culprit.uid, s[11], &host_notes.culprit, now) : 0;
        } else if ((g = host_asked != 0 ? host_asked : host_program_of(a)) != 0 && host_culprit(a, g[0], &r)) {
            v = host_stat_of(r.uid, s[11], 0, now);
        }
        break;
    case HOST_OF_OTHER:
        if (host_notes.on) {
            v = host_notes.other.uid != 0 ? host_stat_of(host_notes.other.uid, s[11], &host_notes.other, now) : 0;
        } else if ((g = host_asked != 0 ? host_asked : host_program_of(a)) != 0 && host_about(a, g[0], 1, &r)) {
            v = host_stat_of(r.uid, s[11], 0, now);
        }
        break;
    case HOST_OF_PAID:
        v = host_paid_of(a->uid) != 0 && host_notes.on ? host_paid_of(a->uid)->stat[s[11]] : 100;
        break;
    case HOST_OF_USED:
        v = host_used_sum(a, p, s + 36, s[11]);
        break;
    case HOST_OF_BEHIND:
    case HOST_OF_AHEAD:
        v = (int)duel.players[p & 1].lp - (int)duel.players[(1 - p) & 1].lp;
        v = s[10] == HOST_OF_BEHIND ? -v : v;
        v = v < 0 ? 0 : v;
        break;
    case HOST_OF_EVENT:
        v = host_event_points(p, (g = host_asked != 0 ? host_asked : host_program_of(a)));
        break;
    case HOST_OF_CARDS: {
        static HostRef refs[HOST_REFS];

        v = 0;
        for (i = host_collect(a, p, s[5], s[6], s + 36, now, refs) - 1; i >= 0; i--) {
            v += host_stat_of(refs[i].uid, s[11], 0, now);
        }
        break;
    }
    case HOST_OF_LIFE:
    case HOST_OF_THEIR_LIFE:
        v = duel.players[(s[10] == HOST_OF_LIFE ? p : 1 - p) & 1].lp;
        break;
    }
    v = v > 60000 ? 60000 : v;
    v = HOST_STAT(s[11]) >= HOST_STAT_LEVEL ? v * n : v * n / 100;
    return v > 60000 ? 60000 : v < -60000 ? -60000 : v;
}

/* A Special Summon that ignores the Summoning conditions: only a question, never in a program. */
#define HOST_VERB_SUMMON_ANY 255
#define HOST_VERB_PLACE_UP 254
#define HOST_VERB_EQUIP_ON 252         /* HOST_VERB_EQUIP with byte 12 */
#define HOST_VERB_COUNTER_SPELL 253    /* a Spell Counter: only some cards can hold it */
#define HOST_VERB_COUNTER_PUT 256      /* and the kind: one more has to fit */
/* Where a Spell or Trap goes on the field of p: a Field Spell has a zone of its own. */
static int host_place_zone(unsigned int p, int id)
{
    if (card_get_type(id) == 0x16 && card_get_prop5_hi(id) == 2) {
        return duel.players[p & 1].field[10].card.id == 0 ? 10 : -1;
    }
    return duel_pick_st_zone(p);
}

static int host_step_verb(const unsigned char *s)
{
    return s[0] == HOST_VERB_COUNTER && s[13] == 0 && HOST_S16(s + 8) > 0 ? HOST_VERB_COUNTER_PUT + s[12] : s[0] == HOST_VERB_SUMMON && (s[86] & HOST_STEP_IGNORE) ? HOST_VERB_SUMMON_ANY : s[0] == HOST_VERB_PLACE && !(s[60] & HOST_STEP_FACE_DOWN) ? HOST_VERB_PLACE_UP : s[0] == HOST_VERB_COUNTER && s[12] == HOST_COUNTER_SPELL ? HOST_VERB_COUNTER_SPELL : s[0] == HOST_VERB_EQUIP && s[12] ? HOST_VERB_EQUIP_ON : s[0];
}

/* A card verb can do something to the card. */
static int host_self_ref(DuelAct *a, HostRef *r);
int duel_can_special_summon(unsigned int p);                      /* a Normal Summon, by what it asks */
static int host_is_gemini(int id);
static int host_gemini_turn(unsigned int p);
static int host_gemini_can(DuelAct *a, const unsigned char *g);
static void host_wake(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r);
static int host_counters_room(unsigned int p, int z, int kind);
static int host_verb_can(DuelAct *a, unsigned int p, int verb, const HostRef *r)
{
    DuelCard *c = host_ref_card(r);
    DuelSlot *slot = &duel.players[r->p & 1].field[r->zone <= 10 ? r->zone : 0];

    if (r->zone <= 10 && duel_act_can_affect(a, r->p, r->zone, 1) == 0) {
        return 0;
    }
    if (verb >= HOST_VERB_COUNTER_PUT) {
        return host_verb_can(a, p, verb == HOST_VERB_COUNTER_PUT + HOST_COUNTER_SPELL ? HOST_VERB_COUNTER_SPELL : HOST_VERB_COUNTER, r) &&
               host_counters_room(r->p, r->zone, verb - HOST_VERB_COUNTER_PUT) > 0;
    }
    switch (verb) {
    case HOST_VERB_SCRIPT:
        return r->zone <= 10 || !host_is_self(a, r);
    case HOST_VERB_SUMMON:
        if (!card_is_monster(c->id)) {
            return 0;
        }
        if (r->zone <= 10) {
            return r->zone > 4;
        }
        return r->zone == 0xE ? duel_grave_card_usable(p, r->p, r->i) != 0 : duel_card_dfac8(p, c->id, 0) != 0;
    case HOST_VERB_SUMMON_ANY:
        return card_is_monster(c->id) != 0;
    case HOST_VERB_DISCARD:
        return r->zone == 0xB;
    case HOST_VERB_REVEAL:                         /* on the field the Set ones */
        return r->zone > 10 || slot->faceup == 0;
    case HOST_VERB_PLACE:                          /* the Set ones; without that only what stays there */
        return !card_is_monster(c->id) && r->zone > 10 && host_place_zone(p, c->id) >= 0;
    case HOST_VERB_PLACE_UP:
        return !card_is_monster(c->id) && r->zone > 10 && (card_get_prop5_hi(c->id) == 4 || card_get_prop5_hi(c->id) == 2) && host_place_zone(p, c->id) >= 0;
    case HOST_VERB_MOVE:
        return r->zone <= 4 ? duel_first_free_zone(r->p) >= 0 : r->zone < 10 && duel_pick_st_zone(r->p) >= 0;
    case HOST_VERB_LEVEL:
    case HOST_VERB_NAME: case HOST_VERB_ATTRIBUTE: case HOST_VERB_GIVE:
    case HOST_VERB_RACE:
    case HOST_VERB_RULE:
    case HOST_VERB_ATK:
    case HOST_VERB_DEF:
    case HOST_VERB_FACE_DOWN:
        return r->zone <= 4 && slot->faceup != 0;
    case HOST_VERB_FACE_UP:
        return r->zone <= 4 && slot->faceup == 0;
    case HOST_VERB_POSITION:
        return r->zone <= 4;
    case HOST_VERB_ATTACK_AGAIN:
        return r->zone <= 4 && slot->faceup != 0 && (slot->flags >> 22 & 1);
    case HOST_VERB_SWAP_STATS:
        return r->zone <= 4 && slot->faceup != 0;
    case HOST_VERB_CONTROL:
        return r->zone <= 4 && r->p != p && duel_slot_ef098(r->p, r->zone) != 0 && duel_count_free_monster_zones(p) != 0;
    case HOST_VERB_BANISH:
        return !host_forbidden(p, HOST_FORBID_BANISH) && (r->zone != 0xE || duel_088DFE24(p, r->p) != 0);
    case HOST_VERB_TO_HAND:
        return r->zone != 0xD || !host_forbidden(p, HOST_FORBID_DECK_TO_HAND);
    case HOST_VERB_DISABLE:
        return r->zone <= 10 && slot->faceup != 0 && !(slot->flags >> 5 & 1);
    case HOST_VERB_COUNTER:
        return r->zone <= 10 && slot->faceup != 0;
    case HOST_VERB_COUNTER_SPELL:
        return r->zone <= 10 && slot->faceup != 0 && card_get_group_value_1983(c->id) != 0;
    case HOST_VERB_UNION:                          /* a monster has one Union at most */
        return r->zone <= 4 && r->p == p && slot->faceup != 0 && !host_is_self(a, r) && a->zone <= 4 && duel_slot_src_attr8(r->p, r->zone, 0) == 0xFFFF &&
               duel_pick_st_zone(p) >= 0;
    case HOST_VERB_RETARGET:                       /* another monster of the player who is attacked */
        return host_attack_on() && r->zone <= 4 && r->p != (unsigned int)duel_special.player[0] && (duel_special.unk8 != 0 || duel_special.zone[1] != r->zone);
    case HOST_VERB_ATTACH:
        return r->zone <= 4 ? slot->faceup != 0 : r->zone == 0xE && host_verb_can(a, p, HOST_VERB_SUMMON, r);
    case HOST_VERB_SWAP:
        return r->zone <= 4 && r->p != p && a->zone <= 4 && duel_slot_ef098(r->p, r->zone) != 0 && duel_slot_ef098(a->player, a->zone) != 0;
    case HOST_VERB_WAKE:
        return r->zone <= 4 && host_gemini_asleep(r->p, r->zone) && (!host_is_self(a, r) || !host_is_gemini(a->id) || host_gemini_turn(p));
    case HOST_VERB_WEAR: {                         /* from the Spell and Trap Zone it needs no other place */
        HostRef me;

        return r->zone <= 4 && slot->faceup != 0 && !host_is_self(a, r) && (host_self_ref(a, &me) && me.zone > 4 && me.zone < 10 ? me.p == (p & 1) : duel_pick_st_zone(p) >= 0);   /* after a battle it may be on its way */
    }
    case HOST_VERB_COPY: {                         /* the card itself has to be there */
        HostRef me;

        return card_is_monster(c->id) && !host_is_self(a, r) && (r->zone > 10 || slot->faceup != 0) && host_self_ref(a, &me) && me.zone <= 4 && duel.players[me.p].field[me.zone].faceup != 0;
    }
    case HOST_VERB_LAY:
        return card_is_monster(c->id) && (r->zone <= 4 || r->zone > 10) && !(r->zone <= 4 && r->p != (p & 1)) && duel_pick_st_zone(p) >= 0;
    case HOST_VERB_EQUIP_ON:                       /* the monster it goes to was chosen before */
        return card_is_monster(c->id) && duel_pick_st_zone(p) >= 0;
    case HOST_VERB_EQUIP:
        return card_is_monster(c->id) && !host_is_self(a, r) && a->zone <= 4 && CARD_UID(duel.players[a->player].field[a->zone].card) == a->uid &&
               duel_pick_st_zone(p) >= 0;
    }
    return 1;
}

/* The same for a card that is chosen: a monster can choose itself on the field ("other" says no), not in a pile. */
static int host_verb_fits(DuelAct *a, unsigned int p, int verb, const HostRef *r)
{
    return !(host_is_self(a, r) && r->zone > 4) && host_verb_can(a, p, verb, r);
}

/* The same for the card the effect is about, when it is where the action takes cards from. */
static int host_zone_bit(int zone);
static int host_culprit_can(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r)
{
    if (r->zone == HOST_IN_BATTLE) {               /* it is on its way */
        return !host_notes.on;
    }
    return (s[4] == 0 ? r->zone <= 10 : (s[4] & host_zone_bit(r->zone)) != 0) && host_verb_can(a, p, host_step_verb(s), r);
}

/* The number a rank compares, the higher the better; -1 for a face-down card of the field. */
static int host_rank_value(const HostRef *r, int rank)
{
    HostNote is;
    int n;

    if (r->zone <= 10 && duel.players[r->p & 1].field[r->zone].faceup == 0) {
        return -1;
    }
    host_look(&is, r, 1);
    n = is.stat[rank <= HOST_RANK_LOW_ATK ? HOST_STAT_ATK : rank <= HOST_RANK_LOW_DEF ? HOST_STAT_DEF : HOST_STAT_LEVEL];
    return rank == HOST_RANK_LOW_ATK || rank == HOST_RANK_LOW_DEF || rank == HOST_RANK_LOW_LEVEL ? 0x7FFFFF - n : n;
}

static int host_rank_best;             /* what "all with the highest" has begun with */
/* Of n cards only those with the highest or lowest number, and of each name one: not one that action has taken already.
   chosen: 1 it takes cards one after the other, 2 it takes all of them and has begun. */
static int host_keep(const unsigned char *f, HostRef *list, int n, int chosen)
{
    int i, k, best = chosen == 2 ? host_rank_best : 0;

    if (HOST_RANK(f)) {
        for (i = 0; chosen != 2 && i < n; i++) {
            k = host_rank_value(&list[i], HOST_RANK(f));
            best = k > best ? k : best;
        }
        host_rank_best = best;
        for (i = k = 0; i < n; i++) {
            if (host_rank_value(&list[i], HOST_RANK(f)) == best) {
                list[k++] = list[i];
            }
        }
        n = k;
    }
    if (f[7] & HOST_NAMES_DIFFER) {
        int j, out = 0;

        for (i = 0; i < n; i++) {
            int id = host_ref_name(&list[i]);

            for (j = 0; j < out && host_ref_name(&list[j]) != id; j++) {
            }
            for (k = 0; chosen == 1 && j == out && k < host_notes.n && host_notes.chosen[k].name != id; k++) {
            }
            if (j == out && (chosen != 1 || k == host_notes.n)) {
                list[out++] = list[i];
            }
        }
        n = out;
    }
    return n;
}

static int host_step_count(DuelAct *a, unsigned int p, const unsigned char *s);
static int host_step_taking(void);

/* The cards action s can take now, into host_offer; seen: a bit for each instance that is done. */
static int host_step_cards(DuelAct *a, unsigned int p, const unsigned char *s, const unsigned char *seen)
{
    int n, i, k = 0;

    host_top = s[62];
    if (host_top != 0 && (host_top -= host_taken) <= 0) {
        return host_offered = host_top = 0;
    }
    n = host_collect(a, p, s[1], s[4], s + 16, 1, host_offer);
    host_top = 0;

    for (i = 0; i < n; i++) {
        HostRef *r = &host_offer[i];

        if ((seen == 0 || !(seen[r->uid >> 3] >> (r->uid & 7) & 1)) && host_verb_fits(a, p, s[0] == HOST_VERB_SCRIPT && s[61] ? HOST_VERB_SUMMON : host_step_verb(s), r)) {
            host_offer[k++] = *r;
        }
    }
    k = host_keep(s + 16, host_offer, k, seen == 0 || !host_step_taking() ? 0 : s[2] != HOST_PICK_ALL ? 1 : host_notes.count > 0 ? 2 : 0);
    return host_offered = k;
}

/* The player uses the card from the hand or the Graveyard. What happens to a card there has a kind of its own; a card of the hand can also
   answer an event of others. */
static int host_from_pile(DuelAct *a)
{
    return a->b3_4 == 2 && a->kind < HOST_MOMENT_GONE && ((a->zone == 0xE && a->kind == 0) ||
                            (a->zone == 0xB && a->kind != HOST_MOMENT_DRAWN && a->kind != HOST_MOMENT_BATTLE && a->kind != HOST_MOMENT_FROM_FIELD));
}

static int host_by_hand(DuelAct *a)
{
    return a->b3_4 == 3 || host_from_pile(a);
}

/* What an action is about: the game's kind of event, and whether the card is the one it happened to or one that watches. */
static int host_effect_moment(DuelAct *a)
{
    if (a->b3_4 == 3 || host_from_pile(a)) {
        return HOST_MOMENT_MANUAL;
    }
    if (a->b3_4 == 0) {
        return HOST_MOMENT_ACTIVATED;
    }
    if (a->b3_4 == 1 && a->kind >= HOST_MOMENT_NORMAL_SUMMON && a->kind <= HOST_MOMENT_SPECIAL_SUMMON && a->x.s_uid != a->uid) {
        return HOST_MOMENT_WATCH_SUMMON;
    }
    if (a->b3_4 != 0 && a->b3_4 != 3 && a->kind >= HOST_MOMENT_GONE) {     /* also of a card that waits in the hand, in the Graveyard or banished */
        return a->kind;
    }
    if (a->b3_4 == 1 && a->kind == HOST_MOMENT_BATTLE) {
        return HOST_MOMENT_DESTROYS;
    }
    if (a->b3_4 == 1 && a->kind == HOST_MOMENT_FROM_FIELD) {
        return HOST_MOMENT_INSTEAD;
    }
    if (a->b3_4 == 2 && a->zone == 0xF) {
        return HOST_MOMENT_BANISHED;
    }
    if (a->b3_4 == 2 && a->zone != 0xE && a->kind != HOST_MOMENT_DRAWN) {
        return HOST_MOMENT_LEAVES;
    }
    return a->kind;
}

/* The same to look the program up. */
static int host_act_moment(DuelAct *a)
{
    int moment = host_effect_moment(a);

    return a->b3_4 == 1 && host_is_given(a, moment) ? moment | HOST_MOMENT_GIVEN : moment;
}

/* the player the effect belongs to */
static unsigned int host_effect_owner(DuelAct *a)
{
    return a->player ^ a->opp;
}

/* A card can have more effects for one moment, and an effect can be "one of these". The action remembers what was chosen in a word that
   the game uses only for a fifth target: bits 0 to 3 the action + 1, 4 to 7 the place in host_more of an
   activation of several effects, high byte the effect + 1. */
#define HOST_CHOSEN_STEP(a) ((int)((a)->w[5] & 0xF) - 1)
#define HOST_CHOSEN_EFFECT(a) ((int)((a)->w[5] >> 8) - 1)
/* The effects for one moment that a card has already done: they are posted again one after the other. Many cards can be at it together. */
static struct {
    unsigned short uid;
    unsigned char kind;
    unsigned char done;                /* a bit each, 0 = a free place */
} host_again[32];
extern unsigned int duel_w_089147E0;   /* effects that wait for a chain */
extern int duel_w_089148E8, duel_w_089148F0;       /* a chain is being made; it resolves */

static int host_again_place(DuelAct *a)            /* -1 none */
{
    int i;

    for (i = 0; i < 32; i++) {
        if (host_again[i].done != 0 && host_again[i].uid == a->uid && host_again[i].kind == a->kind) {
            return i;
        }
    }
    return -1;
}

static int host_effect_done(DuelAct *a, int n)
{
    int i = host_by_hand(a) || a->b3_4 == 0 ? -1 : host_again_place(a);

    return i >= 0 && (host_again[i].done >> n & 1);
}

static int host_effect_ready(DuelAct *a, DuelAct *b, const unsigned char *g, int n);
static int host_ask_condition(DuelAct *a, unsigned int p, const unsigned char *g);
static DuelAct *host_link;             /* the link before this one, while host_effect_cond looks for an effect */

/* The effect the action stands for; n: which of those for its moment. */
static const unsigned char *host_program_n(DuelAct *a, int *n)
{
    int moment = host_act_moment(a);
    const unsigned char *g;
    DuelAct *link = host_link != 0 ? host_link : a > duel_chain.acts && a < duel_chain.acts + 16 ? a - 1 : 0;       /* in the chain it is the one before */
    int i;

    *n = HOST_CHOSEN_EFFECT(a);
    if (*n >= 0) {
        return host_card_program_nth(a->id, moment, *n);
    }
    *n = 0;
    if (host_card_program_nth(a->id, moment, 1) != 0) {
        for (i = 0; (g = host_card_program_nth(a->id, moment, i)) != 0; i++) {
            if (!host_effect_done(a, i) && host_effect_ready(a, link, g, i)) {
                *n = i;
                return g;
            }
        }
    }
    return host_card_program(a->id, moment);
}

static const unsigned char *host_program_of(DuelAct *a)
{
    int n;

    return host_program_n(a, &n);
}

/* An effect of the player's card is activated: which one, for its video (include/host_clips.h). */
void host_clip_activated(void *act)
{
    DuelAct *a = act;
    const unsigned char *g;
    int i;

    if (host_card_slot(a->id) < 0) {
        return;
    }
    g = host_program_of(a);
    for (i = 0; i < HOST_EFFECTS && (g == 0 || (host_card_program_at(a->id, i) != g && host_card_given_at(a->id, i) != g)); i++) {
    }
    duel_host_call(HOST_CALL_ACTIVATED, host_effect_owner(a), a->id, i);      /* HOST_EFFECTS: one borrowed from a card of the game, or none */
}

/* The first action; -1 when the player still has to say which one it is. */
static int host_first_step(DuelAct *a, const unsigned char *g)
{
    return g[61] == 0 ? 0 : HOST_CHOSEN_STEP(a);
}

/* The card of the program (or of its action) `who` is, or is not, what the filter says; before anything has happened. */
static int host_is_now(DuelAct *a, unsigned int p, const unsigned char *g, int who, int not, const unsigned char *filter, int now)
{
    HostAsker old;
    int ok;
    HostRef r;

    if (who == HOST_OF_SELF) {
        if (!host_find_uid(a->uid, &r)) {
            return 0;
        }
    } else if (who != HOST_OF_EACH) {
        if (!host_about(a, g[0], who == HOST_OF_OTHER, &r)) {
            return 0;
        }
    } else {
        if (!host_wearer(a->uid, &r)) {            /* the monster it is equipped to */
            return 0;
        }
    }
    old = host_ask(a->uid, a);
    ok = host_filter(filter, &r, p, now) != (not != 0);
    host_asker = old;
    return ok;
}

/* The condition of action s, when it is one that can be asked before the effect resolves: not about cards an action chooses. */
static int host_only_now(DuelAct *a, unsigned int p, const unsigned char *g, const unsigned char *s, int now)
{
    return s[84] == 0 || s[84] == HOST_OF_CHOSEN || host_is_now(a, p, g, s[84], s[85] & 1, s + 64, now);
}

/* "Only if" of the program. */
static const unsigned char *host_clause(const unsigned char *g, int i)
{
    return g + HOST_PROGRAM_HEAD + g[2] * HOST_PROGRAM_STEP + i * HOST_CLAUSE;
}

static int host_deeds_of(DuelAct *a, unsigned int p, const unsigned char *c);

/* c: the bytes 6 to 11 of the program or the first ones of a clause; f: the filter. */
static int host_condition_one(DuelAct *a, unsigned int p, const unsigned char *g, const unsigned char *c, const unsigned char *f, int now)
{
    int count, theirs;

    switch (c[0]) {
    case HOST_IF_NONE:
        return 1;
    case HOST_IF_CARD:
        return host_is_now(a, p, g, c[1], c[2], f, now);
    case HOST_IF_PHASE:
        return (c[1] == HOST_SIDE_BOTH || (duel.turn_player == (p & 1)) == (c[1] == HOST_SIDE_SELF)) && (c[3] >> duel.phase & 1);
    case HOST_IF_COMPARE:
        count = c[1] ? duel.players[p & 1].lp : host_collect(a, p, HOST_SIDE_SELF, c[3], f, now, 0);
        theirs = c[1] ? duel.players[(1 - p) & 1].lp : host_collect(a, p, HOST_SIDE_OPPONENT, c[3], f, now, 0);
        return c[2] == 0 ? count > theirs : c[2] == 1 ? count < theirs : count == theirs;
    case HOST_IF_DID:
        count = host_deeds_of(a, p, c);
        break;
    case HOST_IF_LIFE:
        count = duel.players[(c[1] == HOST_SIDE_OPPONENT ? 1 - p : p) & 1].lp;
        break;
    case HOST_IF_COUNTERS:
        count = c[1] == 0 ? host_counters(a, c[3]) : host_counters_side(p, c[1] - 1, c[3], 0);
        break;
    case HOST_IF_USED:
        count = host_used_sum(a, p, f, 0);
        break;
    case HOST_IF_BATTLE:
        return host_battle_is(a, p, c, f);
    case HOST_IF_CHAIN:
        count = host_link_number(a, g);
        break;
    case HOST_IF_THROWN:
        if (a->uid <= 0 || a->uid >= (int)sizeof host_thrown || host_thrown[a->uid] == 0) {
            return 0;
        }
        count = host_thrown[a->uid] - 1;
        break;
    default:
        if (HOST_WAS(f) == HOST_WAS_LINKED && host_never_linked(a->uid)) {
            return 0;
        }
        count = host_collect(a, p, c[1], c[3], f, now, 0);
    }
    return c[2] ? count <= (int)HOST_U16(c + 4) : count >= (int)HOST_U16(c + 4);
}

static int host_condition(DuelAct *a, unsigned int p, const unsigned char *g, int now)
{
    int i, ok = 1;

    if (g[6] != HOST_IF_LIST) {
        return host_condition_one(a, p, g, g + 6, g + 36, now);
    }
    for (i = 0; i < g[90]; i++) {
        const unsigned char *c = host_clause(g, i);

        if (i > 0 && c[8]) {                       /* "or": the ones before are enough */
            if (ok) {
                return 1;
            }
            ok = 1;
        }
        ok = ok && host_condition_one(a, p, g, c, c + 16, now);
    }
    return ok;
}

/* What holds as long as card q,i is there: action s of g holds now. The game asks for the numbers of a monster in the middle of asking for
   others: a condition inside of a condition is not met. p,z: the monster it is for. */
static int host_foe_fits(int source, unsigned int q, const unsigned char *s, unsigned int p, int z)
{
    int uid = z <= 4 ? (int)CARD_UID(duel.players[p & 1].field[z].card) : 0, role = s[90], k, ok;
    HostAsker old;
    HostRef r;

    k = !host_fight.on || uid <= 1 ? -1 : uid == host_fight.uid[0] ? 0 : uid == host_fight.uid[1] ? 1 : -1;
    if (k < 0 || host_fight.asks != 0) {
        return 0;
    }
    if (host_fight.uid[1] == 0 || role == HOST_ROLE_DIRECT) {
        return host_fight.uid[1] == 0 && role == HOST_ROLE_DIRECT;
    }
    if ((role == HOST_ROLE_ATTACKER && k != 0) || (role == HOST_ROLE_TARGET && k != 1) || !host_find_uid(host_fight.uid[1 - k], &r) || r.zone > 4) {
        return 0;
    }
    old = host_ask(source, 0);
    host_fight.asks = k + 1;
    ok = host_filter(s + 64, &r, q, 0) != (s[85] & 1);
    host_fight.asks = 0;
    host_asker = old;
    return ok;
}

static int host_holds(unsigned int q, int i, const unsigned char *g, const unsigned char *s, unsigned int p, int z)
{
    static int inside;
    DuelCard *source = &duel.players[q & 1].field[i].card;
    DuelAct a = { 0 };
    int ok;

    if (i > 4 && g[0] == HOST_WHEN_ALWAYS && card_is_monster(source->id)) {      /* an equipment */
        return 0;
    }
    if (s[84] == HOST_OF_FOE && !host_foe_fits(CARD_UID(*source), q, s, p, z)) {
        return 0;
    }
    if (g[6] == HOST_IF_NONE && (s[84] == 0 || s[84] == HOST_OF_FOE)) {
        return 1;
    }
    if (inside) {
        return 0;
    }
    a.id = field_get_card(q, i);
    a.player = q;
    a.zone = i;
    a.uid = CARD_UID(*source);
    inside = 1;
    ok = host_condition(&a, q, g, 0) && (s[84] == HOST_OF_FOE || host_only_now(&a, q, g, s, 0));
    inside = 0;
    return ok;
}

static int host_aimed(DuelAct *a, int i, HostRef *r);
/* The action asks for cards on the field: targets, chosen at the activation. */
static int host_step_targeted(const unsigned char *s)
{
    int v = s[0];

    if (HOST_STEP_RESULTS(s)) {                    /* the throw comes after the targets */
        return 0;
    }
    if (s[HOST_STEP_NUMBER] && s[6] == HOST_PER_PAID) {      /* how many is only known when the cost is paid */
        return 0;
    }
    return s[2] == HOST_PICK_CHOOSE && s[4] != 0 && (s[4] & ~(HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP)) == 0 &&
           !(s[60] & (HOST_STEP_THEY_CHOOSE | HOST_STEP_NO_TARGET)) && HOST_LIKE(s + 16) != HOST_OF_PAID && (v == HOST_VERB_CHOOSE || (v >= HOST_VERB_DESTROY && v <= HOST_VERB_CONTROL) || v == HOST_VERB_RULE ||
           (v >= HOST_VERB_DISABLE && v <= HOST_VERB_RACE) || v == HOST_VERB_COUNTER || v == HOST_VERB_EQUIP || v == HOST_VERB_SWAP || v == HOST_VERB_UNION || v == HOST_VERB_ATTACH || v == HOST_VERB_RETARGET || v == HOST_VERB_SCRIPT || v == HOST_VERB_COPY);
}

/* The same for cards of the Graveyard or banished, which are targets too: everybody sees them. They are chosen in a list. */
static int host_step_aims(const unsigned char *s)
{
    int v = s[0], open = HOST_ZONE_GRAVEYARD | HOST_ZONE_BANISHED;

    return s[2] == HOST_PICK_CHOOSE && (s[4] & open) != 0 && (s[4] & ~(open | HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP)) == 0 && s[3] <= 5 && s[62] == 0 &&
           !HOST_STEP_RESULTS(s) && !(s[HOST_STEP_NUMBER] && s[6] == HOST_PER_PAID) && !(s[60] & (HOST_STEP_THEY_CHOOSE | HOST_STEP_NO_TARGET)) && HOST_LIKE(s + 16) != HOST_OF_PAID &&
           (v == HOST_VERB_CHOOSE || (v >= HOST_VERB_BANISH && v <= HOST_VERB_SUMMON) || v == HOST_VERB_EQUIP || v == HOST_VERB_COPY);
}

static int host_effect_aims(DuelAct *a, const unsigned char *g)
{
    int k = g != 0 ? host_first_step(a, g) : -1;

    return k >= 0 && host_only_now(a, host_effect_owner(a), g, HOST_STEP(g, k), 1) && host_step_aims(HOST_STEP(g, k));
}

static int host_effect_targeted(DuelAct *a, const unsigned char *g)
{
    int k = g != 0 ? host_first_step(a, g) : -1;

    return k >= 0 && !(HOST_STEP(g, k)[0] == HOST_VERB_UNION && a->zone > 4) && host_only_now(a, host_effect_owner(a), g, HOST_STEP(g, k), 1) && host_step_targeted(HOST_STEP(g, k));
}

extern int duel_targeting_off;
static int host_aim_side;              /* + 1: the computer goes on with "up to N" on the side of its first target only */

static int host_costs_self(const unsigned char *g);
static int host_step_target_one(DuelAct *a, const unsigned char *g, const unsigned char *s, unsigned int p, int z)
{
    unsigned int own = host_effect_owner(a);
    HostAsker old;
    HostRef r;
    int i;

    for (i = 0; duel_targeting_off == 0 && i < a->n_targets && i < 5; i++) {     /* choosing them: each once */
        if ((duel_act_target(a, i) & 0xFFFF) == (p | (unsigned int)z << 8) || (host_aim_side != 0 && p != (unsigned int)host_aim_side - 1)) {
            return 0;
        }
    }
    if (z > 10 || !(s[4] & (z > 4 ? HOST_ZONE_SPELL_TRAP : HOST_ZONE_MONSTER)) ||
        (s[1] != HOST_SIDE_BOTH && s[1] != (p == own ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) || duel.players[p & 1].field[z].card.id == 0 ||
        duel_act_can_target(a, p, z) == 0) {
        return 0;
    }
    r.p = p;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(duel.players[p & 1].field[z].card);
    /* the card that is Tributed to pay cannot be the target */
    if (host_costs_self(g) && p == a->player && z == a->zone) {
        return 0;
    }
    if ((s[16 + 7] & 16) && r.uid == a->uid) {     /* "not the card itself" */
        return 0;
    }
    old = host_ask(a->uid, a);
    i = host_filter(s + 16, &r, own, 1);
    host_asker = old;
    return i && host_verb_fits(a, own, s[0] == HOST_VERB_COUNTER || s[0] == HOST_VERB_EQUIP ? host_step_verb(s) : s[0], &r);
}
static int host_step_target(DuelAct *a, const unsigned char *g, const unsigned char *s, unsigned int p, int z)
{
    HostRef list[22], r;
    unsigned int q;
    int n = 0, i;

    if (!host_step_target_one(a, g, s, p, z)) {
        return 0;
    }
    if (!HOST_RANK(s + 16)) {
        return 1;
    }
    for (q = 0; q < 2; q++) {                      /* only the highest, or the lowest, of all that can be chosen */
        for (i = 0; i <= 10; i++) {
            if (host_step_target_one(a, g, s, q, i)) {
                r.p = q;
                r.zone = i;
                r.i = 0;
                r.uid = CARD_UID(duel.players[q].field[i].card);
                list[n++] = r;
            }
        }
    }
    for (n = host_keep(s + 16, list, n, 0), i = 0; i < n && (list[i].p != p || list[i].zone != z); i++) {
    }
    return i < n;
}

static int host_effect_target(DuelAct *a, unsigned int p, int z)
{
    const unsigned char *g = host_program_of(a);
    int k = g != 0 ? host_first_step(a, g) : -1;

    return k >= 0 && host_step_target(a, g, HOST_STEP(g, k), p, z);
}

#define HOST_PILE_NOTE(a, n) (0x2000 | (n) << 9 | ((a)->uid & 0x1FF))
/* Effect n by hand is the one of a Union: it is used in two zones, and once in a turn. */
static int host_unites(DuelAct *a, int n)
{
    const unsigned char *g = a->b3_4 == 3 ? host_card_program_nth(a->id, HOST_MOMENT_MANUAL, n) : 0;

    return g != 0 && HOST_STEP(g, 0)[0] == HOST_VERB_UNION;
}

/* the note of host_effect_use: kind 1 with the number of the effect * 256; a change of control is kind 1 with 2 and the player */
static int host_effect_used_one(DuelAct *a, int n)
{
    unsigned int e;

    if (a->b3_4 != 3 || host_unites(a, n)) {                            /* in a pile the card has no zone: the note is on the player */
        for (e = duel.players[a->player].effects; e != 0; e = duel.effects[e].next) {
            if ((duel.effects[e].kind & 0xF) == 1 && duel.effects[e].src == a->id && duel.effects[e].arg == HOST_PILE_NOTE(a, n)) {
                return 1;
            }
        }
        return 0;
    }
    for (e = duel.players[a->player].field[a->zone].effects; e != 0; e = duel.effects[e].next) {
        if ((duel.effects[e].kind & 0xF) == 1 && duel.effects[e].src == a->id && duel.effects[e].arg == n << 8) {
            return 1;
        }
    }
    return 0;
}

/* The same effect, or one of the same group. */
static int host_group_with(const unsigned char *g, const unsigned char *other)
{
    return g == other || (g != 0 && other != 0 && HOST_PROGRAM_GROUP(g) != 0 && HOST_PROGRAM_GROUP(g) == HOST_PROGRAM_GROUP(other));
}

static int host_effect_used(DuelAct *a, int n)
{
    int moment = host_act_moment(a), i;
    const unsigned char *g = host_card_program_nth(a->id, moment, n), *other;

    if (g == 0 || HOST_PROGRAM_GROUP(g) == 0) {
        return host_effect_used_one(a, n);
    }
    for (i = 0; (other = host_card_program_nth(a->id, moment, i)) != 0; i++) {
        if (host_group_with(g, other) && host_effect_used_one(a, i)) {
            return 1;
        }
    }
    return 0;
}

/* ---- costs: one in the head of the program, or a list. The costs between two "or" are one way to pay, all of them together. */
typedef struct HostCost {
    int kind, n, up_to;
    int side, to, zones;               /* of HOST_COST_MOVE */
    const unsigned char *filter;
} HostCost;

static int host_costs_n(const unsigned char *g)
{
    return g[3] == HOST_COST_NONE ? 0 : g[3] == HOST_COST_LIST ? g[91] : 1;
}

static HostCost host_cost(const unsigned char *g, int i)
{
    const unsigned char *c = g[3] == HOST_COST_LIST ? host_clause(g, g[90] + i) : 0;
    HostCost k;

    k.kind = c != 0 ? c[0] : g[3];
    k.n = HOST_U16(c != 0 ? c + 4 : g + 4);
    k.up_to = c != 0 ? c[9] : 0;
    k.side = c != 0 && (c[0] == HOST_COST_MOVE || c[0] == HOST_COST_COUNTERS) ? c[1] : HOST_SIDE_SELF;
    k.to = c != 0 && c[0] == HOST_COST_MOVE ? c[2] : 0;
    k.zones = c != 0 && (c[0] == HOST_COST_MOVE || c[0] == HOST_COST_COUNTERS) ? c[3] : 0;       /* of counters the kind */
    k.filter = c != 0 ? c + 16 : g + 16;
    return k;
}

/* The end of the way to pay that begins with cost i. */
static int host_way_end(const unsigned char *g, int i)
{
    for (i++; i < host_costs_n(g) && !host_clause(g, g[90] + i)[8]; i++) {
    }
    return i;
}

static int host_cost_self(int kind)
{
    return kind == HOST_COST_TRIBUTE_SELF || kind == HOST_COST_BANISH_SELF || kind == HOST_COST_SELF_TO_HAND || kind == HOST_COST_SEND_SELF;
}

/* The zones its cards come from, 0 when it takes none. */
static int host_cost_zones(const HostCost *c)
{
    switch (c->kind) {
    case HOST_COST_MOVE:
        return c->zones;
    case HOST_COST_DISCARD:
    case HOST_COST_TO_DECK:
    case HOST_COST_BANISH_HAND:
    case HOST_COST_REVEAL:
        return HOST_ZONE_HAND;
    case HOST_COST_TRIBUTE:
        return HOST_ZONE_MONSTER;
    case HOST_COST_BANISH_GRAVE:
    case HOST_COST_GRAVE_TO_DECK:
        return HOST_ZONE_GRAVEYARD;
    case HOST_COST_SEND_DECK:
        return HOST_ZONE_DECK;
    case HOST_COST_SEND_FIELD:
    case HOST_COST_TO_HAND:
    case HOST_COST_BANISH_FIELD:
        return HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP;
    }
    return 0;
}

/* The card itself pays, whatever way is chosen: it cannot be a target. */
static int host_costs_self(const unsigned char *g)
{
    int i, self = 0;

    for (i = 0; i < host_costs_n(g); i++) {
        if (i > 0 && host_clause(g, g[90] + i)[8]) {
            if (!self) {
                return 0;
            }
            self = 0;
        }
        self |= host_cost_self(host_cost(g, i).kind);
    }
    return self;
}

/* Paying can make room for a monster. */
static int host_cost_frees(const unsigned char *g)
{
    int i;

    for (i = 0; i < host_costs_n(g); i++) {
        HostCost c = host_cost(g, i);

        if (host_cost_self(c.kind) || ((host_cost_zones(&c) & HOST_ZONE_MONSTER) && c.side != HOST_SIDE_OPPONENT)) {
            return 1;
        }
    }
    return 0;
}

static int host_is_token(int id);
static void host_move(unsigned int p, const HostRef *r, int to);

/* The card can go there. */
static int host_cost_goes(unsigned int p, const HostRef *r, int to)
{
    const DuelCard *c = host_ref_card(r);

    if (to == HOST_TO_BANISHED && (host_forbidden(p, HOST_FORBID_BANISH) || (r->zone == 0xE && !duel_088DFE24(p, r->p)))) {
        return 0;
    }
    if (r->zone == 0xB && to == HOST_TO_GRAVEYARD && (r->p != p || !duel_hand_can_discard(p, 1, 0, 0, 0))) {
        return 0;
    }
    return !(to == HOST_TO_HAND && host_is_token(c->id)) && !(r->zone <= 4 && to != HOST_TO_TRIBUTE && duel_field_protected(r->p, r->zone));
}

/* It goes there. */
static void host_cost_go(DuelAct *a, unsigned int p, const HostRef *r, int to)
{
    static const unsigned char piles[] = { 0xE, 0xF, 0xB, 0xD };
    DuelCard *c = host_ref_card(r);

    if (r->zone <= 10) {
        if (to == HOST_TO_TRIBUTE) {
            duel_088D1AC8(r->p, r->zone);
        } else {
            duel_act_apply(a, 1u << (r->zone + r->p * 16), piles[to], 0);
        }
    } else if (r->zone == 0xB && to == HOST_TO_GRAVEYARD) {
        duel_088CAE24(r->p, c, 0);
    } else if (r->zone == 0xB && to == HOST_TO_BANISHED) {
        duel_088CACF0(r->p, c, 0);
    } else if (r->zone == 0xB && to == HOST_TO_DECK) {
        duel_088CA384(r->p, r->i, 0);
    } else if (r->zone == 0xE && to == HOST_TO_BANISHED) {
        duel_088CB400(r->p, c, 0);
    } else if (r->zone == 0xE && to == HOST_TO_DECK) {
        duel_088CA428(r->p, r->uid, 0);
    } else if (r->zone == 0xD && to == HOST_TO_GRAVEYARD) {
        duel_088C626C(r->p, r->uid, 0);
    } else if (r->zone == 0xD && to == HOST_TO_HAND) {
        duel_088CB55C(r->p, c, 1);
    } else {
        host_move(p, r, piles[to]);
    }
    if (to == HOST_TO_DECK || r->zone == 0xD) {
        duel_088C78E0(r->p);
    }
}

/* The cards that can pay cost c for player p, into host_offer. room: only monsters that leave a free zone on the field of player room - 1. */
static int host_cost_cards(DuelAct *a, unsigned int p, const HostCost *c, const unsigned char *seen, int room)
{
    int tribute = c->kind == HOST_COST_TRIBUTE || (c->kind == HOST_COST_MOVE && c->to == HOST_TO_TRIBUTE);
    int n = host_collect(a, p, tribute && c->side == HOST_SIDE_SELF ? HOST_SIDE_BOTH : c->side, host_cost_zones(c), c->filter, 1, host_offer);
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
        if (room != 0 && (r->zone > 4 || r->p != (unsigned int)room - 1 || !duel_zone_usable(r->p, r->zone))) {
            continue;
        }
        if (tribute) {
            /* one of the opponent instead of the own ones: when the game lets p Tribute it, as after Soul Exchange */
            if (!host_tributable_by(a->id, c->side == HOST_SIDE_SELF ? p : r->p, r->p, r->zone)) {
                continue;
            }
        }
        if (c->kind == HOST_COST_MOVE && !host_cost_goes(p, r, c->to)) {
            continue;
        }
        if (c->kind == HOST_COST_BANISH_GRAVE && !duel_088DFE24(p, p)) {
            continue;
        }
        host_offer[k++] = *r;
    }
    return host_offered = k;
}

/* A monster that comes by its own Summon needs a free zone. When there is none on that field (side: its player + 1), the first card of cost `at` has to
   leave one. */
static struct { int side, at; } host_room;

/* Whether every cost of the way from `first` to `end` finds its cards when no card pays twice. done: how many cards cost `at` has already. */
#define HOST_UNITS 32
static struct {
    unsigned char fits[HOST_CLAUSES + 2][64];      /* by cost: a bit for each instance; then for the card that makes room, and for the targets, which are chosen after the cost */
    unsigned char of[HOST_UNITS];                  /* the cost each card is for */
    unsigned char taker[512];                      /* unit + 1 */
    unsigned char tried[64];
} host_match;

static int host_match_unit(int u)
{
    const unsigned char *fits = host_match.fits[host_match.of[u]];
    int uid;

    for (uid = 2; uid < 512; uid++) {
        if ((fits[uid >> 3] >> (uid & 7) & 1) && !(host_match.tried[uid >> 3] >> (uid & 7) & 1)) {
            host_match.tried[uid >> 3] |= 1 << (uid & 7);
            if (host_match.taker[uid] == 0 || host_match_unit(host_match.taker[uid] - 1)) {
                host_match.taker[uid] = u + 1;
                return 1;
            }
        }
    }
    return 0;
}

/* without: a card that is taken for something else, 0 none. The offers of each cost are in host_match.fits already. */
static int host_match_all(int units, int without)
{
    int u, k;

    duel_bzero(host_match.taker, sizeof host_match.taker);
    for (u = 0; u < units; u++) {
        duel_bzero(host_match.tried, sizeof host_match.tried);
        if (without != 0) {
            host_match.tried[without >> 3] |= 1 << (without & 7);
        }
        k = host_match_unit(u);
        if (!k) {
            return 0;
        }
    }
    return 1;
}

static int host_step_cards(DuelAct *a, unsigned int p, const unsigned char *s, const unsigned char *seen);

/* The targets are chosen after the cost: as many as are needed have to be left. Adds them to the cards that are looked for. */
static int host_match_targets(DuelAct *a, unsigned int p, const unsigned char *g, int units)
{
    unsigned char *fits = host_match.fits[HOST_CLAUSES + 1];
    const unsigned char *s;
    int k, z, n, left;
    unsigned int q;

    if (g[0] == HOST_WHEN_OWN_SUMMON || a->n_targets != 0 || g[2] == 0 || (g[61] && HOST_CHOSEN_STEP(a) < 0)) {
        return units;
    }
    k = host_first_step(a, g);
    if (k < 0 || k >= g[2] || (!host_step_targeted(HOST_STEP(g, k)) && !host_step_aims(HOST_STEP(g, k)))) {
        return units;
    }
    s = HOST_STEP(g, k);
    duel_bzero(fits, 64);
    if (host_step_aims(s)) {
        for (n = host_step_cards(a, p, s, 0); n-- > 0;) {
            fits[host_offer[n].uid >> 3] |= 1 << (host_offer[n].uid & 7);
        }
    } else {
        for (q = 0; q < 2; q++) {
            for (z = 0; z <= 10; z++) {
                if (host_step_target(a, g, s, q, z)) {
                    n = CARD_UID(duel.players[q].field[z].card);
                    fits[n >> 3] |= 1 << (n & 7);
                }
            }
        }
    }
    for (left = s[89] ? 1 : host_step_count(a, p, s); left > 0 && units < HOST_UNITS; left--) {
        host_match.of[units++] = HOST_CLAUSES + 1;
    }
    return units;
}

static int host_match_begin(DuelAct *a, unsigned int p, const unsigned char *g, int first, int end, int from, int done, const unsigned char *seen)
{
    int i, k, units = 0;

    for (i = from; i < end; i++) {
        HostCost c = host_cost(g, i);

        if (host_cost_zones(&c) == 0) {
            continue;
        }
        if (host_room.side != 0 && host_room.at == i && (i != from || done == 0)) {
            duel_bzero(host_match.fits[HOST_CLAUSES], sizeof host_match.fits[0]);
            host_cost_cards(a, p, &c, seen, host_room.side);
            for (k = 0; k < host_offered; k++) {
                host_match.fits[HOST_CLAUSES][host_offer[k].uid >> 3] |= 1 << (host_offer[k].uid & 7);
            }
        }
        duel_bzero(host_match.fits[i - first], sizeof host_match.fits[0]);
        host_cost_cards(a, p, &c, seen, 0);
        for (k = 0; k < host_offered; k++) {
            host_match.fits[i - first][host_offer[k].uid >> 3] |= 1 << (host_offer[k].uid & 7);
        }
        for (k = i == from ? done : 0; k < (c.up_to ? 1 : c.n) && units < HOST_UNITS; k++) {
            host_match.of[units++] = k == 0 && host_room.side != 0 && host_room.at == i ? HOST_CLAUSES : i - first;
        }
    }
    return host_match_targets(a, p, g, units);
}

static int host_way_payable(DuelAct *a, unsigned int p, const unsigned char *g, int first)
{
    int end = host_way_end(g, first), i, lp = duel.players[p & 1].lp, deck = duel.players[p & 1].n_d, counters[HOST_COUNTER_ANY + 1] = { 0 }, sides[HOST_COUNTER_ANY + 1] = { 0 }, self = 0;

    for (i = first; i < end; i++) {
        HostCost c = host_cost(g, i);
        int least = c.up_to ? 1 : c.n;

        switch (c.kind) {
        case HOST_COST_TRIBUTE_SELF:               /* from the hand it is discarded, from the Graveyard banished */
            if (self++ || a->zone == 0xF || !(a->zone == 0xB ? duel_hand_can_discard(p, 1, 0, 0, 0) : a->zone == 0xE ? duel_088DFE24(p, p) : host_tributable_by(a->id, p, a->player, a->zone))) {
                return 0;
            }
            break;
        case HOST_COST_BANISH_SELF:
        case HOST_COST_SELF_TO_HAND:
        case HOST_COST_SEND_SELF:
            if ((c.kind == HOST_COST_BANISH_SELF && host_forbidden(p, HOST_FORBID_BANISH)) || self++ || a->zone > 10 || CARD_UID(duel.players[a->player].field[a->zone].card) != a->uid) {
                return 0;
            }
            break;
        case HOST_COST_LIFE:
            if (lp <= c.n) {
                return 0;
            }
            lp -= c.n;
            break;
        case HOST_COST_HALF_LIFE:
            if (lp <= 1) {
                return 0;
            }
            lp -= lp >> 1;
            break;
        case HOST_COST_COUNTERS:
            if (c.side == 0) {                     /* on the card itself */
                if ((counters[c.zones & 31] += c.n) > host_counters(a, c.zones)) {
                    return 0;
                }
            } else if (host_counters_side(p, c.side - 1, c.zones, 0) < c.n || (sides[c.zones & 31] += c.n) > host_counters_side(p, HOST_SIDE_BOTH, c.zones, 0)) {
                return 0;
            }
            break;
        case HOST_COST_MILL:
        case HOST_COST_SEND_DECK:
            if ((deck -= least) < 0) {
                return 0;
            }
            break;
        case HOST_COST_DISCARD:
            if (!duel_hand_can_discard(p, least, a->uid, 0, 0)) { /* a Spell cannot pay with itself */
                return 0;
            }
            break;
        }
    }
    return host_match_all(host_match_begin(a, p, g, first, end, first, 0, 0), 0);
}

/* p can pay, one way or another */
static int host_effect_affordable(DuelAct *a, unsigned int p, const unsigned char *g)
{
    int i;

    for (i = 0; i < host_costs_n(g); i = host_way_end(g, i)) {
        if (host_way_payable(a, p, g, i)) {
            return 1;
        }
    }
    return host_costs_n(g) == 0;
}

extern int duel_atk_direct, duel_atk_tz;
#include "host_causes.h"
#include "host_history.h"
#include "host_does.h"

static int host_is_token(int id)
{
    return card_is_attribute9(id) != 0;
}

/* What happens to other cards is one kind of moment, what happens to a player another one. */
static int host_waits_for(int when, int kind)
{
    return kind == (when >= HOST_WHEN_PLAYER_DRAWS && when <= HOST_WHEN_PLAYER_DAMAGED ? HOST_MOMENT_PLAYER : HOST_MOMENT_GONE);
}

int host_answers_now(int id, int kind, const void *b)
{
    const unsigned char *g;
    int n;

    if (b == 0) {
        return host_card_answers(id, kind);
    }
    for (n = 0; (g = host_card_program_nth(id, HOST_MOMENT_MANUAL, n)) != 0; n++) {
        if (g[15] == HOST_WHEN_THEY_ACTIVATE) {
            return 1;
        }
    }
    return host_card_when(id, HOST_MOMENT_ACTIVATED, HOST_WHEN_THEY_ACTIVATE);
}

/* A card in the hand or Set waits for this moment. */
void host_window(int kind, unsigned int ev)
{
    int q, i;

    for (q = 0; q < 2; q++) {
        DuelPlayer *pl = &duel.players[q];

        for (i = 0; i < 10 + (int)pl->n_hand; i++) {
            int id = i < 10 ? pl->field[i].card.id : pl->hand[i - 10].id;

            if (id != 0 && (i >= 10 || (i > 4 && pl->field[i].faceup == 0)) && host_card_answers(id, kind)) {
                duel_088AFD5C(kind, ev);
                return;
            }
        }
    }
}

/* It harms the card or the player it is about: the computer does not answer itself with it. */
static int host_harms(const unsigned char *g)
{
    int k, v;

    for (k = 0; k < g[2]; k++) {
        const unsigned char *s = HOST_STEP(g, k);

        v = s[0];
        if (v == HOST_VERB_NEGATE || v == HOST_VERB_NEGATE_ATTACK || (s[2] == HOST_PICK_CULPRIT && ((v >= HOST_VERB_DESTROY && v <= HOST_VERB_TO_DECK) || v == HOST_VERB_DISABLE || v == HOST_VERB_FACE_DOWN))) {
            return 1;
        }
    }
    return 0;
}

/* The attack, the Summon or the activation b that program g answers has just happened, and it is of the right player. */
static int host_answer_ok(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g, int when)
{
    int mine;

    if (when == HOST_WHEN_THEY_ACTIVATE) {
        if (b == 0) {
            return 0;
        }
        mine = (unsigned int)(b->player ^ b->opp) == p;
    } else if (when == HOST_WHEN_THEY_ATTACK) {
        if (a->kind != HOST_MOMENT_ATTACK || a->idx == 0) {
            return 0;
        }
        mine = (unsigned int)duel_special.player[0] == p;
    } else {
        if (a->kind < HOST_MOMENT_NORMAL_SUMMON || a->kind > HOST_MOMENT_SPECIAL_SUMMON) {
            return 0;
        }
        mine = a->x.s_player == p;
    }
    return (g[HOST_PROGRAM_WHOSE] == 2 || g[HOST_PROGRAM_WHOSE] == mine) && !(mine && duel_player_type[p] == 1 && host_harms(g));
}

/* a Spell or Trap: what the opponent has just done (b: the link of the chain it answers) is what it waits for; the others: the game's event
   is exactly the one of the effect */
static int host_effect_moment_ok(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g)
{
    unsigned int turn = duel.turn_player;

    if (g[0] == HOST_WHEN_MANUAL &&
        (g[1] & (HOST_PROGRAM_HAND | HOST_PROGRAM_GRAVE)) != (a->b3_4 == 3 ? 0 : a->zone == 0xB ? HOST_PROGRAM_HAND : HOST_PROGRAM_GRAVE)) {
        return 0;
    }
    if (g[0] == HOST_WHEN_MANUAL && a->b3_4 == 3 && a->zone > 4 && card_is_monster(a->id) && HOST_STEP(g, 0)[0] != HOST_VERB_UNION &&
        !(HOST_STEP(g, 0)[0] == HOST_VERB_SUMMON && HOST_STEP(g, 0)[2] == HOST_PICK_SELF)) {
        return 0;                                  /* as an equipment it has no other effect by hand */
    }
    if (g[0] != HOST_WHEN_MANUAL && (g[1] & (HOST_PROGRAM_HAND | HOST_PROGRAM_GRAVE)) != (a->b3_4 != 2 || a->kind < HOST_MOMENT_GONE || (a->kind >= HOST_MOMENT_TO_HAND && a->kind != HOST_MOMENT_PHASE) ? 0 : HOST_PROGRAM_PLACE(a->zone))) {
        return 0;
    }
    if ((g[1] & HOST_PROGRAM_ANSWER) && !host_waits_for(g[0], a->kind)) {
        return 0;
    }
    if (!host_cause_ok(a, b, p, g)) {
        return 0;
    }
    /* a script can want one way of being Summoned (byte 14), and an effect for both turns one thing to answer (byte 15) */
    if (g[14] != 0 && a->kind >= HOST_MOMENT_NORMAL_SUMMON && a->kind <= HOST_MOMENT_SPECIAL_SUMMON && !(g[14] >> (a->kind - HOST_MOMENT_NORMAL_SUMMON) & 1)) {
        return 0;
    }
    if (g[0] == HOST_WHEN_MANUAL && g[15] != 0) {
        return host_answer_ok(a, b, p, g, g[15]) && (g[15] != HOST_WHEN_THEY_ACTIVATE || (host_uid_fits(a, b->uid, g + 66, p) && host_aims_fit(a, b, g, p) && host_does_fit(b, g, p)));
    }
    if (g[1] & HOST_PROGRAM_ANSWER) {              /* host_cause_ok has looked at the rest */
        return 1;
    }
    switch (g[0]) {
    case HOST_WHEN_BATTLES:
    case HOST_WHEN_BATTLED:
        return g[60] == HOST_ROLE_ANY || g[60] == ((unsigned int)a->idx >> 9 & 3);
    case HOST_WHEN_THEY_ATTACK:
    case HOST_WHEN_THEY_SUMMON:
    case HOST_WHEN_THEY_ACTIVATE:
        return host_answer_ok(a, b, p, g, g[0]);
    case HOST_WHEN_THEY_TRY:
        return b == 0 && a->kind >= HOST_MOMENT_TRY_NORMAL && a->kind <= HOST_MOMENT_TRY_SPECIAL && a->x.s_player != p;
    case HOST_WHEN_DRAW_PHASE:
        return a->idx == HOST_PHASE_DRAW && turn == p && duel.phase == 0 && !host_no_draw(p) && duel.players[p & 1].n_d != 0;
    case HOST_WHEN_BATTLE_END:
    case HOST_WHEN_STANDBY:
    case HOST_WHEN_END_PHASE:
        if (a->kind == HOST_MOMENT_PHASE && a->b3_4 != 2 && g[0] != HOST_WHEN_BATTLE_END) {
            return 0;                              /* on the field they have the moment of the game: HOST_MOMENT_STANDBY */
        }
        if (a->kind == HOST_MOMENT_PHASE && a->idx != (g[0] == HOST_WHEN_STANDBY ? HOST_PHASE_STANDBY : g[0] == HOST_WHEN_END_PHASE ? HOST_PHASE_END : HOST_PHASE_BATTLE_END)) {
            return 0;
        }
        return g[60] == HOST_SIDE_BOTH || (turn == p) == (g[60] == HOST_SIDE_SELF);
    case HOST_WHEN_WATCH_SUMMON:
        return g[60] == HOST_SIDE_BOTH || (a->x.s_player == p) == (g[60] == HOST_SIDE_SELF);
    case HOST_WHEN_SPELL:
        return g[60] == HOST_SIDE_BOTH || ((unsigned int)(a->idx & 1) == p) == (g[60] == HOST_SIDE_SELF);
    case HOST_WHEN_DESTROYED:
    case HOST_WHEN_DESTROYED_BATTLE:
    case HOST_WHEN_DESTROYED_EFFECT:
        return a->x.s_b15 && !(HOST_PROGRAM_STATE(g) && a->x.s_b17);
    case HOST_WHEN_INSTEAD:
        return (g[65] & HOST_BY_OTHER) == (a->idx & HOST_BY_OTHER) && ((g[65] & 3) == HOST_BY_ANY || (g[65] & 3) == (a->idx & 3));
    case HOST_WHEN_LEAVES:                         /* not from the Graveyard or the hand */
        return a->kind == HOST_MOMENT_BATTLE || a->kind == HOST_MOMENT_FROM_FIELD;
    case HOST_WHEN_MANUAL:                         /* beside one for both players' turns, one that is not */
        return (g[1] & 2) || (!host_card_quick(a->id) && a->b3_4 == 3 && a->zone < 5) || (turn == p && (duel.phase == 2 || duel.phase == 4) && b == 0 && a->kind == 0);
    }
    return 1;
}

/* The attack that is going on can still be stopped. */
static int host_attack_on(void)
{
    return !(duel.mode & 1) && (duel.mode >> 1 & 1) &&
           duel_special.uid == (int)CARD_UID(duel.players[duel_special.player[0] & 1].field[duel_special.zone[0]].card);
}

/* Action k of g can do something now. */
static int host_self_ref(DuelAct *a, HostRef *r);

static int host_fuse_plain(const unsigned char *g, const unsigned char *s);
static int host_fuse_ready(DuelAct *a, unsigned int p, const unsigned char *s);
static int host_rite_plain(unsigned int p, const unsigned char *s);
static int host_rite_ready(DuelAct *a, unsigned int p, const unsigned char *s);

static int host_step_changes(DuelAct *a, unsigned int p, const unsigned char *g, const unsigned char *s)
{
    const unsigned char *before = host_asked;
    int n;

    if (s[0] == HOST_VERB_DRAW && s[7] >> 1) {
        n = HOST_S16(s + 8);
        return (s[1] != HOST_SIDE_OPPONENT && (int)duel.players[p & 1].n_hand < n) || (s[1] != HOST_SIDE_SELF && (int)duel.players[(1 - p) & 1].n_hand < n);
    }
    host_asked = g;
    n = host_step_amount(a, p, s, 1, 0);
    host_asked = before;
    return n > 0;
}

static int host_step_ready(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g, int k)
{
    const unsigned char *s = HOST_STEP(g, k);
    int frees = host_cost_frees(g);
    unsigned int q;
    int z;

    if (!host_only_now(a, p, g, s, 1)) {
        return 0;
    }
    if (s[2] == HOST_PICK_USED) {
        int uids[HOST_NOTES], n = host_used_uids(a->uid, uids);
        HostRef r;

        if (s[0] == HOST_VERB_SUMMON && (duel_phase_ok2(p) == 0 || duel_count_free_monster_zones(s[63] ? 1 - p : p) == 0)) {
            return 0;
        }
        while (n-- > 0) {
            if (host_find_uid(uids[n], &r) && (s[4] & host_zone_bit(r.zone)) && host_verb_can(a, p, host_step_verb(s), &r)) {
                return 1;
            }
        }
        return 0;
    }
    switch (s[0]) {
    case HOST_VERB_UNION:
        if (a->zone > 4) {                         /* it is an equipment: back to the Monster Zone */
            return a->zone < 10 && duel_phase_ok2(p) != 0 && duel_count_free_monster_zones(p) != 0;
        }
        break;
    case HOST_VERB_FUSION:
        return host_fuse_plain(g, s) ? duel_088A6E5C(a, (int)b) : host_fuse_ready(a, p, s);
    case HOST_VERB_RITUAL:
        return host_rite_plain(p, s) ? duel_088B23AC(a, (int)b) : host_rite_ready(a, p, s);
    case HOST_VERB_BLOCK:
        return (s[1] != HOST_SIDE_OPPONENT && host_zones_free(p, s) != 0) || (s[1] != HOST_SIDE_SELF && host_zones_free(1 - p, s) != 0);
    case HOST_VERB_NEGATE:
    case HOST_VERB_NEGATE_SUMMON:
    case HOST_VERB_FORBID:
    case HOST_VERB_NOTHING: case HOST_VERB_THROW: case HOST_VERB_AGAIN:
    case HOST_VERB_DAMAGE_RULE:
    case HOST_VERB_MORE_SUMMONS:
    case HOST_VERB_WIN:
        return 1;
    case HOST_VERB_LIFE:
        return s[7] >> 1 != 1 || host_step_changes(a, p, g, s);
    case HOST_VERB_PAY:
        return duel.players[p & 1].lp > HOST_S16(s + 8);
    case HOST_VERB_NEGATE_ATTACK:
        return host_attack_on();
    case HOST_VERB_ATTACK_PLAYER:
        return host_attack_on() && duel_special.unk8 == 0;
    case HOST_VERB_END_BATTLE:
        return duel.phase == 3;
    case HOST_VERB_LOOK_HAND:
        return duel.players[(s[1] == HOST_SIDE_SELF ? p : 1 - p) & 1].n_hand != 0;
    case HOST_VERB_DECLARE:
        return 1;
    case HOST_VERB_EXCAVATE:
    case HOST_VERB_LOOK_DECK:
    case HOST_VERB_ORDER:
        return duel.players[(s[1] == HOST_SIDE_OPPONENT ? 1 - p : p) & 1].n_d != 0;
    case HOST_VERB_DAMAGE:
    case HOST_VERB_GAIN_LP:
    case HOST_VERB_DRAW:
    case HOST_VERB_MILL:
        return host_step_changes(a, p, g, s);
    case HOST_VERB_BECOMES:
        return a->zone >= 5 && a->zone < 10 && duel_phase_ok2(p) != 0 && duel_count_free_monster_zones(p) != 0;
    case HOST_VERB_ATTACH:
        if (s[4] == HOST_ZONE_MONSTER) {
            break;
        }                                          /* fall through */
    case HOST_VERB_TOKEN:
    case HOST_VERB_SUMMON:
        if (duel_phase_ok2(p) == 0 || (duel_count_free_monster_zones(s[63] ? 1 - p : p) == 0 && !(frees && !s[63]))) {
            return 0;
        }
        if (s[0] == HOST_VERB_TOKEN) {
            return host_token_of(s, 0) != 0 && host_step_count(a, p, s) > 0;
        }
        break;
    }
    if (s[0] == HOST_VERB_SCRIPT && s[2] == HOST_PICK_CHOOSE && s[3] == 0) {
        return 1;                                  /* no cards to choose */
    }
    if (s[2] == HOST_PICK_EQUIPPED) {
        HostRef worn;

        return host_wearer(a->uid, &worn) && host_culprit_can(a, p, s, &worn);
    }
    if (s[2] == HOST_PICK_CULPRIT || s[2] == HOST_PICK_OTHER) {
        HostRef about;

        return host_about(a, g[0], s[2] == HOST_PICK_OTHER, &about) && host_culprit_can(a, p, s, &about);
    }
    if (s[2] == HOST_PICK_SELF) {                  /* paying can move it: the hand and the Graveyard are looked at again then */
        HostRef self;

        if (s[0] == HOST_VERB_WAKE) {
            return host_self_ref(a, &self) && host_verb_can(a, p, HOST_VERB_WAKE, &self);
        }
        if (s[0] == HOST_VERB_SUMMON && g[0] == HOST_WHEN_MANUAL && a->b3_4 == 3) {
            return a->zone > 4;                    /* from the Spell and Trap Zone */
        }
        if (host_step_verb(s) >= HOST_VERB_COUNTER_PUT && g[3] != HOST_COST_COUNTERS && host_self_ref(a, &self) && self.zone <= 10 && duel.players[self.p & 1].field[self.zone].faceup) {      /* paying with some of them makes room */
            return host_counters_room(self.p, self.zone, s[12]) > 0;
        }
        return s[0] != HOST_VERB_SUMMON || !host_from_pile(a) || (host_self_ref(a, &self) && host_verb_can(a, p, host_step_verb(s), &self));
    }
    if (k == host_first_step(a, g) && host_step_targeted(s)) {
        int n = 0;

        for (q = 0; q < 2; q++) {
            for (z = 0; z <= 10; z++) {
                n += host_step_target(a, g, s, q, z) != 0;
            }
        }
        z = host_step_count(a, p, s);
        return z > 0 && n >= (s[89] ? 1 : z);
    }
    if (k == host_first_step(a, g) && host_step_aims(s)) {
        z = host_step_count(a, p, s);
        return z > 0 && host_step_cards(a, p, s, 0) >= (s[89] ? 1 : z);
    }
    if (s[0] == HOST_VERB_SCRIPT && s[3] > 1 && !s[89]) {
        return host_step_cards(a, p, s, 0) >= s[3];
    }
    return host_step_cards(a, p, s, 0) != 0 && (s[2] == HOST_PICK_ALL || host_step_count(a, p, s) > 0);
}

/* ---- the duel as a script of the player sees it (include/host_script.h) */
static int host_find_uid(int uid, HostRef *r)
{
    static const unsigned char piles[] = { 0xB, 0xE, 0xD, 0xF, 0xC };
    unsigned int k;

    r->uid = uid;
    for (r->p = 0; r->p < 2; r->p++) {
        r->i = 0;
        for (r->zone = 0; r->zone <= 10; r->zone++) {
            if (host_ref_card(r)->id != 0 && CARD_UID(*host_ref_card(r)) == uid) {
                return 1;
            }
        }
        for (k = 0; k < sizeof piles; k++) {
            int n = duel_zone_count(r->p, piles[k]);

            r->zone = piles[k];
            for (r->i = 0; (int)r->i < n; r->i++) {
                if (CARD_UID(*host_ref_card(r)) == uid) {
                    return 1;
                }
            }
        }
    }
    for (r->i = 0; r->i < 2; r->i++) {
        if (duel_special.slot[r->i].card.id != 0 && CARD_UID(duel_special.slot[r->i].card) == uid) {
            r->p = duel_special.player[r->i] & 1;
            r->zone = HOST_IN_BATTLE;
            return 1;
        }
    }
    return 0;
}

static int host_world_find(int uid, HostPlace *out, int stats)
{
    HostRef r;
    DuelStats st;
    DuelSlot *slot;

    if (!host_find_uid(uid, &r)) {
        return 0;
    }
    slot = &duel.players[r.p].field[r.zone <= 10 ? r.zone : 0];
    out->id = host_ref_card(&r)->id;
    out->player = r.p;
    out->zone = r.zone;
    out->face_up = r.zone <= 10 ? slot->faceup != 0 : r.zone == 0xE || r.zone == 0xF;
    out->defense = r.zone <= 4 && slot->pos != 0;
    out->atk = card_get_atk(out->id);
    out->def = card_get_def(out->id);
    if (stats && r.zone <= 4) {
        duel_field_stats(r.p, r.zone, &st);
        out->atk = st.atk;
        out->def = st.def;
    }
    return 1;
}

static int host_world_zone(unsigned int p, int zones, unsigned short *uids, int room)
{
    static const struct { short bit; unsigned char from, to; } parts[] = { { HOST_ZONE_MONSTER, 0, 4 }, { HOST_ZONE_SPELL_TRAP, 5, 9 }, { 256, 10, 10 },
        { HOST_ZONE_HAND, 0xB, 0xB }, { HOST_ZONE_DECK, 0xD, 0xD }, { HOST_ZONE_GRAVEYARD, 0xE, 0xE }, { HOST_ZONE_BANISHED, 0xF, 0xF } };
    unsigned int k;
    int n = 0;
    HostRef r;

    r.p = p;
    for (k = 0; k < sizeof parts / sizeof parts[0]; k++) {
        if (!(zones & parts[k].bit)) {
            continue;
        }
        for (r.zone = parts[k].from; r.zone <= parts[k].to; r.zone++) {
            int count = r.zone > 10 ? duel_zone_count(p, r.zone) : duel.players[p & 1].field[r.zone].card.id != 0;

            for (r.i = 0; (int)r.i < count && n < room; r.i++) {
                uids[n++] = CARD_UID(*host_ref_card(&r));
            }
        }
    }
    return n;
}

static int host_world_fits(unsigned int p, int self, int uid, const unsigned char *filter, int printed)
{
    HostRef r;

    return host_find_uid(uid, &r) && !((filter[7] & 16) && uid == self) && host_filter_as(self, filter, &r, p, !printed);
}

static void host_script_begin(HostScriptCall *call, HostWorld *world, DuelAct *a, unsigned int p, const unsigned char *g)
{
    int moment = host_effect_moment(a);

    duel_bzero(call, sizeof *call);
    world->find = host_world_find;
    world->zone = host_world_zone;
    world->fits = host_world_fits;
    world->lp[0] = duel.players[0].lp;
    world->lp[1] = duel.players[1].lp;
    world->turn = duel.turn;
    world->turn_player = duel.turn_player & 1;
    call->world = world;
    call->p = p & 1;
    call->card = a->uid;
    if (g[0] == HOST_WHEN_THEY_ATTACK || (g[0] == HOST_WHEN_MANUAL && a->kind == HOST_MOMENT_ATTACK)) {
        call->event = duel_special.uid;
        call->event_side = duel_special.player[0] & 1;
    } else if (g[0] == HOST_WHEN_THEY_SUMMON || moment == HOST_MOMENT_WATCH_SUMMON || (moment >= HOST_MOMENT_NORMAL_SUMMON && moment <= HOST_MOMENT_SPECIAL_SUMMON)) {
        call->event = a->x.s_uid;
        call->event_side = a->x.s_player;
    } else if (a->b3_4 == 1 && g[0] == HOST_WHEN_ATTACKS) {
        call->event = a->uid;
        call->event_side = a->player;
    } else if (a->b3_4 == 2 && !host_from_pile(a)) { /* it was sent somewhere: whose it was */
        call->event = a->uid;
        call->event_side = g[0] == HOST_WHEN_DISCARDED || g[0] == HOST_WHEN_MILLED ? a->player : a->x.s_player;
    }
}

/* The answers of the scripts that change nothing are the same as long as the duel is: the game asks for them at every picture. */
static struct {
    const unsigned char *g;
    int card, event;
    int value[2];
} host_answers[32];
static int host_answered;

static int *host_answer(const unsigned char *g, int card, int event, int *is_new)
{
    static Duel then;                              /* the duel the answers are about */
    const unsigned int *x = (const unsigned int *)&then, *y = (const unsigned int *)&duel;
    unsigned int k;
    int i;

    for (k = 0; k < sizeof then / 4 && x[k] == y[k]; k++) {
    }
    if (k < sizeof then / 4) {
        then = duel;
        host_answered = 0;
    }
    for (i = 0; i < host_answered; i++) {
        if (host_answers[i].g == g && host_answers[i].card == card && host_answers[i].event == event) {
            *is_new = 0;
            return host_answers[i].value;
        }
    }
    i = host_answered < 32 ? host_answered++ : (int)(k = 31);
    host_answers[i].g = g;
    host_answers[i].card = card;
    host_answers[i].event = event;
    *is_new = 1;
    return host_answers[i].value;
}

static int host_ask_condition(DuelAct *a, unsigned int p, const unsigned char *g)
{
    HostScriptCall call;
    HostWorld world;
    int is_new;
    int *value;
    int ok;

    host_script_begin(&call, &world, a, p, g);
    value = host_answer(g, a->uid, call.event, &is_new);
    if (is_new) {
        ok = host_script_condition(g, &call);      /* it can ask for other answers in between */
        value = host_answer(g, a->uid, call.event, &is_new);
        value[0] = ok;
    }
    return value[0];
}

/* "Once per turn" and "once per duel" for all copies of the card: a note on the player with the number of the effect. */
#define HOST_LIMIT_NOTE(i) (0x9000 | (i))
static int host_effect_index(DuelAct *a, const unsigned char *g)
{
    int i;

    for (i = 0; i < HOST_EFFECTS - 1 && host_card_program_at(a->id, i) != g && host_card_given_at(a->id, i) != g; i++) {
    }
    return i;
}

static int host_limit_used(DuelAct *a, unsigned int p, const unsigned char *g)
{
    unsigned int e;
    int i, noted = 0;                  /* a bit for each effect of the group */
    int kind = g[64] == HOST_LIMIT_DUEL ? 5 : 1;

    if (g[64] == HOST_LIMIT_NONE) {
        return 0;
    }
    for (i = 0; i < HOST_EFFECTS; i++) {
        const unsigned char *other = host_card_program_at(a->id, i) != 0 ? host_card_program_at(a->id, i) : host_card_given_at(a->id, i);

        noted |= (i == host_effect_index(a, g) || (other != 0 && host_group_with(g, other))) << i;
    }
    for (e = duel.players[p & 1].effects; e != 0; e = duel.effects[e].next) {
        if ((duel.effects[e].kind & 0xF) == kind && duel.effects[e].src == a->id && duel.effects[e].arg >= HOST_LIMIT_NOTE(0) &&
            duel.effects[e].arg < HOST_LIMIT_NOTE(HOST_EFFECTS) && (noted >> (duel.effects[e].arg - HOST_LIMIT_NOTE(0)) & 1)) {
            return 1;
        }
    }
    return 0;
}

/* ---- an effect of several actions one after the other can be used only when all of them are possible: "add this card, then that one" */
/* The zones where action s brings cards, for either player. What it changes on the field counts too: a filter can ask for it. */
static int host_step_brings(const unsigned char *s)
{
    switch (s[0]) {
    case HOST_VERB_DRAW: case HOST_VERB_TO_HAND:
        return HOST_ZONE_HAND | HOST_ZONE_EXTRA;
    case HOST_VERB_TO_DECK:
        return HOST_ZONE_DECK | HOST_ZONE_EXTRA;
    case HOST_VERB_BANISH:
        return HOST_ZONE_BANISHED;
    case HOST_VERB_MILL: case HOST_VERB_SEND: case HOST_VERB_DESTROY: case HOST_VERB_DISCARD: case HOST_VERB_NEGATE: case HOST_VERB_NEGATE_SUMMON:
        return HOST_ZONE_GRAVEYARD | HOST_ZONE_BANISHED;
    case HOST_VERB_CHOOSE: case HOST_VERB_REVEAL: case HOST_VERB_LOOK_HAND: case HOST_VERB_LOOK_DECK: case HOST_VERB_ORDER: case HOST_VERB_DAMAGE:
    case HOST_VERB_GAIN_LP: case HOST_VERB_LIFE: case HOST_VERB_PAY: case HOST_VERB_NOTHING: case HOST_VERB_THROW: case HOST_VERB_DECLARE: case HOST_VERB_EXCAVATE:
        return 0;
    case HOST_VERB_FUSION: case HOST_VERB_RITUAL:
        return HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP | HOST_ZONE_GRAVEYARD | HOST_ZONE_BANISHED;
    }
    return HOST_ZONE_MONSTER | HOST_ZONE_SPELL_TRAP;
}

/* The cards it takes are not where they were for the next action. */
static int host_step_moves(int verb)
{
    return (verb >= HOST_VERB_DESTROY && verb <= HOST_VERB_SUMMON) || verb == HOST_VERB_DISCARD || verb == HOST_VERB_PLACE || verb == HOST_VERB_EQUIP || verb == HOST_VERB_LAY;
}

static struct {
    int n;                             /* cards that are needed */
    unsigned char step[HOST_PROGRAM_STEPS * HOST_BATCH];
    unsigned char fits[HOST_PROGRAM_STEPS][64];            /* a bit for each card that action can take */
    unsigned char taken[512];          /* + 1: which of them has this card */
    unsigned char tried[64];
} host_need;

static void host_see(unsigned char *seen, unsigned int uid);
static int host_need_card(int i)
{
    int uid;

    for (uid = 0; uid < 512; uid++) {
        if ((host_need.fits[host_need.step[i]][uid >> 3] >> (uid & 7) & 1) && !(host_need.tried[uid >> 3] >> (uid & 7) & 1)) {
            host_see(host_need.tried, uid);
            if (host_need.taken[uid] == 0 || host_need_card(host_need.taken[uid] - 1)) {
                host_need.taken[uid] = i + 1;
                return 1;
            }
        }
    }
    return 0;
}

/* The actions after the first one, k, are possible too, with other cards than those before them take. Not asked for: an action that depends on
   the one before or on a condition, that takes all that fit, that happens later, or whose cards an action before it can bring. */
static int host_sequence_ready(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g, int first)
{
    int k, i, n, brought = 0, room = duel_count_free_monster_zones(p);

    duel_bzero(&host_need, sizeof host_need);
    for (k = first; k < g[2]; k++) {
        const unsigned char *s = HOST_STEP(g, k);

        if (s[0] == HOST_VERB_SCRIPT) {
            return 1;
        }
        if ((s[2] == HOST_PICK_CHOOSE || s[2] == HOST_PICK_RANDOM) && s[4] != 0 && !(s[60] & HOST_STEP_IF_DID) && s[84] == 0 && s[88] == HOST_LATER_NOT && !s[HOST_STEP_MAYBE] && !HOST_STEP_RESULTS(s)
            && s[0] != HOST_VERB_FUSION && s[0] != HOST_VERB_RITUAL && s[0] != HOST_VERB_UNION && s[0] != HOST_VERB_ATTACH && s[0] != HOST_VERB_RETARGET && !(s[4] & brought)) {
            if (s[0] == HOST_VERB_SUMMON && !(brought & (HOST_ZONE_MONSTER | HOST_ZONE_GRAVEYARD)) && !host_cost_frees(g) && !s[63]) {
                room -= s[89] ? 1 : host_step_count(a, p, s);
                if (room < 0) {
                    return 0;
                }
            }
            n = host_step_cards(a, p, s, 0);
            i = s[89] ? 1 : host_step_count(a, p, s);
            if ((n < i && !(k == first && host_step_targeted(s))) || (k > first && s[0] != HOST_VERB_SUMMON && !host_step_ready(a, b, p, g, k))) {
                return 0;
            }
            if (host_step_moves(s[0])) {
                n = host_step_cards(a, p, s, 0);
                while (n-- > 0) {
                    host_see(host_need.fits[k], host_offer[n].uid);
                }
                while (i-- > 0 && host_need.n < (int)sizeof host_need.step) {
                    host_need.step[host_need.n++] = k;
                }
            }
        }
        brought |= host_step_brings(s);
    }
    for (i = 0; i < host_need.n; i++) {
        duel_bzero(host_need.tried, sizeof host_need.tried);
        if (!host_need_card(i)) {
            return 0;
        }
    }
    return 1;
}

static int host_one_more;              /* the activation has begun: asked of another effect of its group (host_more_step) */
static int host_more_taken(DuelAct *a, int n);
/* Effect g, the n-th for this moment, can be activated. */
static int host_effect_ready_now(DuelAct *a, DuelAct *b, const unsigned char *g, int n)
{
    unsigned int p = host_effect_owner(a);
    int k = 0;

    if (!(host_one_more == 2) && (!host_effect_moment_ok(a, b, p, g) || !host_gemini_can(a, g))) {
        return 0;
    }
    /* once per turn: the note is on the zone until the end of the turn */
    if (!host_one_more && host_by_hand(a) && (!(g[1] & HOST_PROGRAM_NO_LIMIT) || duel_player_type[p] == 1) && host_effect_used(a, n)) {
        return 0;
    }
    if (!host_one_more && host_limit_used(a, p, g)) {
        return 0;
    }
    if (!host_condition(a, p, g, 1)) {
        return 0;
    }
    if (!host_effect_affordable(a, p, g) || (HOST_U16(g + 62) != 0 && duel.players[p & 1].lp <= (int)HOST_U16(g + 62))) {
        return 0;
    }
    if ((g[1] & HOST_PROGRAM_CONDITION) && !host_ask_condition(a, p, g)) {
        return 0;
    }
    if (g[2] > 1 && HOST_STEP(g, 0)[0] == HOST_VERB_SCRIPT && !host_step_ready(a, b, p, g, 1)) {   /* what `pick` will ask for is there */
        return 0;
    }
    if (g[61] == 0) {                              /* the first action whose condition is met */
        while (k < g[2] && (HOST_STEP_RESULTS(HOST_STEP(g, k)) || !host_only_now(a, p, g, HOST_STEP(g, k), 1))) {
            k++;
        }
        if (g[HOST_LUCK_EACH] && k == g[2]) {      /* all of them depend on the throw: one can happen */
            for (k = 0; k < g[2]; k++) {
                if (HOST_STEP_RESULTS(HOST_STEP(g, k)) && host_step_ready(a, b, p, g, k)) {
                    return 1;
                }
            }
        }
        return k < g[2] && host_step_ready(a, b, p, g, k) && host_sequence_ready(a, b, p, g, k);
    }
    for (k = 0; k < g[2]; k++) {
        if (host_step_ready(a, b, p, g, k)) {
            return 1;
        }
    }
    return 0;
}

static int host_effect_ready(DuelAct *a, DuelAct *b, const unsigned char *g, int n)
{
    const unsigned char *before = host_asked;
    int ready;

    host_asked = g;
    ready = host_effect_ready_now(a, b, g, n);
    host_asked = before;
    return ready;
}

static int host_posting;               /* host_effect_next asks, it is not a new moment */

static int host_effect_cond(DuelAct *a, int b)
{
    int n;
    const unsigned char *g;
    int ok;

    if (!host_posting && duel_w_089147E0 == 0 && duel_w_089148E8 == 0 && duel_w_089148F0 == 0) {
        duel_bzero(host_again, sizeof host_again); /* nothing is left of the last moment */
    }
    host_link = (DuelAct *)b;
    g = host_program_n(a, &n);
    ok = g != 0 && !host_effect_done(a, n) && host_effect_ready(a, (DuelAct *)b, g, n);
    host_link = 0;
    return ok;
}

/* The n-th effect of a trigger is over: the next one for the same moment, if it still can. */
static void host_effect_next(DuelAct *a, int n)
{
    int i, k;

    if (a->b3_4 == 0 || host_by_hand(a) || host_card_program_nth(a->id, host_act_moment(a), 1) == 0) {
        return;
    }
    i = host_again_place(a);
    for (k = 0; i < 0 && k < 32; k++) {
        if (host_again[k].done == 0) {
            i = k;
            host_again[i].uid = a->uid;
            host_again[i].kind = a->kind;
        }
    }
    if (i < 0) {
        return;
    }
    host_again[i].done |= 1 << n;
    {
        const unsigned char *g = host_card_program_nth(a->id, host_act_moment(a), n), *other;

        for (k = 0; (other = host_card_program_nth(a->id, host_act_moment(a), k)) != 0; k++) {
            host_again[i].done |= host_group_with(g, other) << k;
        }
    }
    host_posting = 1;
    if (duel_0884F30C((unsigned int)a->player << 31 | (unsigned int)a->kind << 25 | (unsigned int)a->opp << 24 | (unsigned int)a->b3_4 << 21 |
                      (unsigned int)a->zone << 16 | a->id, a->uid, a->idx) == 0) {
        host_again[i].done = 0;
    }
    host_posting = 0;
}

/* the player may refuse */
static int host_effect_ask(DuelAct *a, int b)
{
    int n;
    const unsigned char *g = host_program_n(a, &n);
    int said = g != 0 && host_limit_used(a, host_effect_owner(a), g) ? -1 : g != 0 && (g[1] & 1) ? duel_088619FC(a, b) : 1;

    if (said < 0) {
        host_effect_next(a, n);
    }
    return said;
}

static void host_see(unsigned char *seen, unsigned int uid)
{
    seen[uid >> 3] |= 1 << (uid & 7);
}

/* The card of host_offer the list has given back, -1 when it is none of them. */
static int host_chosen(void)               /* its place in host_offer; -2: the cursor came back without a card */
{
    int uid = host_pick_uid();
    int i;

    if (uid < 0) {
        return -2;
    }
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

/* Face-up into a zone of the field of q. */
static void host_move_to(const HostRef *r, unsigned int q, int z)
{
    duel_cmd(0x3F, (r->uid & 0x3FF) << 6 | ((r->p & 1) | r->zone << 1), (q & 1) | z << 1, 0x10);
}

/* One card that is not on the field. */
static void host_apply_pile(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r)
{
    DuelCard *c = host_ref_card(r);
    int verb = s[0];
    unsigned int q = s[63] ? 1 - p : p;                /* the field of a Special Summon */
    int to;

    switch (verb) {
    case HOST_VERB_BANISH:
        if (r->zone == 0xB) {
            duel_088CACF0(r->p, c, 0);
        } else if (r->zone == 0xE) {
            duel_088CB400(r->p, c, 0);
        } else {
            host_move(p, r, 0xF);
            host_banished(c, 0);
        }
        break;
    case HOST_VERB_PLACE:
        to = host_place_zone(p, c->id);
        if (to >= 0) {
            duel_cmd(0x41, (r->uid & 0x3FF) << 6 | ((r->p & 1) | r->zone << 1), (p & 1) | to << 1, !(s[60] & HOST_STEP_FACE_DOWN));
        }
        break;
    case HOST_VERB_DISCARD:
    case HOST_VERB_SEND:
        if (r->zone == 0xB) {
            if (s[0] == HOST_VERB_DISCARD) {
                duel_088CAB04(r->p, r->i, r->p != p);
            } else {
                duel_088CAE24(r->p, c, r->p != p);
            }
        } else if (r->zone == 0xC || r->zone == 0xF) {
            host_move(p, r, 0xE);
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
        } else if (r->zone != 0xD) {               /* one of the Deck only changes its place: host_placed */
            host_move(p, r, 0xD);
        }
        break;
    case HOST_VERB_SUMMON:
        if (duel_count_free_monster_zones(q) != 0 && duel_phase_ok2(p) != 0) {
            duel_0882619C(q, c, !(s[60] & HOST_STEP_FACE_DOWN), s[60] & (HOST_STEP_DEFENSE | HOST_STEP_FACE_DOWN) ? 1 : 2, a->id << 16 | (HOST_LIKE_NAMED(s + 16) != 0));      /* the text of one names the other: the way it asks to be Summoned */
        }
        break;
    }
}

/* The cards of the field in refs, together. */
static void host_apply_field(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *refs, int count)
{
    int n_value;
    int verb = s[0];
    int amount = verb == HOST_VERB_ATK || verb == HOST_VERB_DEF ? host_step_amount(a, p, s, 1, 0) : 0;
    unsigned int m = 0;
    int i;

    for (i = 0; i < count; i++) {
        unsigned int q = refs[i].p;
        int z = refs[i].zone;
        unsigned int points;
        int down;

        if (z > 10) {
            continue;
        }
        m |= 1 << (z + q * 16);
        switch (verb) {
        case HOST_VERB_MOVE:                       /* one: the next would go to the same free zone */
            down = z <= 4 ? duel_first_free_zone(q) : duel_pick_st_zone(q);
            if (down >= 0) {
                duel_088CA184(q | z << 8, q | down << 8);
            }
            return;
        case HOST_VERB_RULE:                       /* until the end of the turn: an entry of kind 4 */
            for (down = 0; down < HOST_RULES; down += 12) {
                if (HOST_U32(s + 12) >> down & 0xFFF) {
                    duel_088C87D8(a, q, z, a->id, HOST_RULE_LASTS(s), HOST_RULE_ENTRY(down) | (HOST_U32(s + 12) >> down & 0xFFF));
                }
            }
            break;
        case HOST_VERB_ATK:
        case HOST_VERB_DEF:
            if (s[10] == HOST_OF_EACH) {
                amount = host_step_amount(a, p, s, 1, &refs[i]);
            }
            points = amount < 0 ? -amount : amount;
            down = amount < 0;
            if (s[7] >> 1) {                       /* becomes N, doubled or halved: the difference from what it is now */
                DuelStats st;
                int cur, delta;

                duel_field_stats(q, z, &st);
                cur = verb == HOST_VERB_ATK ? st.atk : st.def;
                delta = s[7] >> 1 == 1 ? amount - cur : s[7] >> 1 == 2 ? cur : -(cur / 2);
                down = delta < 0;
                points = delta < 0 ? -delta : delta;
            }
            points = points > 30000 ? 30000 : points;
            for (; points != 0; points -= points > HOST_BOOST_MAX ? HOST_BOOST_MAX : points) {
                duel_088C87D8(a, q, z, a->id, HOST_LASTS(s), (points > HOST_BOOST_MAX ? HOST_BOOST_MAX : points) | (down ? HOST_BOOST_DOWN : 0) |
                                                     (verb == HOST_VERB_DEF ? HOST_BOOST_DEF : 0));
            }
            break;
        case HOST_VERB_ATTACK_AGAIN:
            duel.players[q & 1].field[z].flags &= ~(3u << 22);
            break;
        case HOST_VERB_SWAP_STATS: {
            DuelStats st;
            int k;

            duel_field_stats(q, z, &st);
            for (k = 0; k < 2; k++) {              /* the difference is taken from one and given to the other */
                int delta = k == 0 ? st.def - st.atk : st.atk - st.def;

                down = delta < 0;
                points = delta < 0 ? -delta : delta;
                for (; points != 0; points -= points > HOST_BOOST_MAX ? HOST_BOOST_MAX : points) {
                    duel_088C87D8(a, q, z, a->id, HOST_LASTS(s), (points > HOST_BOOST_MAX ? HOST_BOOST_MAX : points) | (down ? HOST_BOOST_DOWN : 0) | (k ? HOST_BOOST_DEF : 0));
                }
            }
            break;
        }
        case HOST_VERB_GIVE:
            host_give(refs[i].uid, a->id, s[7] & 1 ? 0 : (int)duel.turn + s[HOST_STEP_TURNS]);
            break;
        case HOST_VERB_WAKE:
            host_wake(a, p, s, &refs[i]);
            break;
        case HOST_VERB_NAME: {
            int id = !s[13] ? host_name_wanted(s) : s[2] <= HOST_PICK_RANDOM ? (host_notes.n_before != 0 ? host_notes.before[0].name : 0)      /* this one chooses cards itself */
                                            : host_notes.n != 0 ? host_notes.chosen[0].name : 0;

            if (id != 0) {
                host_call(refs[i].uid, id, s[7] & 1 ? 0 : (int)duel.turn + s[HOST_STEP_TURNS]);
            }
            break;
        }
        case HOST_VERB_LEVEL:
            duel_088C87D8(a, q, z, a->id, HOST_LASTS(s), s[7] >> 1 ? HOST_CHANGE(HOST_CHANGE_LEVEL, s[10] ? host_a_level(host_step_amount(a, p, s, 1, 0)) : HOST_S16(s + 8))
                                                                     : HOST_CHANGE(HOST_CHANGE_LEVEL_ADD, HOST_S16(s + 8) + 128));
            break;
        case HOST_VERB_ATTRIBUTE:
        case HOST_VERB_RACE:
            n_value = s[61] != HOST_IS_DECLARED ? s[61] : host_declared_value(a->uid, verb == HOST_VERB_RACE ? HOST_DECLARE_RACE : HOST_DECLARE_ATTRIBUTE);
            if (n_value != 0) {
                duel_088C87D8(a, q, z, a->id, HOST_LASTS(s), HOST_CHANGE(verb == HOST_VERB_RACE ? HOST_CHANGE_RACE : HOST_CHANGE_ATTRIBUTE, n_value));
            }
            break;
        case HOST_VERB_DISABLE:
            duel_088C87D8(a, q, z, a->id, HOST_LASTS(s), HOST_CHANGE(HOST_CHANGE_DISABLED, 1));
            break;
        case HOST_VERB_COUNTER:
            n_value = host_step_amount(a, p, s, 1, 0);
            host_counters_put(q, z, s[12], s[13] ? -999 : n_value);
            break;
        case HOST_VERB_POSITION:
            duel_088C97F0(a, q, z, !duel.players[q & 1].field[z].faceup, 1);      /* turned face-up, its Flip effect happens */
            break;
        case HOST_VERB_FACE_DOWN:
            duel_088C9D24(a, q, z);
            break;
        case HOST_VERB_FACE_UP:
            duel_088C9344(a, q, z, 1);
            break;
        case HOST_VERB_CONTROL:
            if (s[7] & 1) {
                duel_088C87D8(a, q, z, a->id, 3, HOST_CHANGE(HOST_CHANGE_CONTROL, p));
            } else {
                duel_088C87D8(a, q, z, a->id, 1, 2 | p);
            }
            break;
        case HOST_VERB_SWAP:
            if (duel_act_immune(a, q, z) == 0) {
                duel_088C87A8(q, z, a->id, 3, HOST_CHANGE(HOST_CHANGE_CONTROL, a->player));
                duel_088C87A8(a->player, a->zone, a->id, 3, HOST_CHANGE(HOST_CHANGE_CONTROL, q));
                duel_088CA270(p, a->player | a->zone << 8, q | z << 8);
            }
            return;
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

/* A monster becomes an equipment of the monster whose effect this is, which gets the points of the action as long as it has it. */
/* A card that is not on the field comes face-up to zone z. */
static void host_show_in(const HostRef *r, unsigned int p, int z)
{
    duel_cmd(0x41, (r->uid & 0x3FF) << 6 | ((r->p & 1) | r->zone << 1), (p & 1) | z << 1, 1);
}

static void host_apply_equip(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r)
{
    int z = duel_pick_st_zone(p);
    int points = host_step_amount(a, p, s, 1, r); /* before it moves */

    HostRef on;

    on.p = a->player;
    on.zone = a->zone;
    if (s[12] && (host_notes.n_before == 0 || !host_find_uid(host_notes.before[0].uid, &on) || on.zone > 4 || on.uid == r->uid)) {
        return;
    }
    if (z < 0 || (r->zone <= 10 && duel_act_immune(a, r->p, r->zone) != 0)) {
        return;
    }
    if (r->zone <= 10) {
        duel_088CA184(r->p | r->zone << 8, p | z << 8);
    } else {
        host_show_in(r, p, z);
    }
    duel_088C8B70(p, p | z << 8, on.p | on.zone << 8);
    duel_088C87A8(p, z, a->id, 3, points < 0 ? 0 : points > HOST_BOOST_MAX ? HOST_BOOST_MAX : points);
}

/* The card itself, from wherever it is, goes to the monster. */
static void host_wear_it(DuelAct *a, unsigned int p, const HostRef *r)
{
    HostRef me;
    int z;

    if (!host_verb_can(a, p, HOST_VERB_WEAR, r) || !host_self_ref(a, &me)) {
        return;
    }
    z = me.zone;
    if (z <= 4 || z > 10) {
        z = duel_pick_st_zone(p);
        if (me.zone <= 4) {
            duel_088CA184(me.p | me.zone << 8, p | z << 8);
        } else {
            host_show_in(&me, p, z);
        }
    }
    duel_088C8B70(p, p | z << 8, r->p | r->zone << 8);
}

/* The monster goes to the Spell and Trap Zone. */
static void host_lay(unsigned int p, const HostRef *r)
{
    int z = duel_pick_st_zone(p);

    if (z >= 0) {
        if (r->zone <= 4) {
            duel_088CA184(r->p | r->zone << 8, p | z << 8);
        } else {
            host_show_in(r, p, z);
        }
    }
}

int host_stays_on(unsigned int p, int z, int uid)
{
    return z >= 5 && z <= 9 && (int)CARD_UID(duel.players[p & 1].field[z].card) == uid && host_card_slot(duel.players[p & 1].field[z].card.id) >= 0 && duel_slot_e1854(p, z) != 0xFFFF;
}

/* The Equip Spell goes to the monster. */
static void host_attach(DuelAct *a, const HostRef *r)
{
    if (a->zone >= 5 && a->zone <= 9 && CARD_UID(duel.players[a->player].field[a->zone].card) == a->uid) {
        duel_088C8B70(a->player, a->player | a->zone << 8, r->p | r->zone << 8);
        host_worn[a->uid & (HOST_UIDS - 1)] = r->uid;
    }
}

static void host_script_chose(int uid);

/* An action takes the card: the next ones can ask for it. */
static void host_note_chosen(const unsigned char *s, const HostRef *r)
{
    host_notes.count += s[2] <= HOST_PICK_RANDOM;
    if (s[2] <= HOST_PICK_RANDOM && host_notes.n < HOST_NOTES) {
        host_note(&host_notes.chosen[host_notes.n++], r, 1);
    }
}

/* The number of an action of card id, + 1; host_action is the other way round. */
static int host_action_number(int id, const unsigned char *s)
{
    int e, k;

    for (e = 0; e < host_card_effects(id); e++) {
        const unsigned char *g = host_card_program_at(id, e);

        for (k = 0; g != 0 && k < g[2]; k++) {
            if (HOST_STEP(g, k) == s) {
                return e * HOST_PROGRAM_STEPS + k + 1;
            }
        }
    }
    return 0;
}

static void host_reveal(const HostRef *r)
{
    duel_088C4508(r->p, host_ref_card(r)->id);
    if (r->zone == 0xB) {
        duel_088C77EC(r->p, r->uid);
    }
}

static void host_apply(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r)
{
    host_note_chosen(s, r);
    if (s[0] == HOST_VERB_SCRIPT) {
        host_script_chose(r->uid);
        return;
    }
    if (s[0] == HOST_VERB_REVEAL) {
        host_reveal(r);
        host_see(host_shown, r->uid);
        return;
    }
    if (s[0] == HOST_VERB_RETARGET) {
        if (host_verb_can(a, p, HOST_VERB_RETARGET, r)) {
            duel_cmd((duel_special.player[0] ? 0x8000 : 0) | 0x19, duel_special.zone[0], r->zone, r->p);
        }
        return;
    }
    if (s[0] == HOST_VERB_ATTACH) {
        if (r->zone <= 4) {
            host_attach(a, r);
        } else {
            unsigned char summon[HOST_PROGRAM_STEP];
            int i;

            for (i = 0; i < HOST_PROGRAM_STEP; i++) {
                summon[i] = s[i];
            }
            summon[0] = HOST_VERB_SUMMON;
            host_apply_pile(a, p, summon, r);
        }
        return;
    }
    if (s[0] == HOST_VERB_UNION) {
        int z = duel_pick_st_zone(p);

        if (z >= 0 && a->zone <= 4 && CARD_UID(duel.players[a->player].field[a->zone].card) == a->uid && host_verb_can(a, p, HOST_VERB_UNION, r)) {
            duel_088CA184(a->player | a->zone << 8, p | z << 8);
            duel_088C8B78(p, p | z << 8, r->p | r->zone << 8, 11);
        }
    } else if (s[0] == HOST_VERB_WEAR) {
        host_wear_it(a, p, r);
    } else if (s[0] == HOST_VERB_LAY) {
        host_lay(p, r);
    } else if (s[0] == HOST_VERB_COPY) {
        if (host_verb_can(a, p, HOST_VERB_COPY, r)) {
            host_copy(a->uid, r->zone <= 4 ? field_get_card(r->p, r->zone) : (int)host_ref_card(r)->id, s[7] & 1 ? 0 : (int)duel.turn + s[HOST_STEP_TURNS]);
        }
    } else if (s[0] == HOST_VERB_SUMMON && r->zone <= 10) {        /* a monster of the Spell and Trap Zone */
        host_apply_pile(a, p, s, r);
    } else if (s[0] == HOST_VERB_EQUIP) {
        host_apply_equip(a, p, s, r);
    } else if (r->zone <= 10) {
        host_apply_field(a, p, s, r, 1);
    } else {
        host_apply_pile(a, p, s, r);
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
        for (i = 0; i < (int)pl->n_hand; i++) {
            if (CARD_UID(pl->hand[i]) == a->uid) {
                r->zone = 0xB;
                r->i = i;
                return 1;
            }
        }
        if ((i = duel_grave_find_uid(r->p, a->uid)) >= 0) {
            r->zone = 0xE;
            r->i = i;
            return 1;
        }
        for (i = 0; a->zone == 0xF && i < (int)pl->n_f; i++) {     /* an effect of a banished card; one that has been banished since is gone */
            if (CARD_UID(pl->zone_f[i]) == a->uid) {
                r->zone = 0xF;
                r->i = i;
                return 1;
            }
        }
    }
    return 0;
}

/* b: the link before this one */
static void host_effect_negate(DuelAct *a, DuelAct *b, int keep)
{
    if (b == 0) {
        return;
    }
    b->b4_1 = b->b4_2 = 1;
    b->b4_3 = !keep && !card_is_monster(b->id);         /* the card goes to the Graveyard: a monster stays */
    duel_088CBAA4(b->player, b->zone, b->uid);
    if (!keep && !card_is_monster(b->id) && b->zone <= 10) {
        duel_088D15B4(a, b->player, b->zone);
    }
}

/* What is left of an activation, or of the resolution of one. */
static struct {
    int k;                             /* action */
    int end;                           /* the one after the last */
    int phase;                         /* of a card that is being chosen */
    int tossed;                        /* the coin or the die of the effect was thrown */
    int left;
    int did, doing;                    /* the action before this one, and this one, did something */
    int side;                          /* + 1: whose the first of "up to N" cards was */
    int worn;                          /* the Equip Spell that is activated has gone to its monster, or not */
    int zone;                          /* of the Token that was just Summoned, + 1 */
    unsigned int shuffle;              /* decks to shuffle, a bit each */
    int ordered;
    unsigned short order[10];
    int asked;                         /* the script has given its operations */
    int n_ops, op, op_card;
    int n_chosen[2];                   /* for a script: the targets, the picks */
    unsigned short chosen[2][HOST_SCRIPT_CARDS];
    unsigned char seen[64];
    int tokens;                        /* how many come in all */
    int declared;                      /* the first declaration of an effect takes the place of the earlier ones */
    int again;                         /* the next effect of the same activation begins */
} host_run;

static int host_run_step(void)
{
    return host_run.k + 1;
}

/* The cards the action that has just run took are linked to this card, if it says so. */
static void host_run_links(void)
{
    const unsigned char *s = host_notes.on && host_notes.g != 0 && host_run.k < host_notes.g[2] ? HOST_STEP(host_notes.g, host_run.k) : 0;
    HostRef r;
    int i;

    if (s == 0 || s[HOST_STEP_LINK] == 0 || !host_run.doing || !host_find_uid(host_notes.uid, &r) || r.zone > 10) {
        return;
    }
    if (s[2] == HOST_PICK_CULPRIT || s[2] == HOST_PICK_OTHER) {
        host_link_add(host_notes.uid, s[2] == HOST_PICK_OTHER ? host_notes.other.uid : host_notes.culprit.uid, s[HOST_STEP_LINK], 0);
        return;
    }
    for (i = 0; i < host_notes.n; i++) {
        if (host_find_uid(host_notes.chosen[i].uid, &r)) {
            host_link_add(host_notes.uid, r.uid, s[HOST_STEP_LINK], s[0] == HOST_VERB_BANISH && r.zone != 0xF);
        }
    }
}

static void host_run_next(void)
{
    host_batch_clear();
    host_run_links();
    host_run.k++;
    host_run.phase = host_run.left = host_run.side = host_run.zone = host_run.ordered = 0;
    host_run.did = host_run.doing;
    host_run.doing = 0;
    host_taken = 0;
    duel_bzero(host_run.seen, sizeof host_run.seen);
}

/* A card that went to the deck: where in it; one that came out of it: shuffle. */
static void host_placed(const unsigned char *s, const HostRef *r)
{
    if (s[0] == HOST_VERB_TO_DECK) {
        if (s[60] & (HOST_STEP_TOP | HOST_STEP_BOTTOM)) {
            duel_cmd((r->uid & 1 ? 0x8000 : 0) | 0x57, 0xD, r->uid, (s[60] & HOST_STEP_BOTTOM) != 0);     /* bit 0: the owner; that of duel.list is not kept */
        } else {
            host_run.shuffle |= 1 << r->p;
        }
    } else if (r->zone == 0xD && s[0] == HOST_VERB_REVEAL) {
        host_run.shuffle |= 1 << r->p;
    } else if (r->zone == 0xD) {
        host_taken++;
        if (s[62] == 0 && !host_is_shown(r->uid)) {                          /* the first cards of a deck are known, not searched */
            host_run.shuffle |= 1 << r->p;
        }
    }
}

static void host_script_chose(int uid)
{
    int k = host_run.k == 0 ? 0 : 1;

    if (host_run.n_chosen[k] < HOST_SCRIPT_CARDS) {
        host_run.chosen[k][host_run.n_chosen[k]++] = uid;
    }
}

/* After the cards are chosen: `resolve` answers once with everything it wants, and that is done one thing after the other. */
static int host_script_do(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g)
{
    static HostScriptOp ops[HOST_SCRIPT_OPS];
    static unsigned char s[HOST_PROGRAM_STEP];
    HostScriptOp *op;
    HostRef r;
    int i, side;

    if (!host_run.asked) {
        HostScriptCall call;
        HostWorld world;

        host_script_begin(&call, &world, a, p, g);
        call.n_targets = host_run.n_chosen[0];
        call.n_picks = host_run.n_chosen[1];
        for (i = 0; i < HOST_SCRIPT_CARDS; i++) {
            call.targets[i] = host_run.chosen[0][i];
            call.picks[i] = host_run.chosen[1][i];
        }
        host_run.n_ops = host_script_resolve(g, &call, ops);
        host_run.asked = 1;
        host_run.phase = 0;
    }
    if (host_run.op >= host_run.n_ops) {           /* also after a mistake: then nothing happens */
        return 0;
    }
    op = &ops[host_run.op];
    duel_bzero(s, sizeof s);
    s[0] = op->verb;
    s[8] = op->n;
    s[9] = op->n >> 8;
    s[16 + 10] = s[16 + 11] = s[16 + 14] = s[16 + 15] = 0xFF;
    switch (op->verb) {
    case HOST_VERB_GAIN_LP:
    case HOST_VERB_DAMAGE:
    case HOST_VERB_DRAW:
        for (side = 0; side < 2; side++) {
            unsigned int q = side == HOST_SIDE_SELF ? p : 1 - p;

            if (op->side != HOST_SIDE_BOTH && op->side != side) {
                continue;
            }
            if (op->verb == HOST_VERB_DAMAGE) {
                duel_088C4604(a, q, op->n);
            } else if (op->verb == HOST_VERB_GAIN_LP) {
                duel_088C5424(q, op->n);
            } else {
                duel_088C5510(q, op->n > 60 ? 60 : op->n, 1);
            }
        }
        break;
    case HOST_VERB_NEGATE:
        host_effect_negate(a, b, 0);
        break;
    case HOST_VERB_ALL_MONSTERS:
    case HOST_VERB_ALL_SPELLS:
        s[0] = HOST_VERB_DESTROY;
        s[1] = op->side;
        s[4] = op->verb == HOST_VERB_ALL_MONSTERS ? HOST_ZONE_MONSTER : HOST_ZONE_SPELL_TRAP;
        i = host_step_cards(a, p, s, 0);
        if (i != 0) {
            host_apply_field(a, p, s, host_offer, i);
        }
        break;
    default:
        if (host_run.op_card < op->cards) {        /* a card that has left since then stays where it is */
            if (host_find_uid(op->uid[host_run.op_card++], &r) && host_verb_can(a, p, op->verb, &r)) {
                host_apply(a, p, s, &r);
                host_placed(s, &r);
            }
            return 1;
        }
        break;
    }
    host_run.op++;
    host_run.op_card = 0;
    return 1;
}

static int host_look_stop(unsigned int p, int z)
{
    return 0;
}

/* Cards of the deck of q, from the top, that are not in `seen`, into host_offer. */
static int host_offer_top(unsigned int q, int count, const unsigned char *seen)
{
    int i;

    host_offered = 0;
    for (i = 0; i < count && i < duel.players[q & 1].n_d; i++) {
        HostRef r;

        r.p = q;
        r.zone = 0xD;
        r.i = i;
        r.uid = CARD_UID(duel.players[q & 1].zone_d[i]);
        if (!(seen[r.uid >> 3] >> (r.uid & 7) & 1)) {
            host_offer[host_offered++] = r;
        }
    }
    return host_offered;
}

/* The actions that have steps of their own. 0x7F: again. */
static HostRef host_block_me;
static int host_step_special(DuelAct *a, unsigned int p, const unsigned char *s)
{
    unsigned int q = s[1] == HOST_SIDE_OPPONENT ? 1 - p : p;
    int i, n;

    switch (s[0]) {
    case HOST_VERB_DECLARE:
        if (!host_run.declared) {
            host_run.declared = 1;
            host_undeclare(a->uid);
        }
        if (host_run.phase == 0) {
            if (duel_player_type[q] == 1) {
                duel_w_08919624 = host_computer_declares(q, s[12], host_declared_bits(a->uid, s[12]));
            } else {
                host_ask_declare(q, s[12], host_declared_bits(a->uid, s[12]), a->id);
            }
            host_run.phase = 1;
            return 0x7F;
        }
        n = duel_w_08919624;
        if (s[12] == HOST_DECLARE_ATTRIBUTE && duel_player_type[q] != 1) {      /* a bit for each */
            for (i = 0; i < 8 && !(n >> i & 1); i++) {
            }
            n = i;
        }
        host_declare(a->uid, s[12], n);
        host_tell_declared(1 - q, s[12], n);
        host_run.doing = 1;
        return 0;
    case HOST_VERB_EXCAVATE:
        if (host_run.phase == 0) {
            host_run.left = host_step_amount(a, p, s, 1, 0);
            host_run.phase = 1;
        }
        i = host_run.phase - 1;                    /* the next card */
        if (host_run.left > 0 && i < duel.players[q & 1].n_d && host_notes.n < HOST_NOTES) {
            HostRef r;

            r.p = q;
            r.zone = 0xD;
            r.i = i;
            r.uid = CARD_UID(duel.players[q & 1].zone_d[i]);
            n = !s[13] || host_filter(s + 16, &r, p, 1);
            host_see(host_shown, r.uid);
            if (n) {
                host_note_chosen(s, &r);
                host_run.left--;
            }
            if (n || i < 10) {                     /* a long row: the ones that matter */
                duel_088C4508(q, duel.players[q & 1].zone_d[i].id);
            }
            host_run.phase++;
            host_run.doing = 1;
            return 0x7F;
        }
        return 0;
    case HOST_VERB_NEGATE_ATTACK:
        if (host_attack_on() && duel_act_immune(a, duel_special.player[0], duel_special.zone[0]) == 0) {
            duel_cmd((duel_special.player[0] ? 0x8000 : 0) | 0x20, duel_special.zone[0], 0, 0);
            host_run.doing = 1;
        }
        return 0;
    case HOST_VERB_ATTACK_PLAYER:
        if (host_attack_on() && duel_special.unk8 == 0 && duel_act_immune(a, duel_special.player[0], duel_special.zone[0]) == 0) {
            host_fight.direct = duel_special.uid;
            duel_cmd((duel_special.player[0] ? 0x8000 : 0) | 0x1A, duel_special.zone[0], 1, 0);
            host_run.doing = 1;
        }
        return 0;
    case HOST_VERB_END_BATTLE:
        if (duel.phase == 3) {
            duel_cmd((a->player ? 0x8000 : 0) | 0x1C, 1, 0, 0);
            host_run.doing = 1;
        }
        return 0;
    case HOST_VERB_NEGATE_SUMMON:
        q = a->x.s_player;
        i = a->x.s_zone;
        if (i <= 4 && duel.players[q & 1].field[i].card.id != 0 && CARD_UID(duel.players[q & 1].field[i].card) == a->x.s_uid) {
            duel_088CBAA4(q, i, a->x.s_uid);
            duel_088D15B4(a, q, i);
            host_run.doing = 1;
        }
        return 0;
    case HOST_VERB_FORBID:
        for (i = 0; i < 2; i++) {
            if (s[1] != HOST_SIDE_BOTH && s[1] != i) {
                continue;
            }
            q = i == HOST_SIDE_SELF ? p : 1 - p;
            n = HOST_U16(s + 12);
            if (n >> HOST_FORBID_DRAW & 1) {
                duel_088C7DD4(q, 0, 1);
            }
            if (n >> HOST_FORBID_TURN & 1) {       /* the game's own: a turn without phases. It is asked at the start of his turn */
                duel_088C77D4(q, HOST_SKIPS_TURN, (q == duel.turn_player ? 2 : 1) << 4 | 1, 0);
            }
            n &= ~(1 << HOST_FORBID_DRAW | 1 << HOST_FORBID_TURN);
            if (n != 0) {    /* in this turn, or in the next one too */
                duel_088C77D4(q, a->id, (s[HOST_STEP_TURNS] ? s[HOST_STEP_TURNS] : s[7] & 1) << 4 | 1, 0x4000 | n);
            }
        }
        host_run.doing = 1;
        return 0;
    case HOST_VERB_BLOCK:
        for (i = 0; i < 2; i++) {
            if ((s[1] == HOST_SIDE_BOTH || s[1] == i) && host_self_ref(a, &host_block_me) && host_block_me.zone <= 10) {
                host_block(a, i == HOST_SIDE_SELF ? p : 1 - p, s, HOST_S16(s + 8));
                host_run.doing = 1;
            }
        }
        return 0;
    case HOST_VERB_DAMAGE_RULE:
    case HOST_VERB_MORE_SUMMONS:                   /* a note on the player until the end of the turn */
        for (i = 0; i < 2; i++) {
            if (s[1] == HOST_SIDE_BOTH || s[1] == i) {
                duel_088C77D4(i == HOST_SIDE_SELF ? p : 1 - p, a->id, 1, s[0] == HOST_VERB_MORE_SUMMONS ? HOST_NOTE_SUMMONS | (host_filter_set(s + 16) ? host_action_number(a->id, s) << 4 : 0) | HOST_S16(s + 8)
                                                                                                         : HOST_NOTE_DAMAGE | s[13] << 4 | s[12]);
            }
        }
        host_run.doing = 1;
        return 0;
    case HOST_VERB_WIN:                            /* as the game's cards that end the duel with a direct attack */
        duel.players[q & 1].unk20[2] = a->id;
        host_run.doing = 1;
        return 0;
    case HOST_VERB_LOOK_HAND:
        q = s[1] == HOST_SIDE_SELF ? p : 1 - p;
        if (host_run.phase == 0) {
            duel_088C7810(q, 1);
            if (duel_player_type[p] == 1) {
                duel_088C7B90(0x1E);
            } else {
                duel_08835978(host_look_stop);
            }
            host_run.phase = 1;
            return 0x7F;
        }
        duel_088C7810(q, 0);
        host_run.doing = 1;
        return 0;
    case HOST_VERB_LOOK_DECK:
    case HOST_VERB_ORDER:
        n = HOST_S16(s + 8);
        if (host_run.phase == 1) {
            host_offer_top(q, n, host_run.seen);
            i = host_chosen();
            if (s[0] == HOST_VERB_ORDER && i >= 0) {
                host_run.order[host_run.ordered++] = host_offer[i].uid;
                host_see(host_run.seen, host_offer[i].uid);
            }
            host_run.phase = s[0] == HOST_VERB_ORDER && i >= 0 && host_offer_top(q, n, host_run.seen) > 1 ? 0 : 2;
            return 0x7F;
        }
        if (host_run.phase == 0 && host_offer_top(q, n, host_run.seen) != 0) {
            duel_0884C588(p, 6, a->id, HOST_LIST_PICKS);
            host_run.phase = 1;
            return 0x7F;
        }
        for (i = host_run.ordered - 1; i >= 0; i--) {  /* the first that was chosen ends on top */
            duel_cmd((q ? 0x8000 : 0) | 0x57, 0xD, host_run.order[i], 0);
        }
        host_run.doing = 1;
        return 0;
    case HOST_VERB_TOKEN:
        q = s[63] ? 1 - p : p;
        if (host_run.phase == 0) {
            host_run.left = host_step_count(a, p, s);
            host_run.tokens = host_run.left;
            host_run.phase = 1;
            duel_088C7BA4();
            return 0x7F;
        }
        if (host_run.zone != 0) {                  /* the one that is there now looks and counts as the action says */
            i = host_run.zone - 1;
            host_run.zone = 0;
            if (!host_token_plain(s)) {                /* it has its own numbers */
                host_run.doing |= card_is_attribute9(duel.players[q & 1].field[i].card.id) != 0;
            } else if (duel.players[q & 1].field[i].card.id == HOST_TOKEN) {
                duel_088C87A8(q, i, a->id, 3, HOST_CHANGE(HOST_CHANGE_ATTRIBUTE, s[61]));
                duel_088C87A8(q, i, a->id, 3, HOST_CHANGE(HOST_CHANGE_RACE, s[12]));
                duel_088C87A8(q, i, a->id, 3, HOST_CHANGE(HOST_CHANGE_LEVEL, s[13]));
                if (HOST_S16(s + 8) != 0) {
                    duel_088C87A8(q, i, a->id, 3, HOST_S16(s + 8));
                }
                if (HOST_U16(s + 14) != 0) {
                    duel_088C87A8(q, i, a->id, 3, HOST_BOOST_DEF | HOST_U16(s + 14));
                }
                host_run.doing = 1;
            }
        }
        i = duel_first_free_zone(q);
        if (host_run.left-- > 0 && i >= 0 && host_token_of(s, 0) != 0 && duel_phase_ok2(p) != 0) {
            DuelCard c = { 0 };

            c.id = host_token_of(s, host_run.tokens - 1 - host_run.left);
            c.owner = q;
            host_run.zone = i + 1;
            duel_0882619C(q, &c, 1, s[60] & HOST_STEP_DEFENSE ? 1 : 0, 1);
            return 0x7F;
        }
        duel_088C7CF0();
        return 0;
    }
    return 0;
}

/* A verb takes cards from the zones of byte 4; one that was chosen before can be somewhere else by now. */
static int host_chosen_there(DuelAct *a, unsigned int p, const unsigned char *s, int i, HostRef *r)
{
    int uid = host_notes.chosen[i].uid;

    return !(host_run.seen[uid >> 3] >> (uid & 7) & 1) && host_find_uid(uid, r) &&
           (s[4] & host_zone_bit(r->zone)) &&
           host_verb_can(a, p, host_step_verb(s), r);
}

/* ---- a Fusion Summon with rules of its own: where the materials come from (byte 4), what becomes of them (byte 87: HOST_CONSUME_*), which
   monsters it can bring (the filter at 16). One without them, and alone in its effect, is the game's (duel_088A6F00). */
#define HOST_FUSE_MAX 8
static struct {
    int id, uid;                       /* the Fusion Monster */
    int need, n;
    unsigned short took[HOST_FUSE_MAX];
    unsigned int deck;                 /* a bit for each that came from the Deck */
    int without;                       /* HOST_WITHOUT_SPELL */
} host_fuse;
extern int duel_w_089149F0, duel_w_089149F4, duel_w_089149FC;
extern unsigned int duel_w_089149F8;
int duel_088A6300(int id);                                       /* how many materials */
void duel_088A63F8(void);                                        /* which ones, into duel_chain.ids and after */
int duel_088A6464(int id, int take);                             /* a card can be one of them; the same for a monster of the field */
int duel_088A65EC(unsigned int p, int z, int take);
int card_not_in_group_1a6f(int id);
int card_not_in_group_1a53(int id);
int duel_slot_immune(unsigned int p, int z, int opp);
int duel_count_active(int id);
void duel_088CB44C(unsigned int p, DuelCard *c, int a);
void duel_wfmt_d(unsigned short *dst, int fmt, int n);
void duel_088263A8(unsigned int p, DuelCard *c, int a, unsigned int b);
/* What the game keeps about the Fusion Summon that is asked for: unk698 to the fifth of ids. */
typedef struct HostFuseAsk { int asked[11]; } HostFuseAsk;
#define HOST_FUSE_ASKED (*(HostFuseAsk *)((char *)&duel_chain + 0x698))

static int host_fuse_plain(const unsigned char *g, const unsigned char *s)
{
    return g[2] == 1 && g[0] == HOST_WHEN_ACTIVATED && s[4] == (HOST_ZONE_HAND | HOST_ZONE_MONSTER) && s[87] == 0 && s[84] == 0 && s[13] == 0 && host_filter_any(s + 16) && host_filter_any(s + 36);
}

/* The monsters that the game brings only from the field and without a Spell (card_not_in_group_1a6f). Their materials are not in its table of
   recipes (duel_tbl_08912624) but in the code of that Summon (duel_0882D398): the same numbers. */
static const unsigned short host_fuse_field[9][4] = {
    { 0x15B1, 0x1580, 0x15B0, 0 }, { 0x15B4, 0x1580, 0x15B0, 0x15B3 }, { 0x15F9, 0x1580, 0x15B3, 0 }, { 0x15FA, 0x15B0, 0x15B3, 0 }, { 0x1953, 0x1947, 0x194B, 0 },
    { 0x1954, 0x1953, 0x15B4, 0 }, { 0x1A6D, 0x19FD, 0x1A74, 0 }, { 0x1A6E, 0x19FD, 0x1A70, 0 }, { 0x1A6F, 0x19FD, 0x1A75, 0 } };

/* The game's questions about materials are now about monster id. */
static int host_fuse_ask(int id)
{
    int i, k;

    if (card_get_attribute_icon(id) != 3 || duel_card_protected(id, -1) || (card_not_in_group_1a6f(id) == 0 && !host_fuse.without)) {
        return 0;
    }
    duel_w_089149E8 = id;
    duel_w_089149F0 = duel_088A6300(id);
    duel_w_089149F4 = 0;
    duel_w_089149F8 = 0;
    duel_w_089149FC = !card_not_in_group_1a53(id);
    duel_088A63F8();
    for (i = 0; i < 9; i++) {
        if (host_fuse_field[i][0] == id) {
            duel_w_089149F0 = host_fuse_field[i][3] ? 3 : 2;
            for (k = 0; k < 3; k++) {
                ((int *)&duel_chain)[0x6B0 / 4 + k] = host_fuse_field[i][k + 1];
            }
        }
    }
    host_fuse.n = 0;
    host_fuse.need = duel_w_089149F0;
    return host_fuse.need > 0 && host_fuse.need <= HOST_FUSE_MAX;
}

/* A card that is not on the field can be a material; in the Graveyard it can have another name. */
static int host_fuse_named(const HostRef *r, int take)
{
    int id = host_ref_card(r)->id, name = host_ref_name(r);

    return name == id || host_card_kind(duel_w_089149E8) != HOST_CARD_FUSION ? duel_088A6464(name, take)
        : host_fusion_material(name, card_get_type(id), card_get_kind(id), card_get_level(id), take, card_is_in_group_1872(id));
}

/* take: it is one of them from now on. */
static int host_fuse_fits(unsigned int p, const HostRef *r, int take)
{
    int id = host_ref_card(r)->id, i;

    for (i = 0; i < host_fuse.n; i++) {
        if (host_fuse.took[i] == r->uid) {
            return 0;
        }
    }
    if (!card_is_monster(id)) {
        return 0;
    }
    if (r->zone <= 4) {
        if (duel_field_protected(r->p, r->zone) || duel_slot_immune(r->p, r->zone, 0) || (r->p != (p & 1) && !duel.players[r->p].field[r->zone].faceup) || !duel_088A65EC(r->p, r->zone, 0)) {
            return 0;
        }
    } else if (duel_card_protected(id, r->uid) || (r->zone == 0xE && !duel_088DFE24(p, p)) || !host_fuse_named(r, 0)) {
        return 0;
    }
    /* with a full field the first one leaves a zone */
    if (host_fuse.n == 0 && duel_count_free_monster_zones(p) == 0 && (r->p != (p & 1) || r->zone > 4 || !duel_zone_usable(p, r->zone))) {
        return 0;
    }
    if (take) {
        if (r->zone <= 4) {
            duel_088A65EC(r->p, r->zone, 1);
        } else {
            host_fuse_named(r, 1);
        }
        host_fuse.took[host_fuse.n++] = r->uid;
    }
    return 1;
}

/* The cards that can be the next material, into host_offer. */
static int host_fuse_offer(DuelAct *a, unsigned int p, const unsigned char *s)
{
    static const unsigned char any[HOST_FILTER_BYTES] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0xFF, 0xFF };
    HostAsker old = host_ask(a->uid, a);
    int n = host_collect(a, p, HOST_SIDE_SELF, s[4], any, 1, host_offer), i, k = 0;

    if (s[13] & HOST_OF_BOTH_FIELDS) {
        n += host_collect(a, p, HOST_SIDE_OPPONENT, HOST_ZONE_MONSTER, any, 1, host_offer + n);
    }
    for (i = 0; i < n; i++) {
        if ((!(s[13] & HOST_WITH_ITSELF) || host_fuse.n != 0 || host_offer[i].uid == a->uid) && host_filter(s + 36, &host_offer[i], p, 1) && host_fuse_fits(p, &host_offer[i], 0)) {
            host_offer[k++] = host_offer[i];
        }
    }
    host_asker = old;
    return host_offered = k;
}

static int host_fuse_can(DuelAct *a, unsigned int p, const unsigned char *s, int id)
{
    if (!host_fuse_ask(id)) {
        return 0;
    }
    while (host_fuse.n < host_fuse.need) {
        if (host_fuse_offer(a, p, s) == 0 || !host_fuse_fits(p, &host_offer[0], 1)) {
            return 0;
        }
    }
    return 1;
}

/* The Fusion Monsters it can bring now, into host_offer. */
static int host_fuse_list(DuelAct *a, unsigned int p, const unsigned char *s)
{
    static HostRef found[60];
    HostAsker old = host_ask(a->uid, a);
    int n = 0, i, count = duel.players[p & 1].n_18;

    host_fuse.without = s[13] & HOST_WITHOUT_SPELL;
    for (i = 0; i < count && i < 60; i++) {
        found[n].p = p;
        found[n].zone = 0xC;
        found[n].i = i;
        found[n].uid = CARD_UID(duel.players[p & 1].zone_c[i]);
        n += host_filter(s + 16, &found[n], p, 1) && host_fuse_can(a, p, s, duel.players[p & 1].zone_c[i].id);
    }
    host_asker = old;
    for (i = 0; i < n; i++) {
        host_offer[i] = found[i];
    }
    return host_offered = n;
}

static int host_fuse_ready(DuelAct *a, unsigned int p, const unsigned char *s)
{
    HostFuseAsk before = HOST_FUSE_ASKED;       /* another Fusion Summon may be in the middle of its choices */
    HostPicks picks = host_fusion;
    int ok;

    if (duel_phase_ok2(p) == 0 || duel_count_active(0x197A)) {
        return 0;
    }
    ok = host_fuse_list(a, p, s) != 0;
    HOST_FUSE_ASKED = before;
    host_fusion = picks;
    return ok;
}

/* The questions again, with the materials chosen until now. */
static int host_fuse_again(unsigned int p)
{
    unsigned short took[HOST_FUSE_MAX];
    HostRef r;
    int n = host_fuse.n, i;

    for (i = 0; i < n; i++) {
        took[i] = host_fuse.took[i];
    }
    if (!host_fuse_ask(host_fuse.id)) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (!host_find_uid(took[i], &r) || !host_fuse_fits(p, &r, 1)) {
            return 0;
        }
    }
    return 1;
}

/* A material that is banished already. */
static void host_from_banished(DuelAct *a, unsigned int p, const HostRef *r, int how)
{
    unsigned char move[HOST_PROGRAM_STEP] = { 0 };

    if (how != HOST_CONSUME_BANISH) {
        move[0] = how == HOST_CONSUME_DECK ? HOST_VERB_TO_DECK : HOST_VERB_SEND;
        host_apply_pile(a, p, move, r);
    }
}

/* Material k goes away. */
static void host_fuse_consume(DuelAct *a, unsigned int p, int how, int k)
{
    unsigned char move[HOST_PROGRAM_STEP] = { 0 };
    HostRef r;
    DuelCard *c;

    if (!host_find_uid(host_fuse.took[k], &r)) {
        return;
    }
    host_use(r.uid, p, 0);
    c = host_ref_card(&r);
    if (r.zone == 0xD) {
        host_fuse.deck |= 1u << k;
    } else {                                       /* the game shows it */
        duel_cmd((r.p ? 0x8000 : 0) | 0x4C, r.zone, k, r.uid);
    }
    if (r.zone <= 10) {
        duel_act_apply(a, 1u << (r.zone + (r.p & 1) * 16), how == HOST_CONSUME_BANISH ? 0xF : how == HOST_CONSUME_DECK ? 0xD : 0xE, HOST_AS_MATERIAL);
    } else if (r.zone == 0xF) {
        host_from_banished(a, p, &r, how);
    } else if (how == HOST_CONSUME_DECK) {
        if (r.zone != 0xD) {
            host_way_consume(p, r.uid, how);
        }
    } else if (r.zone == 0xE) {        /* from there they are always banished */
        duel_088CB44C(p, c, HOST_AS_MATERIAL);
        host_banished(c, 0);
    } else if (r.zone == 0xB) {
        if (how == HOST_CONSUME_BANISH) {
            duel_088CACF0(p, c, HOST_AS_MATERIAL);
        } else {
            duel_088CAE24(p, c, HOST_AS_MATERIAL);
        }
    } else {
        move[0] = how == HOST_CONSUME_BANISH ? HOST_VERB_BANISH : HOST_VERB_SEND;
        host_apply_pile(a, p, move, &r);
    }
    if (r.zone == 0xD || how == HOST_CONSUME_DECK) {
        host_run.shuffle |= 1u << p;
    }
}

/* One step of it, 0 when it is over. */
static int host_fuse_do(DuelAct *a, unsigned int p, const unsigned char *s)
{
    unsigned short text[256];
    HostRef r;
    int i, how = s[87] != 0 ? s[87] : HOST_CONSUME_GRAVEYARD;

    host_fuse.without = s[13] & HOST_WITHOUT_SPELL;
    switch (host_run.phase) {
    case 0:
        if (!host_fuse_ready(a, p, s)) {
            return 0;
        }
        duel_0884ACD8(p, 0x5B);
        host_run.phase = 1;
        return 1;
    case 1:
        if (host_fuse_list(a, p, s) == 0) {
            return 0;
        }
        if (host_pick_open(p, a->id)) {
            host_run.phase = 2;
        }
        return 1;
    case 2:
        host_fuse_list(a, p, s);
        i = host_chosen();
        if (i == -2) {
            host_run.phase = 1;
            return 1;
        }
        if (i < 0) {
            return 0;
        }
        host_fuse.uid = host_offer[i].uid;
        host_fuse.id = host_ref_card(&host_offer[i])->id;
        if (!host_fuse_ask(host_fuse.id)) {
            return 0;
        }
        duel_wfmt_d(text, 0xC, host_fuse.need);
        duel_0884ACD8(p, (int)text);
        host_run.phase = 3;
        return 1;
    case 3:
        if (!host_fuse_again(p) || host_fuse_offer(a, p, s) == 0) {
            return 0;                              /* nothing has been given up yet */
        }
        if (host_pick_open(p, a->id)) {
            host_run.phase = 4;
        }
        return 1;
    case 4:
        if (!host_fuse_again(p)) {
            return 0;
        }
        host_fuse_offer(a, p, s);
        i = host_chosen();
        if (i == -2) {
            host_run.phase = 3;
            return 1;
        }
        if (i < 0 || !host_fuse_fits(p, &host_offer[i], 1)) {
            return 0;
        }
        host_run.phase = host_fuse.n < host_fuse.need ? 3 : 5;
        host_run.left = 0;
        return 1;
    case 5:
        host_fuse.deck = 0;
        for (i = 0; i < host_fuse.n; i++) {
            if (host_find_uid(host_fuse.took[i], &r) && r.zone != 0xD) {
                duel_cmd((r.p ? 0x8000 : 0) | 0x4B, r.zone, i, r.uid);
            }
        }
        host_run.phase = 6;
        return 1;
    case 6:
        if (host_run.left < host_fuse.n) {
            host_fuse_consume(a, p, how, host_run.left++);
            host_run.doing = 1;
            return 1;
        }
        if (host_fuse.deck != 0) {                 /* those of the Deck are where they go: the game marks them, as for its own such card */
            for (i = 0; i < host_fuse.n; i++) {
                if (host_fuse.deck >> i & 1) {
                    duel_cmd((p ? 0x8000 : 0) | 0x4C, 0x10, i, host_fuse.took[i]);
                }
            }
            host_fuse.deck = 0;
            return 1;
        }
        i = duel_c_find_uid(p, host_fuse.uid);
        if (i >= 0 && duel_count_free_monster_zones(p) != 0) {
            r.p = p;
            r.zone = 0xC;
            r.i = i;
            r.uid = host_fuse.uid;
            host_note_chosen(s, &r);               /* the next actions can be about it */
            duel_cmd((p ? 0x8000 : 0) | 0x4D, host_fuse.id, host_fuse.uid, host_fuse.need);
            duel_088263A8(p, &duel.players[p & 1].zone_c[i], 1, a->id << 16 | 1);
        }
        host_run.phase = 7;
        return 1;
    }
    return 0;
}

#include "host_rites.h"

#include "host_names.h"
#include "host_gemini.h"
#include "host_zones.h"
#include "host_copies.h"
#include "host_given.h"

/* ---- what an effect leaves for later: an action with its cards, done in a phase without a chain */
#define HOST_LATER_MAX 24
static struct HostLater {
    int turn;                          /* 0: free */
    unsigned int p;
    int id, uid;                       /* the card whose effect it is */
    int n, at;
    unsigned short uids[HOST_NOTES];
    unsigned char s[HOST_PROGRAM_STEP];
} host_later[HOST_LATER_MAX];

static void host_later_add(DuelAct *a, unsigned int p, const unsigned char *g, const unsigned char *s)
{
    struct HostLater *l;
    HostRef r;
    int i, points;

    for (i = 0; i < HOST_LATER_MAX && host_later[i].turn != 0 && host_later[i].turn <= (int)duel.turn && host_later[i].turn + 4 > (int)duel.turn; i++) {
    }
    if (i == HOST_LATER_MAX) {
        return;
    }
    l = &host_later[i];
    duel_bzero(l, sizeof *l);
    l->turn = duel.turn;
    l->p = p;
    l->id = a->id;
    l->uid = a->uid;
    for (i = 0; i < HOST_PROGRAM_STEP; i++) {
        l->s[i] = s[i];
    }
    points = host_step_amount(a, p, s, 1, 0);      /* counted now */
    l->s[5] = l->s[6] = l->s[10] = l->s[11] = 0;
    l->s[8] = points & 0xFF;
    l->s[9] = points >> 8 & 0xFF;
    if (s[2] == HOST_PICK_SELF) {
        l->uids[l->n++] = a->uid;
    } else if (s[2] == HOST_PICK_CULPRIT || s[2] == HOST_PICK_OTHER) {
        if (host_about(a, g[0], s[2] == HOST_PICK_OTHER, &r)) {
            l->uids[l->n++] = r.uid;
        }
    } else if (s[2] == HOST_PICK_CHOSEN) {
        for (i = 0; i < host_notes.n; i++) {
            l->uids[l->n++] = host_notes.chosen[i].uid;
        }
    }
}

int host_later_step(int standby)
{
    DuelAct a = { 0 };
    HostRef r;
    int i, k, points;

    for (i = 0; i < HOST_LATER_MAX; i++) {
        struct HostLater *l = &host_later[i];

        if (l->turn == 0) {
            continue;
        }
        if (l->turn > (int)duel.turn || l->turn + 4 <= (int)duel.turn) {     /* of another duel */
            l->turn = 0;
            continue;
        }
        if ((l->s[88] == HOST_LATER_STANDBY) != standby || (standby && (l->p != (unsigned int)duel.turn_player || l->turn == (int)duel.turn))) {
            continue;
        }
        a.id = l->id;
        a.uid = l->uid;
        a.player = l->p;
        a.b3_4 = 1;
        a.zone = host_find_uid(l->uid, &r) ? r.zone : 0xE;
        host_acts(&a, 0);
        if (l->s[2] != HOST_PICK_SELF && l->s[2] != HOST_PICK_CULPRIT && l->s[2] != HOST_PICK_CHOSEN) {
            points = HOST_S16(l->s + 8);
            l->turn = 0;
            for (k = 0; k < 2 && points > 0; k++) {
                unsigned int q = k == HOST_SIDE_SELF ? l->p : 1 - l->p;

                if (l->s[1] != HOST_SIDE_BOTH && l->s[1] != k) {
                    continue;
                }
                if (l->s[0] == HOST_VERB_DAMAGE) {
                    duel_088C4604(&a, q, points);
                } else if (l->s[0] == HOST_VERB_GAIN_LP) {
                    duel_088C5424(q, points);
                } else if (l->s[0] == HOST_VERB_DRAW) {
                    duel_088C5510(q, points, 1);
                }
            }
            return 1;
        }
        while (l->at < l->n) {
            if (host_find_uid(l->uids[l->at++], &r) && (l->s[4] & host_zone_bit(r.zone)) && host_verb_can(&a, l->p, host_step_verb(l->s), &r) &&
                (l->s[0] != HOST_VERB_SUMMON || duel_count_free_monster_zones(l->s[63] ? 1 - l->p : l->p) != 0)) {
                host_apply(&a, l->p, l->s, &r);
                if (l->s[0] == HOST_VERB_TO_DECK) {
                    host_placed(l->s, &r);
                    duel_088C78E0(r.p);
                }
                return 1;
            }
        }
        l->turn = 0;
    }
    return 0;
}

/* The game's steps: 0x80 first, 0x7F while there is more to do. */
/* The cards of this action can be chosen in one list: none depends on which others are chosen, and there is room for all. */
static int host_together(unsigned int p, const unsigned char *s)
{
    if ((s[16 + 7] & HOST_NAMES_DIFFER) || HOST_RANK(s + 16) || s[0] == HOST_VERB_PLACE || s[0] == HOST_VERB_EQUIP) {
        return 0;
    }
    return s[0] != HOST_VERB_SUMMON || (int)duel_count_free_monster_zones(s[63] ? 1 - p : p) >= host_run.left;
}

static int host_more_next(DuelAct *a);
static int host_effect_do(DuelAct *a, int b)
{
    int nth;
    const unsigned char *g = host_program_n(a, &nth);
    const unsigned char *s;
    unsigned int p = host_effect_owner(a);
    unsigned int chooser;
    unsigned int q;
    HostRef r;
    int i, n, z, verb;

    if (g == 0) {
        return 0;
    }
    if (duel_step == 0x80 || host_run.again) {
        duel_bzero(&host_run, sizeof host_run);
        duel_bzero(host_shown, sizeof host_shown);
        host_batch_clear();
        host_taken = 0;
        host_run.k = host_first_step(a, g) < 0 ? 0 : host_first_step(a, g);
        host_run.end = g[61] ? host_run.k + 1 : g[2];
        host_run.did = 1;
        duel_bzero(&host_notes, sizeof host_notes);
        host_notes.on = 1;
        host_notes.g = g;
        host_notes.p = p;
        host_notes.uid = a->uid;
        if (host_self_ref(a, &r)) {
            host_note(&host_notes.self, &r, 1);
        }
        if (host_culprit(a, g[0], &r)) {
            host_note(&host_notes.culprit, &r, 1);
        }
        if (host_about(a, g[0], 1, &r)) {
            host_note(&host_notes.other, &r, 1);
        }
    }
    if (HOST_STEP(g, 0)[0] == HOST_VERB_ATTACH && host_run.k == 1 && !host_run.worn) {
        host_run.worn = 1;
        if (HOST_STEP(g, 0)[4] != HOST_ZONE_MONSTER && host_notes.n != 0 && host_find_uid(host_notes.chosen[0].uid, &r) && r.zone <= 4) {
            host_attach(a, &r);                    /* the one it has just Summoned */
        } else if (duel_slot_e1854(a->player, a->zone) == 0xFFFF) {
            a->b4_3 = 1;                           /* to the Graveyard, without the other actions */
            host_run.k = host_run.end;
        }
        return 0x7F;
    }
    if (host_run.k >= host_run.end && HOST_STEP(g, 0)[0] == HOST_VERB_SCRIPT && host_script_do(a, (DuelAct *)b, p, g)) {
        return 0x7F;
    }
    if (host_run.k >= host_run.end) {
        for (i = 0; i < 2; i++) {
            if (host_run.shuffle >> i & 1) {
                duel_088C78E0(i);
            }
        }
        if (host_run.declared && (!host_self_ref(a, &r) || r.zone > 10)) {
            host_undeclare(a->uid);
        }
        duel_bzero(host_shown, sizeof host_shown);
        if (host_more_next(a)) {                   /* the next effect that was chosen with it */
            host_run.again = 1;
            return 0x7F;
        }
        host_effect_next(a, nth);
        return 0;
    }
    /* a coin or a die decides whether anything happens; the game shows the throw */
    if (g[12] != 0 && !host_run.tossed) {
        host_run.tossed = 1;
        if (g[12] == 1) {
            int coins = g[HOST_LUCK_EACH] ? g[HOST_LUCK_EACH] : 1;

            for (i = n = 0; i < coins; i++) {
                n |= duel_rand(2) << i;
            }
            duel_cmd((p ? 0x8000 : 0) | 0x5C, a->id, coins | 1 << 8, n);
            n = (n & 1) + (n >> 1 & 1) + (n >> 2 & 1);
            host_notes.die = n;
        } else {
            n = duel_rand(6) + 1;
            host_notes.die = n;
            duel_cmd((p ? 0x8000 : 0) | 0x5D, a->id, n, 0);
        }
        {
            HostRef thrower;

            if (a->uid > 0 && a->uid < HOST_UIDS && host_find_uid(a->uid, &thrower) && thrower.zone <= 10) {
                host_thrown[a->uid] = n + 1;
            }
        }
        if (g[HOST_LUCK_EACH] == 0 && (g[12] == 1 ? n == 0 : n < g[13])) {
            host_run.k = host_run.end;         /* nothing left to do */
        }
        return 0x7F;
    }
    s = HOST_STEP(g, host_run.k);
    verb = s[0];
    if (HOST_STEP_RESULTS(s) && !(HOST_STEP_RESULTS(s) >> host_notes.die & 1)) {        /* not with this result; what the action before did still counts */
        n = host_run.did;
        host_run_next();
        host_run.did = n;
        return 0x7F;
    }
    if ((s[60] & HOST_STEP_IF_DID) && !host_run.did && host_run.phase == 0) {
        host_run_next();
        return 0x7F;
    }
    if (s[84] != 0 && host_run.phase == 0 && host_run.left == 0 && !host_run.doing && !host_step_wanted(host_run.k)) {
        host_run_next();
        return 0x7F;
    }
    chooser = s[60] & HOST_STEP_THEY_CHOOSE ? 1 - p : p;
    if (s[2] <= HOST_PICK_RANDOM && s[4] != 0 && host_notes.step != host_run.k + 1) {
        host_notes.step = host_run.k + 1;
        for (host_notes.n_before = 0; host_notes.n_before < host_notes.n; host_notes.n_before++) {
            host_notes.before[host_notes.n_before] = host_notes.chosen[host_notes.n_before];
        }
        host_notes.n = host_notes.count = 0;
    }
    if (s[2] == HOST_PICK_USED && host_notes.step != host_run.k + 1) {     /* from here on they are cards that were chosen */
        int uids[HOST_NOTES];

        host_notes.step = host_run.k + 1;
        n = host_used_uids(a->uid, uids);
        for (i = host_notes.n = host_notes.count = 0; i < n; i++) {
            if (host_find_uid(uids[i], &r) && (s[4] & host_zone_bit(r.zone))) {
                host_note(&host_notes.chosen[host_notes.n++], &r, 1);
                host_notes.count++;
            }
        }
    }
    if (verb == HOST_VERB_SCRIPT && s[2] == HOST_PICK_CHOOSE && s[3] == 0) {
        verb = 0;
    }
    if (verb == HOST_VERB_UNION && a->zone > 4) {
        if (host_step_ready(a, (DuelAct *)b, p, g, host_run.k) && CARD_UID(duel.players[a->player].field[a->zone].card) == a->uid) {
            duel_0882619C(p, &duel.players[a->player].field[a->zone].card, 1, 0, 0);
            host_run.doing = 1;
        }
        host_run_next();
        return 0x7F;
    }
    if (s[88] != HOST_LATER_NOT) {
        host_later_add(a, p, g, s);
        host_run.doing = 1;
        host_run_next();
        return 0x7F;
    }
    switch (verb) {
    case 0:                                        /* a script that chooses no cards here */
    case HOST_VERB_NOTHING: case HOST_VERB_THROW:
        break;
    case HOST_VERB_AGAIN:
        if (a->zone >= 5 && a->zone <= 9 && (int)CARD_UID(duel.players[a->player].field[a->zone].card) == a->uid && duel.players[a->player].field[a->zone].faceup) {
            duel_cmd(0x41, (a->uid & 0x3FF) << 6 | (a->player | a->zone << 1), a->player | a->zone << 1, 0);
            host_run.doing = 1;
        }
        break;
    case HOST_VERB_BECOMES:
        if (host_step_ready(a, (DuelAct *)b, p, g, host_run.k) && (int)CARD_UID(duel.players[a->player].field[a->zone].card) == a->uid) {
            duel_0882619C(p, &duel.players[a->player].field[a->zone].card, 1, s[60] & HOST_STEP_DEFENSE ? 1 : 0, (unsigned int)a->id << 16 | 1);
            host_run.doing = 1;
        }
        break;
    case HOST_VERB_PAY:
        if (duel.players[p & 1].lp > HOST_S16(s + 8)) {
            duel_088C4564(p, HOST_S16(s + 8));
            host_run.doing = 1;
        }
        break;
    case HOST_VERB_FUSION:
        if (host_fuse_plain(g, s)) {
            return duel_088A6F00(a, b);
        }
        if (host_fuse_do(a, p, s) != 0) {
            return 0x7F;
        }
        break;
    case HOST_VERB_RITUAL:
        if (host_run.phase == 0 && host_rite_plain(p, s)) {
            return duel_088B2460(a);
        }
        if (host_rite_do(a, p, s) != 0) {
            return 0x7F;
        }
        break;
    case HOST_VERB_NEGATE:
        host_effect_negate(a, (DuelAct *)b, s[60] & HOST_STEP_KEEP);
        host_run.doing = 1;
        break;
    case HOST_VERB_NEGATE_ATTACK: case HOST_VERB_END_BATTLE: case HOST_VERB_NEGATE_SUMMON: case HOST_VERB_FORBID: case HOST_VERB_LOOK_HAND: case HOST_VERB_DECLARE: case HOST_VERB_EXCAVATE:
    case HOST_VERB_LOOK_DECK: case HOST_VERB_ORDER: case HOST_VERB_TOKEN: case HOST_VERB_DAMAGE_RULE: case HOST_VERB_BLOCK: case HOST_VERB_MORE_SUMMONS:
    case HOST_VERB_WIN: case HOST_VERB_ATTACK_PLAYER:
        if (host_step_special(a, p, s) != 0) {
            return 0x7F;
        }
        break;
    case HOST_VERB_LIFE:
        z = s[7] >> 1 == 1 ? host_step_amount(a, p, s, 1, 0) : 0;
        for (i = 0; i < 2; i++) {
            q = i == HOST_SIDE_SELF ? p : 1 - p;
            n = duel.players[q & 1].lp;
            n = s[7] >> 1 == 1 ? z : s[7] >> 1 == 2 ? n * 2 : (n + 1) >> 1;
            if ((s[1] == HOST_SIDE_BOTH || s[1] == i) && n > 0 && n != duel.players[q & 1].lp) {
                duel_088C452C(q, n);
                host_run.doing = 1;
            }
        }
        break;
    case HOST_VERB_DAMAGE:
    case HOST_VERB_GAIN_LP:
    case HOST_VERB_DRAW:
    case HOST_VERB_MILL:
        n = host_step_amount(a, p, s, 1, 0);          /* counted now: the field may have changed since the activation */
        for (i = 0; i < 2 && n > 0; i++) {
            if (s[1] != HOST_SIDE_BOTH && s[1] != i) {
                continue;
            }
            q = i == HOST_SIDE_SELF ? p : 1 - p;
            if (s[7] >> 1 && verb == HOST_VERB_DRAW) {     /* until the hand has so many cards */
                z = HOST_S16(s + 8) - (int)duel.players[q & 1].n_hand;
                if (z > 0) {
                    duel_088C5510(q, z, 1);
                    host_run.doing = 1;
                }
                continue;
            }
            if (verb == HOST_VERB_DAMAGE) {
                duel_088C4604(a, q, n);
            } else if (verb == HOST_VERB_GAIN_LP) {
                duel_088C5424(q, n);
            } else if (verb == HOST_VERB_DRAW) {
                duel_088C5510(q, n, 1);
            } else {
                duel_088C625C(q, n, q != p);
            }
            host_run.doing = 1;
        }
        break;
    default:
        if (s[2] == HOST_PICK_SELF) {
            if (host_self_ref(a, &r)) {
                host_apply(a, p, s, &r);
                host_run.doing = 1;
            }
            break;
        }
        if (s[2] == HOST_PICK_CHOSEN || s[2] == HOST_PICK_USED) {
            HostRef refs[HOST_NOTES];

            for (i = n = 0; i < host_notes.n; i++) {           /* those of the field together, the others one by one */
                if (host_chosen_there(a, p, s, i, &r) && r.zone <= 10 && !HOST_ONE_BY_ONE(verb)) {
                    refs[n++] = r;
                }
            }
            if (n != 0) {
                host_apply_field(a, p, s, refs, n);
                for (i = 0; i < n; i++) {
                    host_see(host_run.seen, refs[i].uid);
                    host_placed(s, &refs[i]);
                }
                host_run.doing = 1;
                return 0x7F;
            }
            for (i = 0; i < host_notes.n && !host_chosen_there(a, p, s, i, &r); i++) {
            }
            if (i < host_notes.n) {
                host_see(host_run.seen, r.uid);
                host_apply(a, p, s, &r);
                host_placed(s, &r);
                host_run.doing = 1;
                return 0x7F;
            }
            break;
        }
        if (s[2] == HOST_PICK_CULPRIT || s[2] == HOST_PICK_EQUIPPED || s[2] == HOST_PICK_OTHER) {
            if ((s[2] == HOST_PICK_EQUIPPED ? host_wearer(a->uid, &r) : s[2] == HOST_PICK_CULPRIT ? host_culprit(a, g[0], &r) : host_notes.other.uid > 1 && host_find_uid(host_notes.other.uid, &r)) && host_culprit_can(a, p, s, &r)) {
                if (verb == HOST_VERB_DESTROY && r.zone <= 10) {
                    duel_088D14B8(a, r.p, r.zone);
                } else {
                    host_apply(a, p, s, &r);
                }
                host_run.doing = 1;
            }
            break;
        }
        if (host_run.k == host_first_step(a, g) && host_step_aims(s)) {      /* one by one: their places move */
            for (i = 0; i < a->n_targets && i < 5; i++) {
                if (!(host_run.seen[duel_act_target2(a, i) >> 3] >> (duel_act_target2(a, i) & 7) & 1)) {
                    host_see(host_run.seen, duel_act_target2(a, i));
                    if (host_aimed(a, i, &r) && host_verb_fits(a, p, host_step_verb(s), &r)) {
                        host_apply(a, p, s, &r);
                        host_placed(s, &r);
                        host_run.doing = 1;
                        return 0x7F;
                    }
                }
            }
            break;
        }
        if (host_run.k == host_first_step(a, g) && host_step_targeted(s)) {
            HostRef refs[5];
            unsigned int at;

            for (i = n = 0; i < a->n_targets && i < 5; i++) {
                if (duel_088A9008(a, i, &at) != 0 && duel_0884E440(a, at & 0xFF, at >> 8 & 0xFF) != 0) {
                    refs[n].p = at & 0xFF;
                    refs[n].zone = at >> 8 & 0xFF;
                    refs[n].i = 0;
                    refs[n].uid = CARD_UID(duel.players[at & 1].field[refs[n].zone].card);
                    n++;
                }
            }
            if (n > 1 && !HOST_ONE_BY_ONE(verb) && verb != HOST_VERB_SWAP && verb != HOST_VERB_SCRIPT) {      /* together */
                for (i = 0; i < n; i++) {
                    host_note_chosen(s, &refs[i]);
                }
                host_apply_field(a, p, s, refs, n);
            } else {
                for (i = 0; i < n; i++) {
                    host_apply(a, p, s, &refs[i]);
                }
            }
            for (i = 0; i < n; i++) {
                host_placed(s, &refs[i]);
                host_run.doing = 1;
            }
            break;
        }
        if (host_run.phase == 6 && duel_w_08919624 == 0) {     /* of "up to N" no other one */
            break;
        }
        n = host_step_cards(a, p, s, host_run.seen);
        if (s[89] && host_run.side != 0 && duel_player_type[chooser] == 1) {       /* the computer stays on one side */
            int k = 0;

            for (i = 0; i < n; i++) {
                if (host_offer[i].p == host_run.side - 1) {
                    host_offer[k++] = host_offer[i];
                }
            }
            n = host_offered = k;
        }
        if (host_run.phase == 5 && host_batch_over()) {        /* "up to N" were chosen together */
            break;
        }
        if (host_run.phase == 5 && host_batch_waits()) {
            host_run.phase = 1;
        }
        if (host_run.phase == 5 && n != 0 && host_votes(chooser)) {            /* "up to N": as many as are good for it */
            hc_for = s;
            hc_act = a;
            i = hc_pick(chooser);
            hc_for = 0;
            if (hc_on_card(a, chooser, s, &host_offer[i]) <= 0) {
                break;
            }
        }
        if (host_run.phase == 5 && n != 0 && duel_player_type[chooser] != 1) {
            host_pick_more();
            host_run.phase = 6;
            return 0x7F;
        }
        if (host_run.phase == 1) {                             /* the choice opens */
            if (!host_batch_waits()) {
                host_batch.want = host_together(p, s) ? host_run.left : 0;
                host_batch.up_to = s[89];
            }
            hc_for = s;
            hc_act = a;
            if (host_pick_open(chooser, a->id)) {
                host_run.phase = 2;
            }
            hc_for = 0;
            return 0x7F;
        }
        if (s[2] == HOST_PICK_ALL) {
            int field = 0;

            while (field < n && host_offer[field].zone > 10) {
                field++;
            }
            if (field < n && !HOST_ONE_BY_ONE(verb)) {        /* those of the field together */
                for (i = 0; i < n; i++) {
                    if (host_offer[i].zone <= 10) {
                        host_note_chosen(s, &host_offer[i]);
                        host_see(host_run.seen, host_offer[i].uid);
                    }
                }
                host_apply_field(a, p, s, host_offer, n);
                for (i = 0; i < n; i++) {
                    if (host_offer[i].zone <= 10) {
                        host_placed(s, &host_offer[i]);
                    }
                }
                host_run.doing = 1;
                return 0x7F;
            }
            i = 0;                                             /* the others one by one: their places move */
        } else {
            if (host_run.phase == 0) {
                host_run.left = host_step_count(a, p, s);
                n = host_run.left <= 0 ? 0 : n;
            }
            if (s[2] == HOST_PICK_CHOOSE) {
                if (host_run.phase != 2) {
                    if (n != 0) {
                        if (!host_batch_waits()) {
                            duel_0884ACD8(chooser, 0x5E);
                        }
                        host_run.phase = 1;
                        return 0x7F;
                    }
                }
                i = host_run.phase == 2 ? host_chosen() : -1;
                if (i == -2) {
                    host_run.phase = 1;
                    return 0x7F;
                }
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
        host_run.side = host_run.side != 0 ? host_run.side : r.p + 1;
        host_see(host_run.seen, r.uid);
        host_apply(a, p, s, &r);
        host_placed(s, &r);
        host_run.doing = 1;
        if (s[2] == HOST_PICK_ALL) {
            return 0x7F;
        }
        if (--host_run.left > 0) {
            if (host_run.phase == 2) {
                host_run.phase = s[89] ? 5 : 4;                /* choose the next one, or ask first whether to */
            }
            return 0x7F;
        }
        break;
    }
    host_run_next();
    return 0x7F;
}

static int host_effect_resolve(DuelAct *a, int b)
{
    int more;

    host_notes.on = 1;
    more = host_effect_do(a, b);
    host_notes.on = 0;
    return more;
}

/* The activation: which effect and which action when there is a choice, the target, then the cost; target and cost are used up even by an
   effect that is negated. */
enum { HOST_PAY_CHOOSE, HOST_PAY_ASKED, HOST_PAY_COST, HOST_PAY_TARGET };
static struct {
    int stage;
    int uid;
    unsigned char menu[HOST_MENU_MAX]; /* the choices in the menu, + 1 */
    int phase;
    int paid;
    int noted;                         /* the limit is written down */
    int way, at;                       /* the first cost + 1 of the way to pay that was chosen; how many of its costs are done */
    int gone;                          /* the card has paid with itself */
    int more, waited;                  /* effects of the group that are chosen and paid for; the commands of the last one are carried out */
    unsigned char seen[64];
} host_pay;

/* How many cards action s takes: byte 3, or for each of those it counts. */
static int host_step_count(DuelAct *a, unsigned int p, const unsigned char *s)
{
    int n;

    if (!s[HOST_STEP_NUMBER]) {
        return s[3];
    }
    switch (s[6]) {
    case HOST_PER_PAID:
        n = host_paid_of(a->uid) != 0 && host_notes.on ? host_paid_of(a->uid)->n : host_pay.uid == a->uid && host_paid_of(a->uid) != 0 && host_paid_of(a->uid)->n ? host_paid_of(a->uid)->n : 1;
        break;
    case HOST_PER_CHOSEN:
        n = host_notes.on ? host_notes.step == host_run.k + 1 ? host_notes.n_before : host_notes.count : 1;
        break;
    case HOST_PER_DIE:
        n = host_notes.on ? host_notes.die : 1;
        break;
    case HOST_PER_USED:
        n = host_used_sum(a, p, s + 36, 0);
        break;
    default:
        n = host_collect(a, p, s[5], s[6], s + 36, 1, 0);
    }
    n *= s[3];
    return n > 60 ? 60 : n;
}

/* The cards that are noted now were taken by the action that runs. */
static int host_step_taking(void)
{
    return host_notes.on && host_notes.step == host_run.k + 1;
}

/* Choice i, of the effects for this moment or of the actions of effect g: its text; 0 when it cannot be done. */
static int host_choice_ready(DuelAct *a, DuelAct *b, const unsigned char *g, int i, unsigned short **text)       /* 0 or 1 */
{
    if (g == 0) {
        g = host_card_program_nth(a->id, host_act_moment(a), i);
        *text = g != 0 ? host_program_text(g + 56) : 0;
        return g != 0 && host_effect_ready(a, b, g, i) != 0;
    }
    *text = i < g[2] ? host_program_text(HOST_STEP(g, i) + 56) : 0;
    return i < g[2] && host_step_ready(a, b, host_effect_owner(a), g, i) != 0;
}

/* The player says which one in one menu. 1 when a->w[5] has it. */
static int host_choose(DuelAct *a, DuelAct *b, const unsigned char *g)
{
    unsigned short *text, *texts[HOST_MENU_MAX];
    unsigned int on = 0;
    int i, n = 0, left = 0, last = -1;
    int shift = g == 0 ? 8 : 0;
    int they = g != 0 && g[61] == HOST_THEY_CHOOSE;
    const unsigned char *of = 0;
    unsigned int who = they ? 1 - host_effect_owner(a) : host_effect_owner(a);

    if (host_pay.stage == HOST_PAY_ASKED) {
        host_pay.stage = HOST_PAY_CHOOSE;
        a->w[5] |= host_pay.menu[duel_w_08919624 & (HOST_MENU_MAX - 1)] << shift;
        return 1;
    }
    if (g == 0 && a->b3_4 != 0 && !host_by_hand(a)) {      /* a trigger: which of its group */
        of = host_program_of(a);
    }
    for (i = 0; i < (g == 0 ? HOST_EFFECTS : g[2]); i++) {
        int ready;

        if (of != 0 && !host_group_with(of, host_card_program_nth(a->id, host_act_moment(a), i))) {
            continue;
        }
        ready = host_choice_ready(a, b, g, i, &text);

        if (ready) {
            left++;
            last = last < 0 ? i : last;
        }
        if (text != 0 && n < HOST_MENU_MAX) {
            texts[n] = text;
            on |= ready << n;
            host_pay.menu[n++] = i + 1;
        }
    }
    if (they && left > 1 && host_votes(who)) {     /* the worst for the other player */
        hc_effect(a, b, g, &last);
        left = 1;
    } else if (they && left > 1 && duel_player_type[who] == 1) {      /* the computer takes any */
        for (i = duel_rand(left), last = -1; i >= 0; i--) {
            do {
                last++;
            } while (!host_choice_ready(a, b, g, last, &text));
        }
        left = 1;
    }
    if (left > 1 && !they && (i = hc_chosen(a, b, g != 0)) >= 0) {
        last = i;
    }
    if (left <= 1 || duel_player_type[who] == 1 || on == 0) {
        a->w[5] |= ((last < 0 ? 0 : last) + 1) << shift;
        return 1;
    }
    host_pay.stage = HOST_PAY_ASKED;
    host_menu_open(texts, n, on, 0x103);
    return 0;
}

/* ---- several effects of a group in one activation. What the action holds, and what was paid, is put aside for each until the chain resolves. */
typedef struct {
    unsigned short w[6];
    int n_targets;
    HostPaid paid;
} HostPart;
static struct { HostPart part[HOST_EFFECTS]; int n, at; } host_more[16];       /* the first is not used */
static int host_more_at;
#define HOST_MORE(a) (&host_more[(a)->w[5] >> 4 & 15])

static int host_more_taken(DuelAct *a, int n)
{
    int i;

    for (i = 0; ((a)->w[5] >> 4 & 15) != 0 && i < HOST_MORE(a)->n; i++) {
        if ((HOST_MORE(a)->part[i].w[5] >> 8) - 1 == n) {
            return 1;
        }
    }
    return HOST_CHOSEN_EFFECT(a) == n;
}

static void host_part_put(DuelAct *a)
{
    HostPart *k = &HOST_MORE(a)->part[HOST_MORE(a)->n++];
    int i;

    for (i = 0; i < 6; i++) {
        k->w[i] = a->w[i];
    }
    k->n_targets = a->n_targets;
    if (host_paid_of(a->uid) != 0) {
        k->paid = *host_paid_of(a->uid);
    } else {
        duel_bzero(&k->paid, sizeof k->paid);
    }
}

static void host_part_take(DuelAct *a, int at)
{
    const HostPart *k = &HOST_MORE(a)->part[at];
    int i;

    for (i = 0; i < 6; i++) {
        a->w[i] = k->w[i];
    }
    a->n_targets = k->n_targets;
    host_paid_start(a->uid);
    if (k->paid.uid == a->uid) {
        *host_paid_of(a->uid) = k->paid;
    }
}

/* Effect g of a group is chosen and paid for: "another one?" 1 no, the activation is over; 0 goes on, or with the next effect. */
static int host_more_step(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g)
{
    unsigned short *text;
    const unsigned char *h;
    int i, n = 0, took = -1, chosen[HOST_MENU_MAX];

    if (host_pay.waited == 0) {                    /* the field is as it was until the commands of the cost are carried out */
        host_pay.waited = 1;
        duel_w_08914908 = 100;
        return 0;
    }
    if (host_pay.waited == 2) {
        took = host_pay.menu[duel_w_08919624 & (HOST_MENU_MAX - 1)] - 1;
    } else {
        host_one_more = host_pay.gone ? 2 : 1;
        for (i = 0; (h = host_card_program_nth(a->id, host_act_moment(a), i)) != 0 && n < HOST_MENU_MAX - 1; i++) {
            if (host_group_with(g, h) && !host_more_taken(a, i) && host_effect_ready(a, b, h, i)) {
                chosen[n++] = i;
            }
        }
        host_one_more = 0;
        if (duel_player_type[p] == 1) {
            for (i = 0; i < n && took < 0; i++) {
                int step;

                h = host_card_program_nth(a->id, host_act_moment(a), chosen[i]);
                took = host_votes(p) ? (hc_effect(a, b, h, &step) > 0 ? chosen[i] : -1) : h[3] == HOST_COST_NONE ? chosen[i] : -1;
            }
        } else if (n > 0) {
            for (i = 0; i < n; i++) {
                text = host_program_text(host_card_program_nth(a->id, host_act_moment(a), chosen[i]) + 56);
                host_menu_set(i, text != 0 ? text : host_words("Another effect"), 1);
                host_pay.menu[i] = chosen[i] + 1;
            }
            host_menu_set(n, host_words("No other effect"), 1);
            host_pay.menu[n] = 0;
            host_menu_show(n + 1, (int)host_words("Use another effect too?"));
            host_pay.waited = 2;
            duel_w_08914908 = 100;
            return 0;
        }
    }
    if (took >= 0 && (a->w[5] >> 4 & 15) == 0) {
        host_more_at = host_more_at % 15 + 1;
        a->w[5] |= host_more_at << 4;
        duel_bzero(HOST_MORE(a), sizeof *HOST_MORE(a));
    }
    if ((a->w[5] >> 4 & 15) != 0) {
        host_part_put(a);
    }
    if (took >= 0) {
        int uid = host_pay.uid, gone = host_pay.gone, more = host_pay.more + 1, place = a->w[5] & 0xF0;

        duel_bzero(&host_pay, sizeof host_pay);
        host_pay.uid = uid;
        host_pay.gone = gone;
        host_pay.more = more;
        duel_bzero(a->w, sizeof a->w);
        a->w[5] = (took + 1) << 8 | place;
        a->n_targets = 0;
        host_paid_start(a->uid);
        duel_w_08914908 = 100;
        return 0;
    }
    if ((a->w[5] >> 4 & 15) != 0) {
        host_part_take(a, 0);                      /* they happen in the order they were chosen in */
        HOST_MORE(a)->at = 1;
    }
    return 1;
}

static int host_more_next(DuelAct *a)
{
    if ((a->w[5] >> 4 & 15) == 0 || HOST_MORE(a)->at >= HOST_MORE(a)->n) {
        return 0;
    }
    host_targeted(a);
    host_part_take(a, HOST_MORE(a)->at++);
    host_clip_activated(a);
    return 1;
}

/* A card pays: what it is now is written down for the actions that ask about it. */
static void host_pays(DuelAct *a, const HostRef *r)
{
    HostPaid *h = host_paid_of(a->uid);
    HostNote note;
    int k;

    host_see(host_pay.seen, r->uid);
    if (h == 0) {
        return;
    }
    host_note(&note, r, 1);
    for (k = 0; k < 6; k++) {
        h->stat[k] += note.stat[k];
    }
    if (h->n < HOST_NOTES) {
        h->cards[h->n] = note;
    }
    h->n++;
}

/* The effect asks about the cards that paid. */
static int host_asks_paid(const unsigned char *g)
{
    int k;

    for (k = 0; k < g[2]; k++) {
        const unsigned char *s = HOST_STEP(g, k);

        if (s[10] == HOST_OF_PAID || s[6] == HOST_PER_PAID || HOST_LIKE(s + 16) == HOST_OF_PAID || HOST_LIKE(s + 36) == HOST_OF_PAID || HOST_LIKE(s + 64) == HOST_OF_PAID) {
            return 1;
        }
    }
    return 0;
}

/* One step of paying cost c, 1 when it is done. first, end: the way it belongs to, at: which one it is. */
static int host_pay_one(DuelAct *a, unsigned int p, const unsigned char *g, HostCost c, int first, int end, int at)
{
    HostRef self, r;
    int i, k, units, n = c.n, there;

    switch (c.kind) {
    case HOST_COST_LIFE:
        duel_088C4564(p, n);
        return 1;
    case HOST_COST_HALF_LIFE:
        duel_088C4564(p, duel.players[p & 1].lp >> 1);
        return 1;
    case HOST_COST_COUNTERS:
        if (c.side == 0) {
            host_counters_put(a->player, a->zone, c.zones, -n);
        } else {
            host_counters_side(p, c.side - 1, c.zones, n);
        }
        return 1;
    case HOST_COST_MILL:
        if (host_paid_of(a->uid) != 0) {
            host_paid_of(a->uid)->n += n;
        }
        duel_088C625C(p, n, 0);
        return 1;
    case HOST_COST_TRIBUTE_SELF:
    case HOST_COST_BANISH_SELF:
    case HOST_COST_SELF_TO_HAND:
    case HOST_COST_SEND_SELF:
        there = host_self_ref(a, &self);
        if (!there) {
            return 1;
        }
        host_pays(a, &self);
        host_pay.gone = a->b3_4 == 3 || a->b3_4 == 1 || self.zone <= 10;
        if (c.kind != HOST_COST_TRIBUTE_SELF) {
            duel_act_apply(a, 1u << (self.zone + self.p * 16), c.kind == HOST_COST_BANISH_SELF ? 0xF : c.kind == HOST_COST_SELF_TO_HAND ? 0xB : 0xE, 0);
        } else if (self.zone == 0xB) {
            duel_088CABA8(p, self.i);
        } else if (self.zone == 0xE) {
            duel_088CB400(p, host_ref_card(&self), 0);
        } else {
            duel_088D1AC8(self.p, self.zone);
        }
        return 1;
    case HOST_COST_DISCARD:
        if (end - first == 1 && !c.up_to && host_filter_any(c.filter) && !host_asks_paid(g) && a->zone != 0xB) {      /* the game asks for them on the hand itself, also for this card when it is there */
            duel_08832710(p, n, 0, 0);
            return 1;
        }
        break;
    }
    if (host_pay.phase == 3) {                     /* "another one?" */
        host_pay.phase = 0;
        if (duel_w_08919624 == 0) {
            return 1;
        }
    }
    if (host_pay.paid >= n) {
        return 1;
    }
    units = host_match_begin(a, p, g, first, end, at, host_pay.paid + 1, host_pay.seen);      /* what is still to be paid after this card */
    host_cost_cards(a, p, &c, host_pay.seen, host_pay.paid == 0 && host_room.at == at ? host_room.side : 0);
    for (i = k = 0; i < host_offered; i++) {
        if (units == 0 || host_match_all(units, host_offer[i].uid)) {
            host_offer[k++] = host_offer[i];
        }
    }
    host_offered = k != 0 ? k : host_offered;
    if (host_pay.phase == 0) {
        if (host_offered == 0) {
            return 1;
        }
        if (c.up_to && host_pay.paid > 0 && host_batch_over()) {
            return 1;
        }
        if (c.up_to && host_pay.paid > 0 && !host_batch_waits()) {
            if (duel_player_type[p] == 1) {        /* the computer pays as little as it can */
                return 1;
            }
            if (host_pay.way >= 0) {
                host_pay.way = -host_pay.way;      /* below 0: the question about one more is out */
                host_pick_more();
                host_pay.phase = 3;
                return 0;
            }
            host_pay.way = -host_pay.way;
        }
        if (!host_batch_waits()) {
            duel_0884ACD8(p, 0x5E);
            /* with other costs, or when the first card has to make room, one card decides which others can be chosen */
            host_batch_clear();
            host_batch.want = end - first == 1 && (host_room.side == 0 || host_room.at != at) && !(c.filter[7] & HOST_NAMES_DIFFER) ? n - host_pay.paid : 0;
            host_batch.up_to = c.up_to;
        }
        host_pay.phase = 1;
        return 0;
    }
    if (host_pay.phase == 1) {
        if (host_pick_open(p, a->id)) {
            host_pay.phase = 2;
        }
        return 0;
    }
    i = host_chosen();
    host_pay.phase = i == -2 ? 1 : 0;
    if (i == -2) {
        return 0;
    }
    if (i < 0) {
        return 1;
    }
    r = host_offer[i];
    host_pays(a, &r);
    if (g[0] == HOST_WHEN_OWN_SUMMON && c.kind != HOST_COST_REVEAL) {
        host_use(r.uid, r.p, 0);
    }
    switch (c.kind) {
    case HOST_COST_MOVE:
        host_cost_go(a, p, &r, c.to);
        break;
    case HOST_COST_REVEAL:
        host_reveal(&r);
        break;
    case HOST_COST_TRIBUTE:
        duel_088D1AC8(r.p, r.zone);
        break;
    case HOST_COST_DISCARD:
        duel_088CABA8(p, r.i);
        break;
    case HOST_COST_BANISH_GRAVE:
        duel_088CB400(p, host_ref_card(&r), 0);
        break;
    case HOST_COST_TO_DECK:
        duel_088CA384(p, r.i, 0);
        duel_088C78E0(p);
        break;
    case HOST_COST_GRAVE_TO_DECK:
        duel_088CA428(p, r.uid, 0);
        duel_088C78E0(p);
        break;
    case HOST_COST_BANISH_HAND:
        duel_088CACF0(p, host_ref_card(&r), 0);
        break;
    case HOST_COST_SEND_DECK:
        duel_088C626C(p, r.uid, 0);
        duel_088C78E0(p);
        break;
    default:
        duel_act_apply(a, 1u << (r.zone + p * 16), c.kind == HOST_COST_TO_HAND ? 0xB : c.kind == HOST_COST_BANISH_FIELD ? 0xF : 0xE, 0);
    }
    return ++host_pay.paid >= n;
}

static int host_own_payable(DuelAct *a, unsigned int p, const unsigned char *g, int first);

/* One step of paying: which way, when there is a choice, then its costs one after the other, the card itself last. 1 when all is paid. */
static int host_pay_costs(DuelAct *a, unsigned int p, const unsigned char *g)
{
    static unsigned short which[] = { 'W', 'h', 'i', 'c', 'h', ' ', 'c', 'o', 's', 't', '?', 0 };
    int i, first, end, len, last = -1, left = 0;

    if (host_pay.way == 0) {
        unsigned short *texts[HOST_MENU_MAX];
        unsigned int on = 0;
        int n = 0;

        if (host_pay.phase != 0) {                 /* the menu of the ways has been answered */
            host_pay.phase = 0;
            host_pay.way = host_pay.menu[duel_w_08919624 & (HOST_MENU_MAX - 1)];
            return 0;
        }
        for (i = 0; i < host_costs_n(g); i = host_way_end(g, i)) {
            unsigned short *text = host_program_text(host_clause(g, g[90] + i) + 12);
            int ready = (g[0] == HOST_WHEN_OWN_SUMMON ? host_own_payable(a, p, g, i) : host_way_payable(a, p, g, i)) != 0;

            if (ready) {
                left++;
                last = last < 0 ? i : last;
            }
            if (text != 0 && n < HOST_MENU_MAX) {
                texts[n] = text;
                on |= ready << n;
                host_pay.menu[n++] = i + 1;
            }
        }
        if (left > 1 && duel_player_type[p] != 1 && on != 0) {
            host_pay.phase = 1;
            host_menu_open(texts, n, on, (int)which);
            return 0;
        }
        host_pay.way = (last < 0 ? 0 : last) + 1;
    }
    first = (host_pay.way < 0 ? -host_pay.way : host_pay.way) - 1;
    if (g[0] == HOST_WHEN_OWN_SUMMON && host_pay.at == 0 && host_pay.paid == 0 && host_pay.phase == 0) {
        host_own_payable(a, p, g, first);          /* which of its cards has to make room */
    }
    end = host_way_end(g, first);
    len = end - first;
    while (host_pay.at < 2 * len) {
        HostCost c = host_cost(g, first + host_pay.at % len);

        if (host_cost_self(c.kind) == host_pay.at / len) {
            if (host_pay_one(a, p, g, c, first, end, first + host_pay.at % len) == 0) {
                return 0;
            }
            host_pay.way = host_pay.way < 0 ? -host_pay.way : host_pay.way;
            host_pay.phase = host_pay.paid = 0;
            host_batch_clear();
            host_pay.at++;
            return host_pay.at >= 2 * len;
        }
        host_pay.at++;
    }
    return 1;
}

/* ---- a Summon of its own by a program: HOST_WHEN_OWN_SUMMON. The card pays while it is still in the hand or the extra deck. */
static struct { DuelAct act; const unsigned char *g; int asked, theirs, uid; unsigned char menu[HOST_MENU_MAX]; } host_own;

/* Program n of that kind. */
static const unsigned char *host_own_program(int id, int n)
{
    const unsigned char *g;
    int i;

    for (i = 0; i < host_card_effects(id); i++) {
        g = host_card_program_at(id, i);
        if (g != 0 && g[0] == HOST_WHEN_OWN_SUMMON && n-- == 0) {
            return g;
        }
    }
    return 0;
}

static int host_own_way(int id) { return host_own_program(id, 0) != 0; }

static DuelAct *host_own_begin(unsigned int p, int uid)
{
    duel_bzero(&host_own.act, sizeof host_own.act);
    host_own.act.id = duel.list[uid].id;
    host_own.act.uid = uid;
    host_own.act.player = p;
    host_own.act.zone = host_card_way(host_own.act.id) == HOST_WAY_EXTRA ? 0xC : 0xB;
    host_own.act.b3_4 = 2;
    return &host_own.act;
}

/* The way to pay that begins with cost `first` is open and leaves a zone for the monster: host_room says how. */
static int host_own_payable(DuelAct *a, unsigned int p, const unsigned char *g, int first)
{
    unsigned int q = HOST_STEP(g, 0)[63] ? 1 - p : p;
    int i, end = host_way_end(g, first);

    host_room.side = 0;
    if (duel_count_free_monster_zones(q) != 0) {
        return host_way_payable(a, p, g, first);
    }
    for (i = first; i < end; i++) {
        HostCost c = host_cost(g, i);

        if ((host_cost_zones(&c) & HOST_ZONE_MONSTER) && (c.side == HOST_SIDE_BOTH || (c.side == HOST_SIDE_SELF) == (p == q)) && c.kind != HOST_COST_REVEAL) {
            host_room.side = q + 1;
            host_room.at = i;
            if (host_way_payable(a, p, g, first)) {
                return 1;
            }
            host_room.side = 0;
        }
    }
    return 0;
}

static int host_own_ready(DuelAct *a, unsigned int p, const unsigned char *g)
{
    int i, ok = 0;

    if (host_limit_used(a, p, g) || !host_condition(a, p, g, 1) || (HOST_STEP(g, 0)[HOST_COMES_ALONE] && (duel.players[p & 1].flags >> 17 & 1))) {
        return 0;
    }
    for (i = 0; i < host_costs_n(g) && !ok; i = host_way_end(g, i)) {
        ok = host_own_payable(a, p, g, i);
    }
    host_room.side = 0;
    return host_costs_n(g) ? ok : duel_count_free_monster_zones(HOST_STEP(g, 0)[63] ? 1 - p : p) != 0;
}

static int host_own_open(unsigned int p, int uid)
{
    DuelAct *a = host_own_begin(p, uid);
    const unsigned char *g;
    int n;

    for (n = 0; (g = host_own_program(a->id, n)) != 0; n++) {
        if (host_own_ready(a, p, g)) {
            return 1;
        }
    }
    return 0;
}

int host_way_theirs(int uid) { return host_own.theirs && host_own.uid == uid; }

/* As host_way_step: 0 goes on, 1 the monster can come, -1 it does not. */
static int host_own_step(void)
{
    unsigned int p = duel_summon.player;
    const unsigned char *g;
    DuelAct *a = &host_own.act;
    int n;

    switch (duel_summon.step) {
    case 0:                                        /* which one, when there are more */
        if (!host_way_open(p, duel_summon.uid)) {
            return -1;
        }
        host_own.g = 0;
        host_own.theirs = 0;
        host_own.uid = duel_summon.uid;
        host_own.asked = -1;
        duel_summon.step = 1;
        return 0;
    case 1:
        if (host_own.asked >= 0) {                 /* the answer to the menu */
            host_own.g = host_own_program(a->id, host_own.menu[duel_w_08919624 & (HOST_MENU_MAX - 1)]);
        } else {
            unsigned short *text, *texts[HOST_MENU_MAX];
            unsigned int on = 0;
            int left = 0, k = 0;

            for (n = 0; (g = host_own_program(a->id, n)) != 0; n++) {
                int ready = host_own_ready(a, p, g) != 0;

                if (ready) {
                    left++;
                    host_own.g = host_own.g == 0 ? g : host_own.g;
                }
                if ((text = host_program_text(g + 56)) != 0 && k < HOST_MENU_MAX) {
                    texts[k] = text;
                    on |= ready << k;
                    host_own.menu[k++] = n;
                }
            }
            if (left > 1 && duel_player_type[p] != 1 && on != 0) {
                host_own.g = 0;
                host_own.asked = 0;
                host_menu_open(texts, k, on, 0x103);
                return 0;
            }
        }
        if (host_own.g == 0) {
            return -1;
        }
        duel_bzero(&host_pay, sizeof host_pay);
        host_pay.uid = a->uid;
        host_paid_start(a->uid);
        duel_summon.step = 2;
        return 0;
    case 2:
        g = host_own.g;
        if (host_costs_n(g) != 0 && host_pay_costs(a, p, g) == 0) {
            return 0;
        }
        host_room.side = 0;
        if (g[64] != HOST_LIMIT_NONE) {
            duel_088C77D4(p, a->id, g[64] == HOST_LIMIT_DUEL ? 5 : 1, HOST_LIMIT_NOTE(host_effect_index(a, g)));
        }
        if (HOST_STEP(g, 0)[HOST_COMES_ALONE]) {
            duel_088C77D4(p, a->id, 1, 0x4000 | 1 << HOST_FORBID_NORMAL_SUMMON);
        }
        host_own.theirs = HOST_STEP(g, 0)[63];
        duel_summon.n = 0;
        duel_summon.step = 3;
        return 0;                                  /* the field is as it was until the commands of the last cost are carried out */
    }
    return 1;
}

/* One step of choosing the targets, on the field as for the game's own cards; 1 when they are all there. */
static int host_aim(DuelAct *a, int b, const unsigned char *s)
{
    unsigned int p = host_effect_owner(a);
    int computer = duel_player_type[p] == 1, before = a->n_targets, over;

    if (host_pay.phase != 0) {                     /* "another one?" */
        host_pay.phase = 0;
        if (duel_w_08919624 == 0) {
            return 1;
        }
        duel_w_08914908 = 0;
    }
    if (before == 0) {
        host_aim_side = 0;
    }
    if (duel_088AA1C0(a, b) == 0) {
        return 0;
    }
    if (computer && s[89] && a->n_targets == 1) {
        host_aim_side = (duel_act_target(a, 0) & 1) + 1;
    }
    over = a->n_targets == before || a->n_targets >= 5 || a->n_targets >= host_step_count(a, p, s) || duel_0884E5E0(a) == 0;
    duel_w_08914908 = 0;
    if (over) {
        host_aim_side = 0;
        return 1;
    }
    if (s[89] && !computer) {
        host_pick_more();
        host_pay.phase = 1;
        duel_w_08914908 = 90;
    }
    return 0;
}

/* The same for targets of the Graveyard and banished ones, in a list. */
static int host_aim_open(DuelAct *a, const unsigned char *s)
{
    unsigned int p = host_effect_owner(a);
    unsigned char seen[64];
    int i, most = host_step_count(a, p, s), computer = duel_player_type[p] == 1;
    HostRef r;

    most = most > 5 ? 5 : most;
    duel_bzero(seen, sizeof seen);
    for (i = 0; i < a->n_targets && i < 5; i++) {
        host_see(seen, duel_act_target2(a, i));
    }
    if (host_pay.phase == 3) {                     /* "another one?" */
        if (duel_w_08919624 == 0) {
            return 1;
        }
        host_pay.phase = 4;
    }
    if (a->n_targets >= most || host_step_cards(a, p, s, seen) == 0) {
        host_batch_clear();
        return 1;
    }
    hc_for = s;
    hc_act = a;
    if (host_pay.phase == 0 && s[89] && a->n_targets > 0) {
        if (host_batch_over()) {
            hc_for = 0;
            return 1;
        }
        if (!host_batch_waits()) {
            if (computer) {                        /* as many as are good for it */
                i = host_votes(p) ? hc_on_card(a, p, s, &host_offer[hc_pick(p)]) : 0;
                if (i <= 0) {
                    hc_for = 0;
                    return 1;
                }
            } else {
                host_pick_more();
                host_pay.phase = 3;
                hc_for = 0;
                return 0;
            }
        }
    }
    if (host_pay.phase == 0 || host_pay.phase == 4) {
        if (!host_batch_waits()) {
            duel_0884ACD8(p, 0x5E);
            host_batch_clear();
            host_batch.want = host_together(p, s) ? most - a->n_targets : 0;
            host_batch.up_to = s[89];
        }
        host_pay.phase = 1;
        hc_for = 0;
        return 0;
    }
    if (host_pay.phase == 1) {
        if (host_pick_open(p, a->id)) {
            host_pay.phase = 2;
        }
        hc_for = 0;
        return 0;
    }
    hc_for = 0;
    i = host_chosen();
    host_pay.phase = i == -2 ? 1 : 0;
    if (i < 0) {
        return i != -2;
    }
    r = host_offer[i];
    if (r.zone <= 10) {
        duel_088A8D40(a, r.p, r.zone);
    } else {
        duel_088A8EA0(a, r.p, r.zone, r.uid);
    }
    return 0;
}

/* Target i of host_aim_open, where it still is; 0 when it has gone. */
static int host_aimed(DuelAct *a, int i, HostRef *r)
{
    unsigned int at = duel_act_target(a, i);

    if ((at >> 8 & 0xFF) <= 10) {
        if (duel_088A9008(a, i, &at) == 0) {
            return 0;
        }
        r->p = at & 0xFF;
        r->zone = at >> 8 & 0xFF;
        r->i = 0;
        r->uid = CARD_UID(duel.players[r->p & 1].field[r->zone].card);
        return 1;
    }
    return host_find_uid(duel_act_target2(a, i), r) && r->zone == (int)(at >> 8 & 0xFF);
}

static int host_effect_use(DuelAct *a, int b)
{
    const unsigned char *g;
    unsigned int p = host_effect_owner(a);
    int n, i;

    if (duel_w_08914908 == 0 && !(host_pay.stage == HOST_PAY_TARGET && host_pay.uid == a->uid && a->w[5] != 0)) {
        duel_bzero(&host_pay, sizeof host_pay);
        host_pay.uid = a->uid;
        a->w[5] = 0;
        host_paid_start(a->uid);
    }
    if (host_pay.stage <= HOST_PAY_ASKED) {
        duel_w_08914908 = 90;                      /* anything but the first step */
        if (a->kind == HOST_MOMENT_PHASE && a->idx == HOST_PHASE_DRAW) {
            host_drawn_turn = duel.turn + 1;
        }
        if (HOST_CHOSEN_EFFECT(a) < 0) {
            if (a->b3_4 == 0 || host_by_hand(a)) {
                if (host_card_program_nth(a->id, host_act_moment(a), 0) == 0) {
                    return 1;
                }
                if (host_choose(a, (DuelAct *)b, 0) == 0) {
                    return 0;
                }
            } else {                               /* a trigger: the first that can, the others follow */
                g = host_program_n(a, &n);
                if (g != 0 && HOST_PROGRAM_GROUP(g) != 0) {
                    if (host_choose(a, (DuelAct *)b, 0) == 0) {
                        return 0;
                    }
                } else {
                    a->w[5] = (n + 1) << 8;
                }
            }
        }
        g = host_program_of(a);
        if (g == 0) {
            return 1;
        }
        if (g[61] && HOST_CHOSEN_STEP(a) < 0 && host_choose(a, (DuelAct *)b, g) == 0) {
            return 0;
        }
        host_pay.stage = HOST_PAY_COST;
        duel_w_08914908 = 100;
    }
    g = host_program_n(a, &i);
    if (!host_pay.noted) {
        host_pay.noted = 1;
        if (g[64] != HOST_LIMIT_NONE && host_pay.more == 0) {
            duel_088C77D4(p, a->id, g[64] == HOST_LIMIT_DUEL ? 5 : 1, HOST_LIMIT_NOTE(host_effect_index(a, g)));
        }
        if (HOST_U16(g + 62) != 0) {               /* a script: life points and another cost */
            duel_088C4564(p, HOST_U16(g + 62));
        }
    }
    if (host_pay.stage == HOST_PAY_COST) {
        if (g[3] != HOST_COST_NONE && host_pay_costs(a, p, g) == 0) {
            return 0;
        }
        host_pay.stage = HOST_PAY_TARGET;          /* first the cost, then the targets: what was paid is no longer there */
        host_pay.phase = 0;
        if (host_effect_targeted(a, g) || host_effect_aims(a, g)) {
            duel_w_08914908 = 0;
            host_batch_clear();
            if (g[3] != HOST_COST_NONE) {
                return 0;                          /* the field is as it was until the commands of the cost are carried out */
            }
        }
    }
    if (host_pay.stage == HOST_PAY_TARGET) {
        const unsigned char *s = HOST_STEP(g, host_first_step(a, g) < 0 ? 0 : host_first_step(a, g));

        if (host_effect_targeted(a, g) ? !host_aim(a, b, s) : host_effect_aims(a, g) && !host_aim_open(a, s)) {
            return 0;
        }
    }
    if (HOST_PROGRAM_GROUP_MORE(g)) {
        if (!host_more_step(a, (DuelAct *)b, p, g)) {
            return 0;
        }
        g = host_program_n(a, &i);
    }
    if (host_pay.gone) {                           /* the zone is free, or the card can come back in the same turn: nothing to write on it */
        return 1;
    }
    if (host_by_hand(a) && (!(g[1] & HOST_PROGRAM_NO_LIMIT) || duel_player_type[p] == 1)) {
        duel_088C87A8(a->player, a->b3_4 == 3 && !host_unites(a, i) ? a->zone : 0xB, a->id, 1, a->b3_4 == 3 && !host_unites(a, i) ? i << 8 : HOST_PILE_NOTE(a, i));
    }
    return 1;
}

/* ---- things that happen on the field, for the cards that wait for them. Every card is asked, its own condition decides. */
static void host_post(unsigned int p, int z, int kind, int when, unsigned int ev)
{
    DuelSlot *s = &duel.players[p & 1].field[z];
    int moment = when == HOST_WHEN_WATCH_SUMMON ? HOST_MOMENT_WATCH_SUMMON : when == HOST_WHEN_DESTROYS ? HOST_MOMENT_DESTROYS : kind;

    if (s->card.id != 0 && SLOT_ACTIVE(s) && host_card_when(field_get_card(p, z), moment, when)) {
        duel_0884F30C((p & 1) << 31 | (unsigned int)kind << 25 | 1 << 21 | z << 16 | field_get_card(p, z), CARD_UID(s->card), ev);
    }
    host_post_given(p, z, kind, when, ev);
}

/* The Equip Spells on monster p,z: it does what they wait for. A Union on it only has what holds. */
static void host_post_equips(unsigned int p, int z, int kind, int when, unsigned int ev)
{
    unsigned int e = z >= 0 && z <= 4 ? duel.players[p & 1].field[z].effects : 0;

    while (e != 0) {
        DuelEffect *ef = &duel.effects[e];
        unsigned int q = EFF_PLAYER(ef) & 1;
        int i = EFF_ZONE(ef);

        e = ef->next;
        if ((ef->kind & 0xF) == 10 && i >= 5 && i <= 9 && !card_is_monster(duel.players[q].field[i].card.id)) {
            host_post(q, i, kind, when, ev);
        }
    }
}

void host_watch(int kind, unsigned int ev)
{
    int i, z;

    for (i = 0; i < 2; i++) {
        for (z = 0; z <= 10; z++) {
            unsigned int q = duel.turn_player ^ i;

            if (kind == HOST_MOMENT_SPELL) {
                host_post(q, z, kind, HOST_WHEN_SPELL, ev);
            } else if (CARD_UID(duel.players[q & 1].field[z].card) != (int)(ev & 0x1FF)) {
                host_post(q, z, kind, HOST_WHEN_WATCH_SUMMON, ev);
            }
        }
    }
    host_tell_piles(kind == HOST_MOMENT_SPELL ? HOST_MOMENT_SPELL_SEEN : HOST_MOMENT_SUMMON_SEEN, kind == HOST_MOMENT_SPELL ? (int)(ev >> 16) : (int)(ev & 0x1FF), ev);
}

void host_battle_damage(unsigned int p, int z, unsigned int ev)
{
    host_did(HOST_DID_BATTLE_DAMAGE, p, CARD_UID(duel.players[p & 1].field[z].card));
    host_post(p, z, HOST_MOMENT_DAMAGE, HOST_WHEN_DAMAGE, ev);
    host_post_equips(p, z, HOST_MOMENT_DAMAGE, HOST_WHEN_DAMAGE, ev);
}

/* The card uid was destroyed by the battle: the other one, if it is still there. */
void host_battle_destroys(int uid, unsigned int ev)
{
    int other = duel_special.act[0].uid == uid ? duel_special.act[1].uid : duel_special.act[1].uid == uid ? duel_special.act[0].uid : 0;
    unsigned int q;
    int z;

    for (q = 0; other != 0 && q < 2; q++) {
        for (z = 0; z <= 4; z++) {
            if (duel.players[q].field[z].card.id != 0 && CARD_UID(duel.players[q].field[z].card) == other) {
                host_post(q, z, HOST_MOMENT_BATTLE, HOST_WHEN_DESTROYS, ev);
                host_post_equips(q, z, HOST_MOMENT_BATTLE, HOST_WHEN_DESTROYS, ev);
            }
        }
    }
}

int host_try_waits(unsigned int p)
{
    int z;

    for (z = 5; z < 10; z++) {
        if (host_card_when(duel.players[p & 1].field[z].card.id, HOST_MOMENT_ACTIVATED, HOST_WHEN_THEY_TRY)) {
            return 1;
        }
    }
    return 0;
}

void host_drawn(unsigned int p, void *card)
{
    DuelCard *c = card;

    host_moves[CARD_UID(*c)] = host_now;
    host_moves[CARD_UID(*c)].from = HOST_ZONE_DECK;
    host_moves[CARD_UID(*c)].to = HOST_ZONE_HAND;
    host_did(HOST_DID_DRAWN, p, CARD_UID(*c));
    if (host_card_when(c->id, HOST_MOMENT_DRAWN, HOST_WHEN_DRAWN)) {
        duel_0884F30C((p & 1) << 31 | 0x32500000 | c->id, CARD_UID(*c), CARD_UID(*c));
    }
}

/* From the hand, the Graveyard or the deck; one of the field says it in leave_field.c. */
void host_banished(void *card, unsigned int ev)
{
    DuelCard *c = card;

    if (host_card_when(c->id, HOST_MOMENT_BANISHED, HOST_WHEN_BANISHED)) {
        duel_0884F30C((unsigned int)c->owner << 31 | HOST_MOMENT_SENT << 25 | 0x4F0000 | c->id, CARD_UID(*c), ev);
    }
}

/* The link of a chain that has resolved: the monsters it had chosen. */
void host_targeted(void *act)
{
    DuelAct *a = act;
    HostCause c;
    unsigned int q;
    int i, z;

    for (i = 0; i < a->n_targets && i < 5; i++) {
        for (q = 0; q < 2; q++) {
            for (z = 0; z <= 4; z++) {
                if (duel.players[q].field[z].card.id != 0 && CARD_UID(duel.players[q].field[z].card) == (int)duel_act_target2(a, i) && a->uid != (int)duel_act_target2(a, i)) {
                    host_cause_card(&c, a->uid, a->player ^ a->opp, HOST_BY_EFFECT);
                    host_turns[duel_act_target2(a, i) & (HOST_UIDS - 1)] = c;
                    host_did_by(HOST_DID_TARGETED, q, duel_act_target2(a, i), &c);
                    host_post(q, z, HOST_MOMENT_TARGETED, HOST_WHEN_TARGETED, a->uid);
                }
            }
        }
    }
}

/* ---- changes and prohibitions that effects have left behind */
static const unsigned char *host_held(unsigned int p, int z, int verb, int *at);

/* Level, attribute and type as the continuous effects make them; the changes that effects have left come after. */
static int host_change_held(unsigned int p, int z, int verb, int value)
{
    static int inside;                 /* the filters of those effects ask for the same numbers */
    const unsigned char *s;
    int at = 0;

    if (inside || z > 4) {
        return value;
    }
    inside = 1;
    while ((s = host_held(p, z, verb, &at)) != 0) {
        if (verb != HOST_VERB_LEVEL && s[61] == HOST_IS_DECLARED) {
            int place = (at - 1) / (HOST_PROGRAM_STEPS * HOST_SLOT_EFFECTS);
            int v = host_declared_value(CARD_UID(duel.players[place / 11].field[place % 11].card), verb == HOST_VERB_RACE ? HOST_DECLARE_RACE : HOST_DECLARE_ATTRIBUTE);

            value = v != 0 ? v : value;
            continue;
        }
        value = verb != HOST_VERB_LEVEL ? s[61] : s[7] >> 1 ? HOST_S16(s + 8) : value + HOST_S16(s + 8);
    }
    inside = 0;
    return value;
}

int host_slot_change(unsigned int p, int z, int kind, int none)
{
    unsigned int e;

    if (kind == HOST_CHANGE_ATTRIBUTE || kind == HOST_CHANGE_RACE) {
        none = host_change_held(p, z, kind == HOST_CHANGE_RACE ? HOST_VERB_RACE : HOST_VERB_ATTRIBUTE, none);
    } else if (kind == HOST_CHANGE_DISABLED) {
        static int inside;
        int at = 0;

        if (!inside) {
            inside = 1;
            none |= host_gemini_asleep(p, z) || host_held(p, z, HOST_VERB_DISABLE, &at) != 0;
            inside = 0;
        }
    }
    for (e = duel.players[p & 1].field[z].effects; e != 0; e = duel.effects[e].next) {
        int k = duel.effects[e].kind & 0xF, arg = duel.effects[e].arg;

        if ((k == 2 || k == 3) && HOST_IS_CHANGE(arg) && (arg >> 8 & 0xF) == kind && host_card_slot(duel.effects[e].src) >= 0) {
            none = arg & 0xFF;
        }
    }
    return none;
}

int host_slot_level(unsigned int p, int z, int level)
{
    unsigned int e;

    level = host_change_held(p, z, HOST_VERB_LEVEL, level);
    for (e = duel.players[p & 1].field[z].effects; e != 0; e = duel.effects[e].next) {
        int k = duel.effects[e].kind & 0xF, arg = duel.effects[e].arg, what = arg >> 8 & 0xF;

        if ((k == 2 || k == 3) && HOST_IS_CHANGE(arg) && what <= HOST_CHANGE_LEVEL && host_card_slot(duel.effects[e].src) >= 0) {
            level = what == HOST_CHANGE_LEVEL ? arg & 0xFF : level + (arg & 0xFF) - 128;
        }
    }
    return level < 1 ? 1 : level;
}

static const unsigned char *host_player_rule(unsigned int q, int verb, int *at, int *from);
int host_forbidden(unsigned int p, int what)
{
    unsigned int e;

    for (e = duel.players[p & 1].effects; e != 0; e = duel.effects[e].next) {
        if ((duel.effects[e].kind & 0xF) == 1 && (duel.effects[e].arg & 0x4000) && what < HOST_FORBID_DECK_TO_HAND && (duel.effects[e].arg >> what & 1) && host_card_slot(duel.effects[e].src) >= 0) {
            return 1;
        }
    }
    {
        const unsigned char *s;
        int at = 0, from;

        while ((s = host_player_rule(p, HOST_VERB_FORBID, &at, &from)) != 0) {
            if ((HOST_U32(s + 12) >> what & 1) && !host_filter_set(s + 16)) { /* the others: host_forbids_id */
                return 1;
            }
        }
    }
    return 0;
}

static int host_summon_if(unsigned int p, int id, int what);
/* A prohibition with a filter: is card id of player p one of those? */
static int host_forbids_id(unsigned int p, int id, int what)
{
    const unsigned char *s;
    DuelAct a = { 0 };
    int at = 0, from;

    while ((s = host_player_rule(p, HOST_VERB_FORBID, &at, &from)) != 0) {
        a.uid = CARD_UID(duel.players[from >> 4 & 1].field[from & 15].card);
        if ((HOST_U32(s + 12) >> what & 1) && host_filter_set(s + 16) && host_was_fits(&a, 0, id, p, s + 16, from >> 4 & 1, 0) != s[HOST_STEP_EXCEPT]) {
            return 1;
        }
    }
    return 0;
}

/* The type (what: 1) or attribute (2) of a face-up monster on the field. */
static int host_kind_of(unsigned int p, int z, int what)
{
    return what == 1 ? (int)(duel_field_type(p, z) & 0xFFFF) : host_field_attribute(p, z);
}

/* The one kind of monsters player p keeps, by rule s: the one he has most of, then that of the highest ATK. 0 when he has none.
   *others: a bit for each zone with a monster of another kind. */
static int host_kind_kept(unsigned int p, const unsigned char *s, int *others)
{
    int z, y, best = -1, keep = 0;

    *others = 0;
    for (z = 0; z < 5; z++) {
        DuelSlot *slot = &duel.players[p & 1].field[z];
        int kind, n = 0, score;
        DuelStats st;

        if (slot->card.id == 0 || !slot->faceup) {
            continue;
        }
        kind = host_kind_of(p, z, s[12]);
        for (y = 0; y < 5; y++) {
            n += duel.players[p & 1].field[y].card.id != 0 && duel.players[p & 1].field[y].faceup && host_kind_of(p, y, s[12]) == kind;
        }
        duel_field_stats(p, z, &st);
        score = n * 0x10000 + st.atk;
        if (score > best) {
            best = score;
            keep = kind;
        }
    }
    for (z = 0; z < 5; z++) {
        if (duel.players[p & 1].field[z].card.id != 0 && duel.players[p & 1].field[z].faceup && host_kind_of(p, z, s[12]) != keep) {
            *others |= 1 << z;
        }
    }
    return keep;
}

/* Player p already has face-up monsters of the one kind he can have, and id is of another. */
static int host_other_kind(unsigned int p, int id)
{
    const unsigned char *s;
    int at = 0, from, others, keep;

    while (card_is_monster(id) && (s = host_player_rule(p, HOST_VERB_ONE_KIND, &at, &from)) != 0) {
        keep = host_kind_kept(p, s, &others);
        if (keep != 0 && keep != (s[12] == 1 ? (int)card_get_type(id) : (int)card_get_kind(id))) {
            return 1;
        }
    }
    return 0;
}

int host_forbids_summon(unsigned int p, int id, int what)
{
    return (card_is_monster(id) && host_forbids_id(p, id, what)) || (what == HOST_FORBID_SPECIAL_SUMMON && host_other_kind(p, id)) ||
           (host_card_slot(id) >= 0 && host_summon_if(p, id, what));
}

int host_forbids_face_up(unsigned int p, int id, int tributes)
{
    return host_other_kind(p, id) || (tributes && (host_forbidden(p, HOST_FORBID_TRIBUTE_SUMMON) || host_forbids_id(p, id, HOST_FORBID_TRIBUTE_SUMMON)));
}

int host_phase(int phase)
{
    int now = (int)duel.turn * 8 + phase + 1;

    if (host_told_phase == now) {
        return 0;
    }
    host_told_phase = now;
    host_tell(HOST_MOMENT_PHASE, -1, phase);
    return 1;
}
int host_no_draw(unsigned int p) { return host_drawn_turn == (int)duel.turn + 1 && duel.turn_player == p; }

static int host_perishing(unsigned int not)     /* player * 16 + zone, of those that are not in `not`: the one that came last */
{
    int q, z, e, k, at = -1, last = -1;

    for (q = 0; q < 2; q++) {
        for (z = 0; z <= 10; z++) {
            DuelSlot *slot = &duel.players[q].field[z];

            if ((not >> (q << 4 | z) & 1) || slot->card.id == 0 || host_card_slot(slot->card.id) < 0 || !SLOT_ACTIVE(slot) || (duel.zone_off >> (z + q * 16) & 1)) {
                continue;
            }
            for (e = 0; e < host_card_effects(field_get_card(q, z)); e++) {
                const unsigned char *g = host_card_program_at(field_get_card(q, z), e);

                for (k = 0; g != 0 && g[0] == HOST_WHEN_ALWAYS && k < g[2]; k++) {
                    int came = z <= 4 ? host_comes[CARD_UID(slot->card)].summon : 0;

                    if (HOST_STEP(g, k)[0] == HOST_VERB_PERISH && came > last && host_holds(q, z, g, HOST_STEP(g, k), q, z)) {
                        last = came;               /* of two that cannot be there together the first one stays */
                        at = q << 4 | z;
                    }
                }
            }
        }
    }
    return at;
}

int host_perishes(void)
{
    unsigned int tried = 0;
    int at;

    host_gemini_look();
    if (host_link_ends()) {
        return 1;
    }
    for (at = 0; at < 2; at++) {                   /* only one kind of monsters */
        const unsigned char *s;
        int i = 0, from, others, z, sent = 0;

        while ((s = host_player_rule(at, HOST_VERB_ONE_KIND, &i, &from)) != 0) {
            host_kind_kept(at, s, &others);
            for (z = 0; z < 5; z++) {
                if (others >> z & 1) {
                    host_acts(0, 0);
                    sent |= duel_088D1BEC(at, z, from >> 4 & 1, duel.players[from >> 4 & 1].field[from & 15].card.id);
                }
            }
            if (sent) {
                return 1;
            }
        }
    }
    while ((at = host_perishing(tried)) >= 0) {
        host_acts(0, 0);
        if (duel_088D1438(at >> 4, at & 15, 0, duel.players[at >> 4].field[at & 15].card.id) != 0) {
            return 1;
        }
        tried |= 1u << at;                         /* it cannot be destroyed */
    }
    return 0;
}

int host_forbids_card(unsigned int p, int id)
{
    int type = card_get_type(id);

    int one = type == 0x16 ? HOST_FORBID_SPELLS : HOST_FORBID_TRAPS;

    return !card_is_monster(id) && (host_forbidden(p, HOST_FORBID_SPELL_TRAP) || host_forbids_id(p, id, HOST_FORBID_SPELL_TRAP) || host_forbidden(p, one) || host_forbids_id(p, id, one));
}

int host_forbids_effect(unsigned int p, int id)
{
    return card_is_monster(id) && (host_forbidden(p, HOST_FORBID_MONSTERS) || host_forbids_id(p, id, HOST_FORBID_MONSTERS));
}

/* ---- what the continuous effects do, for duel_field_stats and host_slot_rule */

/* Adds what the passive actions of card q,i give to monster p,z through the picks of `pick`. */
static void host_stats_add(unsigned int p, int z, unsigned int q, int i, int when, int pick, int *atk, int *def)
{
    DuelCard *source = &duel.players[q & 1].field[i].card;
    DuelAct a = { 0 };
    HostRef r;
    int e, k, from, most;

    a.player = q;
    a.zone = i;
    a.uid = CARD_UID(*source);
    r.p = p;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(duel.players[p & 1].field[z].card);
    most = host_giver(a.uid, 0) == 0 ? host_card_effects(field_get_card(q, i)) : HOST_SLOT_EFFECTS;
    for (e = 0; e < most; e++) {
        const unsigned char *g = host_slot_program(q, i, e, &from);

        a.id = from;

        for (k = 0; g != 0 && g[0] == when && k < g[2]; k++) {
            const unsigned char *s = HOST_STEP(g, k);

            if (s[2] != pick || (s[0] != HOST_VERB_ATK && s[0] != HOST_VERB_DEF) || !host_holds(q, i, g, s, p, z)) {
                continue;
            }
            if (pick == HOST_PICK_ALL && ((s[1] != HOST_SIDE_BOTH && s[1] != (p == q ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) ||
                                          ((s[16 + 7] & 16) && r.uid == a.uid) || !host_filter_of(a.uid, s + 16, &r, q))) {
                continue;
            }
            if (s[61] != 0) {                      /* the function of a script */
                int is_new, both[2];
                int *value = host_answer(g, a.uid, 0, &is_new);

                if (is_new) {
                    HostScriptCall call;
                    HostWorld world;

                    host_script_begin(&call, &world, &a, q, g);
                    host_script_aura(g, &call, &both[0], &both[1]);
                    value = host_answer(g, a.uid, 0, &is_new);
                    value[0] = both[0];
                    value[1] = both[1];
                }
                *(s[0] == HOST_VERB_ATK ? atk : def) += value[s[0] != HOST_VERB_ATK];
                continue;
            }
            *(s[0] == HOST_VERB_ATK ? atk : def) += host_step_amount(&a, q, s, 0, &r);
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
    unsigned int e;

    host_stats_add(p, z, q, i, HOST_WHEN_EQUIPPED, HOST_PICK_EQUIPPED, atk, def);
    for (e = duel.players[q & 1].field[i].effects; e != 0; e = duel.effects[e].next) { /* a monster as equipment */
        if ((duel.effects[e].kind & 0xF) == 3 && host_card_slot(duel.effects[e].src) >= 0 && !HOST_IS_CHANGE(duel.effects[e].arg)) {
            *atk += HOST_BOOST_POINTS(duel.effects[e].arg);
        }
    }
}

/* A passive action of card q,i gives the rule to monster p,z. With source_of: it makes it immune to that card. */
static int host_gives(unsigned int p, int z, unsigned int q, int i, int when, int pick, int rule, const HostRef *source_of)
{
    DuelCard *source = &duel.players[q & 1].field[i].card;
    HostRef r;
    int e, k, from, most = HOST_SLOT_EFFECTS;

    r.p = p;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(duel.players[p & 1].field[z].card);
    if (host_giver(CARD_UID(*source), 0) == 0) {   /* asked thousands of times in a turn: only its own effects */
        most = host_card_effects(field_get_card(q, i));
    }
    for (e = 0; e < most; e++) {
        const unsigned char *g = host_slot_program(q, i, e, &from);

        for (k = 0; g != 0 && g[0] == when && k < g[2]; k++) {
            const unsigned char *s = HOST_STEP(g, k);

            if (s[2] != pick || (source_of ? s[0] != HOST_VERB_IMMUNE : s[0] != HOST_VERB_RULE || !(HOST_U32(s + 12) >> rule & 1))) {
                continue;
            }
            if (source_of && ((s[5] != HOST_SIDE_BOTH && s[5] != (source_of->p == (q & 1) ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) ||
                              (host_filter_of(CARD_UID(*source), s + 36, source_of, q) != 0) == s[HOST_STEP_EXCEPT])) {
                continue;
            }
            if (!host_holds(q, i, g, s, p, z)) {
                continue;
            }
            if (pick != HOST_PICK_ALL || ((s[1] == HOST_SIDE_BOTH || s[1] == (p == q ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) &&
                                          !((s[16 + 7] & 16) && r.uid == CARD_UID(*source)) && host_filter_of(CARD_UID(*source), s + 16, &r, q))) {
                return 1;
            }
        }
    }
    return 0;
}

static int host_slot_entry(unsigned int p, int z, int rule);
static int host_rule_from(unsigned int p, int z, unsigned int q, int i, int when, int pick, int rule)
{
    return host_gives(p, z, q, i, when, pick, rule, 0);
}

/* Some card on the field may hold `what`; quick, for the questions that the game asks at every number of a monster. */
static int host_field_holds(int what)
{
    int place;

    for (place = 0; place < 22; place++) {
        DuelCard *c = &duel.players[place / 11].field[place % 11].card;

        if (c->id != 0 && ((host_card_holds(field_get_card(place / 11, place % 11)) & what) || host_giver(CARD_UID(*c), 0) != 0)) {
            return 1;
        }
    }
    return 0;
}

/* host_out_of_reach can be true for this monster: asked once before a round over the field. */
int host_reach_there(unsigned int p, int z)
{
    return z <= 4 && (host_field_holds(HOST_HOLDS_REACH) || host_slot_entry(p, z, HOST_RULE_UNAFFECTED_BY_MONSTERS) || host_slot_entry(p, z, HOST_RULE_UNAFFECTED_BY_OPPONENT));
}

static int host_immune_to(unsigned int p, int z, const HostRef *r);
/* What card q,i does as long as it is there does not reach monster p,z, which is unaffected by other monsters, by the opponent or by that card. */
int host_out_of_reach(unsigned int p, int z, unsigned int q, int i)
{
    static int inside;
    int out;

    if (inside || z > 4 || (((p ^ q) & 1) == 0 && i == z)) {
        return 0;
    }
    if (host_field_holds(HOST_HOLDS_REACH)) {
        HostRef r;

        r.p = q & 1;
        r.zone = i;
        r.i = 0;
        r.uid = CARD_UID(duel.players[q & 1].field[i].card);
        inside = 1;
        out = duel.players[p & 1].field[z].faceup != 0 && r.uid != 0 && host_immune_to(p, z, &r);
        inside = 0;
        if (out) {
            return 1;
        }
    }
    if (i > 4) {
        return 0;
    }
    if (!host_field_holds(HOST_HOLDS_REACH)) {     /* then only what an effect has given until the end of the turn */
        return host_slot_entry(p, z, HOST_RULE_UNAFFECTED_BY_MONSTERS) || (((p ^ q) & 1) != 0 && host_slot_entry(p, z, HOST_RULE_UNAFFECTED_BY_OPPONENT));
    }
    inside = 1;
    out = host_slot_rule(p, z, HOST_RULE_UNAFFECTED_BY_MONSTERS) || (((p ^ q) & 1) != 0 && host_slot_rule(p, z, HOST_RULE_UNAFFECTED_BY_OPPONENT));
    inside = 0;
    return out;
}

/* The next passive action `verb` that reaches the card p,z: its own, that of its equipment, or one for all cards of the field; at: 0 first. */
static const unsigned char *host_held(unsigned int p, int z, int verb, int *at)
{
    DuelSlot *s = &duel.players[p & 1].field[z];
    HostRef r;

    if (s->card.id == 0 || s->faceup == 0) {
        return 0;
    }
    r.p = p & 1;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(s->card);
    while (*at < 22 * HOST_SLOT_EFFECTS * HOST_PROGRAM_STEPS) {
        int n = (*at)++, k = n % HOST_PROGRAM_STEPS, e = n / HOST_PROGRAM_STEPS % HOST_SLOT_EFFECTS, place = n / (HOST_PROGRAM_STEPS * HOST_SLOT_EFFECTS);
        unsigned int q = place / 11;
        int i = place % 11;
        DuelSlot *from = &duel.players[q].field[i];
        int giver;
        const unsigned char *g, *t;

        if (!host_slot_acts(from) || !SLOT_ACTIVE(from)) {
            *at = (place + 1) * HOST_PROGRAM_STEPS * HOST_SLOT_EFFECTS;
            continue;
        }
        g = host_slot_program(q, i, e, &giver);
        if (g == 0 || (g[0] != HOST_WHEN_ALWAYS && g[0] != HOST_WHEN_EQUIPPED) || k >= g[2]) {
            *at = g != 0 ? n - k + HOST_PROGRAM_STEPS : host_slot_next(q, i, e, place);      /* the next effect */
            continue;
        }
        t = HOST_STEP(g, k);
        if (t[0] != verb || host_out_of_reach(p, z, q, i)) {
            continue;
        }
        /* a card that silences others is only silenced by one before it: two of them would switch each other on and off for ever */
        if (verb == HOST_VERB_DISABLE && ((q == (p & 1) && i == z) || (place > (int)(p & 1) * 11 + z && host_card_has_verb(field_get_card(p, z), HOST_VERB_DISABLE)))) {
            continue;
        }
        if (t[2] == HOST_PICK_EQUIPPED ? duel_slot_e1854(q, i) != ((p & 1) | (unsigned int)z << 8) : t[2] == HOST_PICK_SELF ? q != (p & 1) || i != z :
            (t[1] != HOST_SIDE_BOTH && t[1] != ((p & 1) == q ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) || !(t[4] & (z > 4 ? HOST_ZONE_SPELL_TRAP : HOST_ZONE_MONSTER)) ||
            ((t[16 + 7] & 16) && r.uid == CARD_UID(from->card)) || !host_filter_of(CARD_UID(from->card), t + 16, &r, q)) {
            continue;
        }
        if (host_holds(q, i, g, t, p, z)) {
            return t;
        }
    }
    return 0;
}

/* ATK and DEF are exchanged as long as a card says so; two of them undo each other. */
int host_stats_swapped(unsigned int p, int z)
{
    static int inside;                 /* a condition can ask for the ATK */
    int at = 0, odd = 0;

    if (inside || z > 4 || !host_field_holds(HOST_HOLDS_SWAP)) {
        return 0;
    }
    inside = 1;
    while (host_held(p, z, HOST_VERB_SWAP_STATS, &at) != 0) {
        odd ^= 1;
    }
    inside = 0;
    return odd;
}

int host_equip_controls(unsigned int q, int i)
{
    int id = duel.players[q & 1].field[i].card.id, e, k;

    for (e = 0; host_card_kind(id) == HOST_CARD_SPELL && e < host_card_effects(id); e++) {
        const unsigned char *g = host_card_program_at(id, e);

        for (k = 0; g != 0 && g[0] == HOST_WHEN_EQUIPPED && k < g[2]; k++) {
            if (HOST_STEP(g, k)[0] == HOST_VERB_CONTROL && host_holds(q, i, g, HOST_STEP(g, k), 0, 0xFF)) {
                return 1;
            }
        }
    }
    return 0;
}

int host_immune(void *act, unsigned int p, int z)
{
    DuelAct *a = act;
    DuelSlot *s = &duel.players[p & 1].field[z];
    HostRef r;

    if (z > 4 || a->id == 0 || s->card.id == 0 || s->faceup == 0 || a->uid == CARD_UID(s->card) || !host_find_uid(a->uid, &r)) {
        return 0;
    }
    r.p = a->player ^ a->opp;
    return host_immune_to(p, z, &r);
}

/* Monster p,z is unaffected by the effects of card r. */
static int host_immune_to(unsigned int p, int z, const HostRef *r)
{
    DuelSlot *s = &duel.players[p & 1].field[z];
    static int inside;
    unsigned int e;
    unsigned int q;
    int i, found = 0;

    if (inside) {
        return 0;
    }
    inside = 1;
    if (SLOT_ACTIVE(s) && host_card_slot(s->card.id) >= 0) {
        found = host_gives(p, z, p, z, HOST_WHEN_ALWAYS, HOST_PICK_SELF, 0, r);
    }
    for (e = s->effects; e != 0 && !found; e = duel.effects[e].next) {
        unsigned int sp = EFF_PLAYER(&duel.effects[e]) & 1;
        int sz = EFF_ZONE(&duel.effects[e]);

        if (((duel.effects[e].kind & 0xF) == 10 || (duel.effects[e].kind & 0xF) == 11) && SLOT_ACTIVE(&duel.players[sp].field[sz])) {
            found = host_gives(p, z, sp, sz, HOST_WHEN_EQUIPPED, HOST_PICK_EQUIPPED, 0, r);
        }
    }
    for (q = 0; q < 2; q++) {
        for (i = 0; i <= 10 && !found; i++) {
            if (duel.players[q].field[i].card.id != 0 && SLOT_ACTIVE(&duel.players[q].field[i])) {
                found = host_gives(p, z, q, i, HOST_WHEN_ALWAYS, HOST_PICK_ALL, 0, r);
            }
        }
    }
    inside = 0;
    return found;
}

/* A rule until the end of the turn is an entry of kind 4: four bits say which twelve rules, and a bit for each of them. The last two groups are
   other notes: 0xE000 host_more_summons, 0xF000 host_attacks. */
/* An entry on the monster gives it the rule, or the note HOST_USED_*, until the end of the turn. */
static int host_slot_entry(unsigned int p, int z, int rule)
{
    unsigned int e;

    for (e = duel.players[p & 1].field[z].effects; e != 0; e = duel.effects[e].next) {
        unsigned int arg = duel.effects[e].arg;

        if ((duel.effects[e].kind & 0xF) == 4 && host_card_slot(duel.effects[e].src) >= 0 && arg >> 12 == (unsigned int)rule / 12 && (arg >> rule % 12 & 1)) {
            return 1;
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
    if (host_slot_entry(p, z, rule)) {
        return 1;
    }
    if (SLOT_ACTIVE(s) && (host_card_rule(field_get_card(p, z), rule) || host_rule_from(p, z, p, z, HOST_WHEN_ALWAYS, HOST_PICK_SELF, rule))) {
        return 1;
    }
    if (rule != HOST_RULE_UNAFFECTED_BY_SPELLS) { /* not from a Spell: it would not reach the monster either */
        for (e = s->effects; e != 0; e = duel.effects[e].next) { /* its Equip Spells: entries of kind 10 */
            unsigned int sp = EFF_PLAYER(&duel.effects[e]) & 1;
            int sz = EFF_ZONE(&duel.effects[e]);

            if (((duel.effects[e].kind & 0xF) == 10 || (duel.effects[e].kind & 0xF) == 11) && SLOT_ACTIVE(&duel.players[sp].field[sz]) &&
                ((!card_is_monster(duel.players[sp].field[sz].card.id) && host_card_rule(duel.players[sp].field[sz].card.id, rule)) || host_rule_from(p, z, sp, sz, HOST_WHEN_EQUIPPED, HOST_PICK_EQUIPPED, rule))) {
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
                found = host_rule_from(p, z, q, i, HOST_WHEN_ALWAYS, HOST_PICK_ALL, rule) && !host_out_of_reach(p, z, q, i);
            }
        }
    }
    inside = 0;
    return found;
}

int host_spirit_home(unsigned int p, int z)
{
    DuelSlot *s = &duel.players[p & 1].field[z];
    DuelAct a = { 0 };

    if (z > 4 || host_card_class(s->card.id) != HOST_CLASS_SPIRIT || !SLOT_ACTIVE(s) || !(s->flags >> 16 & 1 || s->flags >> 17 & 1 || s->flags >> 19 & 1)) {
        return 0;
    }
    a.id = s->card.id;
    a.player = p;
    a.zone = z;
    a.b3_4 = 1;
    a.uid = CARD_UID(s->card);
    return duel_act_apply(&a, 1u << (z + (p & 1) * 16), 0xB, 0) != 0;
}

int host_rule_card(void)
{
    int i;

    for (i = 0; i < HOST_CARDS_MAX && host_card_duel_number(i) == 0; i++) {
    }
    return host_card_duel_number(i);
}

/* Card q,i has an effect "instead of being destroyed" for monster p,z that can happen now; once per turn. now: it does. */
static int host_instead(unsigned int q, int i, unsigned int p, int z, int battle, int now)
{
    DuelSlot *s = &duel.players[q & 1].field[i];
    int other = q != p || i != z;
    const unsigned char *g;
    DuelAct a = { 0 };
    HostRef r;
    int n;

    if (s->card.id == 0 || host_card_slot(s->card.id) < 0 || !SLOT_ACTIVE(s) || (i > 4 && card_is_monster(s->card.id)) || host_slot_entry(q, i, HOST_USED_INSTEAD)) {
        return 0;
    }
    a.id = field_get_card(q, i);
    a.player = q;
    a.zone = i;
    a.b3_4 = 1;
    a.kind = HOST_MOMENT_FROM_FIELD;
    a.uid = CARD_UID(s->card);
    a.idx = (battle ? HOST_BY_BATTLE : HOST_BY_EFFECTS) | (other ? HOST_BY_OTHER : 0);
    r.p = p;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(duel.players[p & 1].field[z].card);
    for (n = 0; (g = host_card_program_nth(a.id, HOST_MOMENT_INSTEAD, n)) != 0; n++) {
        if (other && ((g[60] != HOST_SIDE_BOTH && (q == p) != (g[60] == HOST_SIDE_SELF)) || !host_filter_as(a.uid, g + 66, &r, q, 1))) {
            continue;
        }
        if (host_effect_ready(&a, 0, g, n)) {
            if (now) {                             /* the effect follows as one of the card */
                duel_0884F30C((q & 1) << 31 | HOST_MOMENT_FROM_FIELD << 25 | 1 << 21 | i << 16 | a.id, a.uid, a.idx);
                duel_088C87A8(q, i, host_rule_card(), 4, HOST_RULE_ENTRY(HOST_USED_INSTEAD) | 1 << HOST_USED_INSTEAD % 12);
            }
            return 1;
        }
    }
    return 0;
}

static int host_instead_any(unsigned int p, int z, int battle, int now)
{
    int k;

    if (host_instead(p, z, p, z, battle, now)) {
        return 1;
    }
    for (k = 0; k < 22; k++) {
        unsigned int q = (p & 1) ^ k / 11;

        if ((q != (p & 1) || k % 11 != z) && host_instead(q, k % 11, p & 1, z, battle, now)) {
            return 1;
        }
    }
    return 0;
}

/* The next action of the face-up cards of both players that holds for player q, or 0. at: where to go on, 0 first; *from: player * 16 + zone. */
static const unsigned char *host_player_rule(unsigned int q, int verb, int *at, int *from)
{
    while (*at < 22 * HOST_SLOT_EFFECTS * HOST_PROGRAM_STEPS) {
        int i = (*at)++, k = i % HOST_PROGRAM_STEPS, e = i / HOST_PROGRAM_STEPS % HOST_SLOT_EFFECTS, z = i / (HOST_PROGRAM_STEPS * HOST_SLOT_EFFECTS);
        unsigned int p = z / 11;
        DuelSlot *slot = &duel.players[p].field[z % 11];
        int giver;
        const unsigned char *g, *s;

        if (!host_slot_acts(slot) || !SLOT_ACTIVE(slot)) {
            *at = (z + 1) * HOST_PROGRAM_STEPS * HOST_SLOT_EFFECTS;
            continue;
        }
        g = host_slot_program(p, z % 11, e, &giver);
        if (g == 0 || g[0] != HOST_WHEN_ALWAYS || k >= g[2]) {
            *at = g != 0 ? (i / HOST_PROGRAM_STEPS + 1) * HOST_PROGRAM_STEPS : host_slot_next(p, z % 11, e, z);       /* the next effect */
            continue;
        }
        s = HOST_STEP(g, k);
        if (s[0] == verb && (s[1] == HOST_SIDE_BOTH || s[1] == (p == (q & 1) ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) && host_holds(p, z % 11, g, s, 0, 0xFF)) {
            *from = p << 4 | z % 11;
            return s;
        }
    }
    return 0;
}

static int host_damage_changed(int n, int how, int by, int battle, int *back)
{
    if (battle == 2 ? by != HOST_BY_GAIN : by == HOST_BY_GAIN || (by != HOST_BY_ANY && (by == HOST_BY_BATTLE) != battle)) {
        return n;
    }
    *back |= how == HOST_DAMAGE_REFLECT ? HOST_POINTS_REFLECT : how == HOST_DAMAGE_TURN ? HOST_POINTS_TURN : 0;
    return how == HOST_DAMAGE_NONE ? 0 : how == HOST_DAMAGE_HALF ? (n + 1) / 2 : how == HOST_DAMAGE_DOUBLE ? n * 2 : n;
}

int host_damage(unsigned int p, int n, int battle, int *back)
{
    const unsigned char *s;
    int at = 0, from;
    unsigned int e;

    *back = 0;
    while ((s = host_player_rule(p, HOST_VERB_DAMAGE_RULE, &at, &from)) != 0) {
        n = host_damage_changed(n, s[12], s[13], battle, back);
    }
    for (e = duel.players[p & 1].effects; e != 0; e = duel.effects[e].next) {
        unsigned int arg = duel.effects[e].arg;

        if ((duel.effects[e].kind & 0xF) == 1 && (arg & 0xF000) == HOST_NOTE_DAMAGE && host_card_slot(duel.effects[e].src) >= 0) {
            n = host_damage_changed(n, arg & 15, arg >> 4 & 15, battle, back);
        }
    }
    return n > 0xFFFF ? 0xFFFF : n;
}

int host_points_turned;
int host_gain(unsigned int p, int n, int *back) { return host_damage(p, n, 2, back); }

int host_hand_open(unsigned int p)
{
    int at = 0, from;

    return host_player_rule(p, HOST_VERB_OPEN_HAND, &at, &from) != 0;
}

int host_hand_limit(unsigned int p, int n)
{
    const unsigned char *s;
    int at = 0, from;

    while ((s = host_player_rule(p, HOST_VERB_HAND_LIMIT, &at, &from)) != 0) {
        n = HOST_S16(s + 8);
    }
    return n;
}

unsigned int host_banishes(void)
{
    unsigned int p, bits = 0;
    int at, from;

    for (p = 0; p < 2; p++) {
        at = 0;
        if (host_player_rule(p, HOST_VERB_BANISH_INSTEAD, &at, &from) != 0) {
            bits |= 4u << p;               /* the cards of this owner */
        }
    }
    return bits;
}

int host_draws(unsigned int p)
{
    const unsigned char *s;
    int at = 0, from, n = 1;

    while ((s = host_player_rule(p, HOST_VERB_DRAW_MORE, &at, &from)) != 0) {
        n += HOST_S16(s + 8);
    }
    return n;
}

static const unsigned char *host_action(int id, int number)
{
    const unsigned char *g = number > 0 ? host_card_program_at(id, (number - 1) / HOST_PROGRAM_STEPS) : 0;

    return g != 0 && (number - 1) % HOST_PROGRAM_STEPS < g[2] ? HOST_STEP(g, (number - 1) % HOST_PROGRAM_STEPS) : 0;
}

/* How many Normal Summons the card at `from` has given player p in this turn. */
static int host_summons_given(unsigned int p, int from)
{
    unsigned int e;
    int used = 0;

    for (e = duel.players[from >> 4].field[from & 15].effects; e != 0; e = duel.effects[e].next) {
        used += (duel.effects[e].kind & 0xF) == 4 && duel.effects[e].arg == (0xE000 | (p & 1)) && host_card_slot(duel.effects[e].src) >= 0;
    }
    return used;
}

/* One more Normal Summon of p is for monster uid, by an effect that has a filter. use: it is taken. */
static int host_some_summon(unsigned int p, int uid, int use)
{
    const unsigned char *s;
    DuelAct a = { 0 };
    int at = 0, from;
    unsigned int e;

    for (e = duel.players[p & 1].effects; e != 0; e = duel.effects[e].next) {
        DuelEffect *ef = &duel.effects[e];

        if ((ef->kind & 0xF) == 1 && (ef->arg & 0xF000) == HOST_NOTE_SUMMONS && (ef->arg & 0x1F0) != 0 && (ef->arg & 15) != 0 && host_card_slot(ef->src) >= 0 &&
            (s = host_action(ef->src, ef->arg >> 4 & 31)) != 0 && host_was_fits(&a, uid, duel.list[uid].id, p, s + 16, p, 0)) {
            ef->arg -= use;
            return 1;
        }
    }
    while ((s = host_player_rule(p, HOST_VERB_MORE_SUMMONS, &at, &from)) != 0) {
        a.uid = CARD_UID(duel.players[from >> 4].field[from & 15].card);
        if (host_filter_set(s + 16) && host_summons_given(p, from) < HOST_S16(s + 8) && host_was_fits(&a, uid, duel.list[uid].id, p, s + 16, from >> 4, 0)) {
            if (use) {
                duel_088C87A8(from >> 4, from & 15, duel.players[from >> 4].field[from & 15].card.id, 4, 0xE000 | (p & 1));
            }
            return 1;
        }
    }
    return 0;
}

static int host_only_some[2];                      /* the turn + 1 in which the Normal Summon is one of host_some_summon */
int host_summon_refused(unsigned int p, int uid)
{
    return host_only_some[p & 1] == (int)duel.turn + 1 && !host_some_summon(p, uid, 0);
}
void host_summon_used(unsigned int p, int uid)
{
    if (host_only_some[p & 1] == (int)duel.turn + 1) {
        host_some_summon(p, uid, 1);
        host_only_some[p & 1] = 0;
    }
}

int host_more_summons(unsigned int p)
{
    const unsigned char *s;
    int at = 0, from, i;
    unsigned int e;

    if (!(duel.players[p & 1].flags >> HOST_SUMMONED & 1)) {
        return 0;
    }
    host_only_some[p & 1] = 0;
    for (e = duel.players[p & 1].effects; e != 0; e = duel.effects[e].next) {
        DuelEffect *ef = &duel.effects[e];

        if ((ef->kind & 0xF) == 1 && (ef->arg & 0xFFF0) == HOST_NOTE_SUMMONS && (ef->arg & 15) != 0 && host_card_slot(ef->src) >= 0) {
            ef->arg--;
            duel_088C7DD4(p, HOST_SUMMONED, 0);
            return 1;
        }
    }
    while ((s = host_player_rule(p, HOST_VERB_MORE_SUMMONS, &at, &from)) != 0) {
        if (!host_filter_set(s + 16) && host_summons_given(p, from) < HOST_S16(s + 8)) {
            duel_088C87A8(from >> 4, from & 15, duel.players[from >> 4].field[from & 15].card.id, 4, 0xE000 | p);
            duel_088C7DD4(p, HOST_SUMMONED, 0);
            return 1;
        }
    }
    for (i = 0; i < (int)duel.players[p & 1].n_hand; i++) {
        if (card_is_monster(duel.players[p & 1].hand[i].id) && host_some_summon(p, CARD_UID(duel.players[p & 1].hand[i]), 0)) {
            host_only_some[p & 1] = duel.turn + 1;
            duel_088C7DD4(p, HOST_SUMMONED, 0);
            return 1;
        }
    }
    return 0;
}

/* "Attacks every monster": the entry has the instance it has attacked, 0 for the player. */
void host_attacks(unsigned int p, int z, int uid)
{
    if (host_slot_rule(p, z, HOST_RULE_ATTACKS_ALL)) {
        duel_088C87A8(p, z, host_rule_card(), 4, 0xF000 | uid);
    }
}

int host_attacked(unsigned int p, int z, int uid)
{
    unsigned int e;

    for (e = duel.players[p & 1].field[z].effects; e != 0; e = duel.effects[e].next) {
        if ((duel.effects[e].kind & 0xF) == 4 && duel.effects[e].arg == (0xF000 | uid) && host_card_slot(duel.effects[e].src) >= 0) {
            return 1;
        }
    }
    return 0;
}

/* The monster is about to be destroyed: whether a rule saves it this time. now: it happens, so write down that the rule is used up or take
   the counter; otherwise the game only looks ahead. */
static int host_kept[2];               /* + 1: the monsters saved in this battle. The game asks again after it has written that down */
void host_battle_over(void) { host_kept[0] = host_kept[1] = 0; host_fight.on = 0; if (host_fight.direct != duel_special.uid) host_fight.direct = 0; }

/* What holds until the end of the damage step goes: after a battle, or in the phases after the Battle Phase. */
static int host_battle_on;
void host_battle_left(void)
{
    int i;

    if (!host_battle_on && duel.phase <= 3) {
        return;
    }
    host_battle_on = 0;
    for (i = 1; i < 0x200; i++) {
        DuelEffectBits *ef = (DuelEffectBits *)&duel.effects[i];

        if ((ef->kind == 1 || ef->kind == 2 || ef->kind == 4) && ef->kind_hi == HOST_TURNS_BATTLE && host_card_slot(ef->src) >= 0) {
            duel_effect_free(i);
        }
    }
}

int host_in_time(void *act)
{
    const unsigned char *g = host_card_slot(((DuelAct *)act)->id) >= 0 ? host_program_of((DuelAct *)act) : 0;

    return g != 0 && (g[1] & HOST_PROGRAM_IN_TIME) != 0;
}

/* Monster `me` of a battle has the moment, wherever it is by now; on the field its Equip Spells have it too. */
static void host_tell_battle(int kind, int when, int me, int other, int role)
{
    unsigned int ev = other | role << 9;
    HostRef r;

    if (!host_find_uid(me, &r)) {
        return;                                    /* a Token is gone */
    }
    if (r.zone <= 4) {
        host_tell_one(kind, r.p, r.zone, ev);
        host_post_equips(r.p, r.zone, kind, when, ev);
    } else if (kind == HOST_MOMENT_BATTLED && r.zone > 10) {
        host_tell_self(kind, me, r.zone, ev);
    }
}

void host_battle_begins(unsigned int p)
{
    int me = CARD_UID(duel.players[p & 1].field[duel_special.zone[0]].card), other;

    if (duel_special.unk8 != 0) {
        return;
    }
    host_battle_on = 1;
    other = CARD_UID(duel.players[duel_special.player[1] & 1].field[duel_special.zone[1]].card);
    host_tell_battle(HOST_MOMENT_BATTLES, HOST_WHEN_BATTLES, me, other, HOST_ROLE_ATTACKER);
    host_tell_battle(HOST_MOMENT_BATTLES, HOST_WHEN_BATTLES, other, me, HOST_ROLE_TARGET);
}

void host_calculated(int on)
{
    int k;

    host_fight.on = 0;
    for (k = 0; on && k < 2; k++) {
        host_fight.uid[k] = 0;
        if (k == 0 || duel_special.unk8 == 0) {
            DuelStats st;

            host_fight.uid[k] = CARD_UID(duel.players[duel_special.player[k] & 1].field[duel_special.zone[k]].card);
            duel_field_stats(duel_special.player[k], duel_special.zone[k], &st);
            host_fight.atk[k] = st.atk;
            host_fight.def[k] = st.def;
        }
    }
    host_fight.on = on;
}

void host_battled(unsigned int p)
{
    host_fight.on = host_fight.direct = 0;
    if (duel_special.unk8 != 0 || duel_special.act[0].uid <= 1 || duel_special.act[1].uid <= 1) {
        return;
    }
    host_tell_battle(HOST_MOMENT_BATTLED, HOST_WHEN_BATTLED, duel_special.act[p & 1].uid, duel_special.act[1 - (p & 1)].uid, HOST_ROLE_ATTACKER);
    host_tell_battle(HOST_MOMENT_BATTLED, HOST_WHEN_BATTLED, duel_special.act[1 - (p & 1)].uid, duel_special.act[p & 1].uid, HOST_ROLE_TARGET);
}

int host_attack_is_direct(void) { return host_fight.direct != 0 && host_fight.direct == duel_special.uid; }

int host_monster_damage(unsigned int p, int z, int whose, int n, int *back)
{
    const unsigned char *t;
    int at = 0;

    while (z >= 0 && z <= 4 && (t = host_held(p, z, HOST_VERB_BATTLE_DAMAGE, &at)) != 0) {
        if (t[13] == whose) {
            n = host_damage_changed(n, t[12], HOST_BY_ANY, 1, back);
        }
    }
    return n;
}

int host_attack_cost(unsigned int p, int z, int *tribute)
{
    const unsigned char *t;
    int at = 0, n = 0;

    *tribute = 0;
    while (z >= 0 && z <= 4 && (t = host_held(p, z, HOST_VERB_ATTACK_COST, &at)) != 0) {
        if (t[12]) {
            *tribute = 1;
        } else {
            n += HOST_S16(t + 8);
        }
    }
    return n;
}

static int host_battle_cursed[2];
int host_banished_when_leaves(unsigned int p, int z, int uid)
{
    return (CARD_UID(duel.players[p & 1].field[z].card) == uid && host_slot_rule(p, z, HOST_RULE_BANISHED_WHEN_LEAVES)) || host_battle_cursed[p & 1] == uid;
}

int host_saved(unsigned int p, int z, int battle, int now)
{
    int uid = CARD_UID(duel.players[p & 1].field[z].card) + 1;
    int used = battle ? HOST_USED_BATTLE : HOST_USED_EFFECTS;

    if (battle) {                                  /* the field is empty when the battle sends it away */
        host_battle_cursed[p & 1] = host_slot_rule(p, z, HOST_RULE_BANISHED_WHEN_LEAVES) ? CARD_UID(duel.players[p & 1].field[z].card) : 0;
    }
    if (battle && (host_kept[0] == uid || host_kept[1] == uid)) {
        return 1;
    }
    if (host_slot_rule(p, z, battle ? HOST_RULE_NOT_DESTROYED_BY_BATTLE_ONCE : HOST_RULE_NOT_DESTROYED_BY_EFFECTS_ONCE) && !host_slot_entry(p, z, used)) {
        ;
    } else if (host_slot_rule(p, z, HOST_RULE_NOT_DESTROYED_ONCE) && !host_slot_entry(p, z, HOST_USED_BOTH)) {
        used = HOST_USED_BOTH;
    } else if (host_slot_rule(p, z, HOST_RULE_COUNTER_INSTEAD) && duel_slot_e68a0(p, z) > 0) {
        used = 0;
    } else if (host_instead_any(p, z, battle, now)) {
        used = HOST_USED_INSTEAD;
    } else {
        return 0;
    }
    if (battle && now) {
        host_kept[host_kept[0] != 0] = uid;
    }
    if (used == 0) {
        if (now) {
            duel_088CC284(p, z, -1);
        }
        return 1;
    }
    if (now && used != HOST_USED_INSTEAD) {
        duel_088C87A8(p, z, host_rule_card(), 4, HOST_RULE_ENTRY(used) | 1 << used % 12);
    }
    return 1;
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
    if (a->b3_4 == 0 && card_get_prop5_hi(a->id) == 3 && (g == 0 || HOST_STEP(g, 0)[0] != HOST_VERB_ATTACH)) {
        return &equip;                             /* it goes on any face-up monster */
    }
    if (g == 0) {
        return a->b3_4 != 0 ? 0 : card_get_prop5_hi(a->id) == 3 ? &equip : &stays;
    }
    return host_effect_targeted(a, g) ? &targeted : &plain;
}


/* ---- Normal Summons with other Tributes: HOST_VERB_TRIBUTES of the monster itself, while it is in the hand, and of cards on the field for the monsters of a hand */
typedef struct { int need; const unsigned char *s; int uid; unsigned int p; } HostTributeWay;       /* s 0: the usual Tributes */
#define HOST_TRIBUTE_WAYS 8

int duel_can_tribute(unsigned int p, unsigned int q, int z);
int duel_double_tribute(unsigned int p, int id, unsigned int q, int z);
int duel_0882926C(unsigned int q, int z, int b);                 /* the game's cursor for a Tribute */
int duel_list_card_level(unsigned int p, int uid);

/* An action of the monster uid itself, in the hand of p, that holds now. at: where to go on. */
static const unsigned char *host_hand_rule(unsigned int p, int uid, int verb, int *at)
{
    static int inside;
    int id = duel.list[uid].id;
    DuelAct a = { 0 };

    if (host_card_slot(id) < 0 || inside) {
        return 0;
    }
    a.id = id;
    a.uid = uid;
    a.player = p;
    a.zone = 0xB;
    while (*at < HOST_EFFECTS * HOST_PROGRAM_STEPS) {
        int e = *at / HOST_PROGRAM_STEPS, k = (*at)++ % HOST_PROGRAM_STEPS, ok;
        const unsigned char *g = host_card_program_at(id, e);

        if (g == 0 || g[0] != HOST_WHEN_ALWAYS || k >= g[2] || HOST_STEP(g, k)[0] != verb || HOST_STEP(g, k)[2] != HOST_PICK_SELF) {
            continue;
        }
        inside = 1;
        ok = host_condition(&a, p, g, 0) && (verb == HOST_VERB_SUMMON_IF || host_only_now(&a, p, g, HOST_STEP(g, k), 0));
        inside = 0;
        if (ok) {
            return HOST_STEP(g, k);
        }
    }
    return 0;
}

static int host_tribute_need(unsigned int p, int uid, const unsigned char *s)
{
    int level = duel_list_card_level(p, uid), usual = level <= 4 ? 0 : level <= 6 ? 1 : 2;

    if (s == 0) {
        return usual;
    }
    usual = s[7] >> 1 == 1 ? HOST_S16(s + 8) : usual - HOST_S16(s + 8);
    return usual < 0 ? 0 : usual > 3 ? 3 : usual;
}

/* All the ways that exist for uid now, the usual one first unless an effect says it is not there. */
static int host_tribute_ways(unsigned int p, int uid, HostTributeWay *w)
{
    const unsigned char *s;
    int n = 1, at = 0, from, only = 0;
    DuelAct a = { 0 };

    w[0].need = host_tribute_need(p, uid, 0);
    w[0].s = 0;
    w[0].uid = uid;
    w[0].p = p;
    while (n < HOST_TRIBUTE_WAYS && (s = host_hand_rule(p, uid, HOST_VERB_TRIBUTES, &at)) != 0) {
        w[n].need = host_tribute_need(p, uid, s);
        w[n].s = s;
        w[n].uid = uid;
        w[n++].p = p;
        only |= s[HOST_TRIBUTES_ONLY];
    }
    at = 0;
    while (n < HOST_TRIBUTE_WAYS && (s = host_player_rule(p, HOST_VERB_TRIBUTES, &at, &from)) != 0) {
        a.uid = CARD_UID(duel.players[from >> 4].field[from & 15].card);
        if (s[2] != HOST_PICK_ALL || !host_was_fits(&a, uid, duel.list[uid].id, p, s + 16, from >> 4, 0) || host_tribute_need(p, uid, 0) == 0) {
            continue;
        }
        w[n].need = host_tribute_need(p, uid, s);
        w[n].s = s;
        w[n].uid = a.uid;
        w[n++].p = from >> 4;
        only |= s[HOST_TRIBUTES_ONLY];
    }
    if (only) {
        w[0] = w[--n];
    }
    return n;
}

int host_tribute_rules(unsigned int p, int uid)
{
    HostTributeWay w[HOST_TRIBUTE_WAYS];

    return host_tribute_ways(p, uid, w) > 1 || w[0].s != 0;
}

static int host_tribute_fits(const HostTributeWay *w, unsigned int q, int z)
{
    DuelAct a = { 0 };
    HostRef r;

    if (w->s == 0 || !host_filter_set(w->s + 36)) {
        return 1;
    }
    r.p = q;
    r.zone = z;
    r.i = 0;
    r.uid = CARD_UID(duel.players[q & 1].field[z].card);
    a.uid = w->uid;
    return host_uid_fits(&a, r.uid, w->s + 36, w->p);
}

/* There are enough Tributes for way w, and there is a place for the monster then. */
static int host_tribute_ok(unsigned int p, int uid, const HostTributeWay *w)
{
    int free = duel_count_free_monster_zones(p) != 0, n = 0, q, z;

    if (w->need == 0) {
        return free;
    }
    for (q = 0; q < 2; q++) {
        for (z = 0; z < 5; z++) {
            if (duel.players[q].field[z].card.id != 0 && host_can_tribute_for(duel.list[uid].id, p, q, z) && host_tribute_fits(w, q, z)) {
                n += 1 + (duel_double_tribute(p, duel.list[uid].id, q, z) != 0);
                free |= q == (int)(p & 1) && duel_zone_usable(q, z) != 0;
            }
        }
    }
    return free && n >= w->need;
}

unsigned int host_tribute_can(unsigned int p, int uid, int mode, int tribute, unsigned int sum, unsigned int set)
{
    HostTributeWay w[HOST_TRIBUTE_WAYS];
    int n = host_tribute_ways(p, uid, w), i;
    unsigned int r = 0;

    for (i = 0; i < n; i++) {
        if ((mode == 2 && w[i].s == 0) || (mode == 0 && w[i].s != 0)) {
            continue;
        }
        if (tribute != 0 ? tribute == w[i].need && duel_count_free_monster_zones(p) != 0 : host_tribute_ok(p, uid, &w[i])) {
            r |= w[i].s != 0 && w[i].s[HOST_TRIBUTES_NOT_SET] ? sum : sum | set;
        }
    }
    return r;
}

static struct { HostTributeWay w, ways[HOST_MENU_MAX]; int n, asked; } host_tribute;
static int host_tribute_zone(unsigned int q, int z, int i)
{
    return z + i <= 4 && duel_0882926C(q, z, i) != 0 && host_tribute_fits(&host_tribute.w, q, z + i) ? 0x800 : 0;
}

/* 0: which way, 1: the answer, 2: a Tribute, 3: it, 4: it counts as two. */
int host_tribute_step(void)
{
    static const char *const ask[4] = { "Summon it without Tributes?", "Summon it with 1 Tribute?", "Summon it with 2 Tributes?", "Summon it with 3 Tributes?" };
    unsigned int p = duel_summon.player, q;
    int computer = duel_player_type[p] == 1, z, n, i, left;
    HostTributeWay w[HOST_TRIBUTE_WAYS];

    switch (duel_summon.step) {
    case 0:
        duel_summon.n = 0;
        duel_summon.step = 5;
        return 0;
    case 5:
        n = host_tribute_ways(p, duel_summon.uid, w);
        for (i = left = 0; i < n; i++) {
            if (host_tribute_ok(p, duel_summon.uid, &w[i]) && (duel_summon.kind == 0 || w[i].s == 0 || !w[i].s[HOST_TRIBUTES_NOT_SET])) {
                w[left++] = w[i];
            }
        }
        if (left == 0) {
            return -1;
        }
        left = left < HOST_MENU_MAX ? left : HOST_MENU_MAX - 1;
        i = left - 1;
        if (computer) {                            /* the fewest Tributes */
            for (z = 0; z < left; z++) {
                i = w[z].need < w[i].need ? z : i;
            }
        }
        host_tribute.w = w[i];
        host_tribute.asked = left > 1 && !computer;
        if (host_tribute.asked) {
            for (z = 0; z < left; z++) {           /* the usual one last, and then none of them */
                HostTributeWay *one = &host_tribute.ways[z];
                const unsigned short *text;

                *one = w[left - 1 - z];
                text = one->s != 0 ? host_program_text(one->s + 56) : 0;
                host_menu_set(z, text != 0 ? text : host_words(ask[one->need]), 1);
            }
            host_menu_set(left, host_words("Do not Summon it"), 1);
            host_tribute.n = left;
            host_menu_show(left + 1, (int)host_words("Summon it how?"));
        }
        duel_summon.step = 1;
        return 0;
    case 1:
        if (host_tribute.asked) {
            if (duel_w_08919624 >= (unsigned int)host_tribute.n) {
                return -1;
            }
            host_tribute.w = host_tribute.ways[duel_w_08919624];
        }
        if (host_tribute.w.need == 0) {
            return 1;
        }
        duel_summon.step = 2;
        return 0;
    case 2:
        if (computer) {
            duel_0881956C(p, 1, host_tribute_zone);
        } else {
            duel_08835978(host_tribute_zone);
        }
        duel_summon.step = 3;
        return 0;
    case 3:
        if (duel_08835AC0() == 0) {
            duel_host_call(0x29, 0, 0, 0);
            return -1;
        }
        q = duel_w_0891964C;
        z = duel_w_08919650 + duel_w_08919654;
        duel_host_call(0x28, q, z, CARD_UID(duel.players[q & 1].field[z].card));
        duel_summon.locs[duel_summon.n] = (unsigned char)q | (unsigned char)z << 8;
        if (++duel_summon.n >= host_tribute.w.need) {
            return 1;
        }
        duel_summon.step = 2;
        if (duel_double_tribute(p, duel_summon.id, q, z) != 0) {
            if (computer) {
                duel_w_08919624 = 1;
            } else {
                duel_0884AD18(0x124);
            }
            duel_summon.step = 4;
        }
        return 0;
    case 4:
        if (duel_w_08919624 != 0) {
            duel_summon.locs[duel_summon.n] = duel_summon.locs[duel_summon.n - 1];
            if (++duel_summon.n >= host_tribute.w.need) {
                return 1;
            }
        }
        duel_summon.step = 2;
        return 0;
    }
    return -1;
}

/* ---- what a monster can be Tributed or used for: HOST_VERB_USE */
static struct { int by, rite; } host_tribute_ask;                  /* the card that asks for Tributes, the Ritual Monster */

int host_use_ok(unsigned int q, int z, int use, int id)
{
    const unsigned char *s;
    DuelAct a = { 0 };
    int at = 0;

    if (z < 0 || z > 4) {
        return 1;
    }
    a.uid = CARD_UID(duel.players[q & 1].field[z].card);
    while ((s = host_held(q, z, HOST_VERB_USE, &at)) != 0) {
        if (!(s[12] & use)) {
            if (s[13] & HOST_USE_ALONE) {
                return 0;
            }
        } else if (!host_filter_set(s + 36)) {
            if (s[13] & HOST_USE_NEVER) {
                return 0;
            }
        } else if (id != 0 && host_was_fits(&a, 0, id, q, s + 36, q, 0) == (s[13] & HOST_USE_NEVER)) {
            return 0;
        }
    }
    return 1;
}

int host_tribute_by(int id)
{
    int old = host_tribute_ask.by;

    host_tribute_ask.by = id;
    return old;
}

int host_tribute_now(unsigned int q, int z)
{
    return host_use_ok(q, z, HOST_USE_COST, host_tribute_ask.by);
}

int host_tributable_by(int id, unsigned int p, unsigned int q, int z)
{
    return host_tributable(p, q, z) && host_use_ok(q, z, HOST_USE_COST, id);
}

int host_can_tribute_for(int id, unsigned int p, unsigned int q, int z)
{
    return duel_can_tribute(p, q, z) && host_use_ok(q, z, HOST_USE_SUMMON, id);
}

void host_ritual_for(int id)
{
    host_tribute_ask.rite = id;
}

int host_tributable_rite(unsigned int p, unsigned int q, int z)
{
    return host_tributable(p, q, z) && host_use_ok(q, z, HOST_USE_RITUAL, host_tribute_ask.rite);
}

/* Monster q,z counts as two Tributes for monster id of player p, by an effect that says for which. */
int host_two_tributes(unsigned int p, int id, unsigned int q, int z)
{
    DuelSlot *slot = &duel.players[q & 1].field[z];
    DuelAct a = { 0 };
    int k, i;

    if (slot->card.id == 0 || host_card_slot(slot->card.id) < 0 || !SLOT_ACTIVE(slot)) {
        return 0;
    }
    a.uid = CARD_UID(slot->card);
    for (i = 0; i < host_card_effects(field_get_card(q, z)) * HOST_PROGRAM_STEPS; i++) {
        const unsigned char *g = host_card_program_at(field_get_card(q, z), i / HOST_PROGRAM_STEPS);

        k = i % HOST_PROGRAM_STEPS;
        if (g != 0 && g[0] == HOST_WHEN_ALWAYS && k < g[2] && HOST_STEP(g, k)[0] == HOST_VERB_TWO_TRIBUTES &&
            host_was_fits(&a, 0, id, p, HOST_STEP(g, k) + 36, q, 0) && host_holds(q, z, g, HOST_STEP(g, k), q, z)) {
            return 1;
        }
    }
    return 0;
}

/* The monster says itself when it can be Summoned, and it is not then. */
static int host_summon_if(unsigned int p, int id, int what)
{
    DuelAct a = { 0 };
    int i;

    a.id = id;
    a.player = p;
    a.zone = 0xB;
    for (i = 0; i < host_card_effects(id) * HOST_PROGRAM_STEPS; i++) {
        const unsigned char *g = host_card_program_at(id, i / HOST_PROGRAM_STEPS), *s = g != 0 ? HOST_STEP(g, i % HOST_PROGRAM_STEPS) : 0;

        if (g != 0 && g[0] == HOST_WHEN_ALWAYS && i % HOST_PROGRAM_STEPS < g[2] && s[0] == HOST_VERB_SUMMON_IF && (HOST_U16(s + 12) >> what & 1)) {
            if (!host_condition(&a, p, g, 0)) {
                return 1;
            }
        }
    }
    return 0;
}

int host_summon_quiet(unsigned int p, int z)
{
    DuelSlot *s = &duel.players[p & 1].field[z < 0 || z > 4 ? 0 : z];

    if (z < 0 || z > 4 || s->card.id == 0) {
        return 0;
    }
    /* while it would be Summoned it is not active yet (bit 1), but what it says about its Summon holds */
    return host_slot_rule(p, z, HOST_RULE_SUMMON_UNANSWERED) || (s->faceup && !(s->flags >> 5 & 1) &&
        (host_card_rule(s->card.id, HOST_RULE_SUMMON_UNANSWERED) || host_rule_from(p, z, p, z, HOST_WHEN_ALWAYS, HOST_PICK_SELF, HOST_RULE_SUMMON_UNANSWERED)));
}
static int host_quiet_uid;
void host_be_quiet(int uid) { host_quiet_uid = uid; }
int host_quiet(int uid) { return host_quiet_uid != 0 && uid != host_quiet_uid; }


static int ht_plan, ht_asked;
static int ht_better(int key, int first);
#include "host_plan.h"
#include "host_computer.h"
#include "host_think.h"


/* ---- include/host_foils.h: the skin of a card in the duel. The save knows only the cards of this player */
#include "host_foils.h"
#include "host_skins.h"
int host_duel_skin(int id, int uid)
{
    int i, theirs = 0;

    if (uid > 0) {
        theirs = (unsigned int)(uid & 1) != (duel_view_player & 1);
    } else {
        for (i = 1; i < 512; i++) {
            if (duel.list[i].id == (unsigned int)id) {
                if (duel.list[i].owner == (duel_view_player & 1)) {
                    return -1;
                }
                theirs = 1;
            }
        }
    }
    return theirs ? host_skin_of_rarity(card_get_prop6_hi(id)) : -1;
}
#endif
