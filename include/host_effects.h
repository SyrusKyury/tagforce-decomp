/* Effects of the player's own cards in the game's duel. Only for the port; included once, by src/libduel_eng/card_desc.c, after
   DuelCardDesc.

   A card of the game has its handlers in tables sorted by number. A card of the player has up to two words (platform/pc/cards.c) that
   say when, what and how much, and one set of handlers here reads them. Everything a handler does goes through the functions the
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

int host_slot_rule(unsigned int p, int z, int action)
{
    DuelSlot *s = &duel.players[p & 1].field[z];
    int i;

    if (z > 4 || host_card_slot(s->card.id) < 0 || !SLOT_ACTIVE(s)) {
        return 0;
    }
    for (i = 0; i < HOST_EFFECTS; i++) {
        if (HOST_EFFECT_ACTION(host_card_effect_at(s->card.id, i)) == action) {
            return 1;
        }
    }
    return 0;
}

/* The cards of p that can be chosen: HOST_LIST_REVIVE, or the monsters of the deck up to a level. */
#define HOST_LIST_REVIVE 0x100
void host_effect_list(unsigned int p, int what)
{
    unsigned int i;

    if (what == HOST_LIST_REVIVE) {
        for (i = 0; i < duel.players[p & 1].n_grave; i++) {
            if (card_is_monster(duel.players[p & 1].grave[i].id) && duel_grave_card_usable(p, p, i)) {
                duel_088BFC64(p, 0xE, i);
            }
        }
        return;
    }
    for (i = 0; i < (unsigned int)duel.players[p & 1].n_d; i++) {
        int id = duel.players[p & 1].zone_d[i].id;

        if (card_is_monster(id) && card_get_level(id) <= what) {
            duel_088BFC64(p, 0xD, i);
        }
    }
}

static int host_effect_moment(DuelAct *a)
{
    return a->b3_4 == 3 ? HOST_MOMENT_MANUAL : a->kind;
}

static unsigned int host_effect_of(DuelAct *a)
{
    return host_card_effect(a->id, host_effect_moment(a));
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
    return own && duel.players[p & 1].field[z].faceup &&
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
        return duel_hand_can_discard(p, HOST_COST_AMOUNT(c), -1, 0, 0);
    case HOST_COST_TRIBUTE:
        return duel_tributable(p, a->player, a->zone);
    }
    return 1;
}

static int host_effect_cond(DuelAct *a, int b)
{
    unsigned int e = host_effect_of(a);
    unsigned int p = host_effect_owner(a);

    if (e == 0) {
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
        return duel_phase_ok2(p) != 0 && duel_088BFFD8(p, a->id, HOST_LIST_REVIVE) != 0 &&
               (duel_count_free_monster_zones(p) != 0 || HOST_COST_KIND(host_card_cost(a->id, host_effect_moment(a))) == HOST_COST_TRIBUTE);
    case HOST_ACTION_SEARCH:
        return duel_088BFFD8(p, a->id, HOST_EFFECT_AMOUNT(e)) != 0;
    }
    if (host_effect_targeted(e)) {
        return 1;                                  /* the engine counts what can be chosen */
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
        duel_0884C588(p, 6, a->id, HOST_LIST_REVIVE);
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
static int host_effect_search(DuelAct *a, unsigned int p, int level)
{
    switch (duel_step) {
    case 0x80:
        if (duel_088BFF78(p, a->id, level) == 0) {
            return 0;
        }
        duel_0884ACD8(p, 0x5E);
        return 0x7F;
    case 0x7F:
        duel_0884C588(p, 6, a->id, level);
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

static int host_effect_resolve(DuelAct *a, int b)
{
    unsigned int e = host_effect_of(a);
    unsigned int p = host_effect_owner(a);
    int n = host_effect_amount(e, p);              /* counted now: the field may have changed since the activation */
    unsigned int at;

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
        return host_effect_search(a, p, HOST_EFFECT_AMOUNT(e));
    }
    return 0;
}

static DuelCardDesc *host_effect_desc(DuelAct *a)
{
    /* with a filter for targets the engine wants at least one before it activates the effect */
    static DuelCardDesc plain = { 0, host_effect_resolve, 0, host_effect_cond, host_effect_ask, host_effect_use };
    static DuelCardDesc targeted = { 0, host_effect_resolve, host_effect_target, host_effect_cond, host_effect_ask, host_effect_use };
    unsigned int e = a->b3_4 != 0 ? host_effect_of(a) : 0;       /* 1 on the field, 2 where it went, 3 by hand; 0 activates a Spell or Trap */

    return e == 0 ? 0 : host_effect_targeted(e) ? &targeted : &plain;
}

#endif
