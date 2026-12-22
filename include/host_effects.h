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

static unsigned int host_effect_of(DuelAct *a)
{
    return host_card_effect(a->id, a->b3_4 == 3 ? HOST_MOMENT_MANUAL : a->kind);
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
    return HOST_EFFECT_ACTION(e) >= HOST_ACTION_DESTROY_ONE;
}

/* what can be chosen: a monster of the opponent, or a face-up one of the player to make it stronger */
static int host_effect_target(DuelAct *a, unsigned int p, int z)
{
    int own = p == host_effect_owner(a);

    if (z > 4 || duel_act_can_target(a, p, z) == 0) {
        return 0;
    }
    return HOST_EFFECT_ACTION(host_effect_of(a)) >= HOST_ACTION_BOOST_ATK ? own && duel.players[p & 1].field[z].faceup : !own;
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
    if (HOST_EFFECT_ACTION(e) == HOST_ACTION_DESTROY_ALL) {
        return host_effect_monsters(a, 1 - p) != 0;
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

/* the target is chosen, and the turn's use is spent, when it is activated: a negated effect is used up too */
static int host_effect_use(DuelAct *a, int b)
{
    if (host_effect_targeted(host_effect_of(a)) && duel_088AA1C0(a, b) == 0) {
        return 0;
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
