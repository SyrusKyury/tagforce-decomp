/* Fusion Monsters in the plans of the computer player: which one is near, which card of the deck brings it, and which cards it should keep for it.
   The materials are checked by the game's own code (duel_088A6B5C), so the cards of the player and those that stand for a material count as well.
   Its own deck and extra deck are no secret to it, only the order of the deck is. Included by host_effects.h. */
#ifndef HOST_PLAN_H
#define HOST_PLAN_H
#include "host_observer.h"

static int hc_least(int a, int b);
unsigned int duel_0884C824(void);
DuelCard *duel_0884C7EC(int i);
int duel_08808364(int i);                                      /* it is taken already */

int host_computer_plans_fusion = 3;                            /* bit p: the computer as player p */
static int host_hold;                                          /* + 1: the turn in which it leaves its Fusion Spells alone (host_think.h tries that too) */

/* Card id brings a Fusion Monster from the extra deck. */
static int hp_fuses(int id)
{
    int i, k;

    switch (id) {
    case 0x12E5: case 0x1303: case 0x18FE: case 0x149C: case 0x1A5C: case 0x1920: case 0x1921: case 0x1A7F: case 0x1A7E:
        return 1;                                  /* as duel_088139BC */
    }
    for (i = 0; i < HOST_EFFECTS && host_card_slot(id) >= 0; i++) {
        const unsigned char *g = host_card_program_at(id, i);

        for (k = 0; g != 0 && k < g[2]; k++) {
            if (HOST_STEP(g, k)[0] == HOST_VERB_FUSION) {
                return 1;
            }
        }
    }
    return 0;
}

/* Card id takes cards from the deck to the hand and asks for nothing that hurts: it is used before anything else is decided. */
static int hp_searches(int id)
{
    int i, k;

    switch (id) {
    case 0x12EC: case 0x12CC: case 0x14D0: case 0x1308: case 0x1562: case 0x1A10:        /* Pot of Greed, Graceful Charity, Reinforcement of the Army,
                                                                      Fusion Sage, Toon Table of Contents, E - Emergency Call */
        return 1;
    }
    for (i = 0; i < HOST_EFFECTS && host_card_slot(id) >= 0 && !card_is_monster(id); i++) {
        const unsigned char *g = host_card_program_at(id, i);

        if (g != 0 && g[0] == HOST_WHEN_ACTIVATED && host_costs_n(g) == 0) {
            for (k = 0; k < g[2]; k++) {
                const unsigned char *s = HOST_STEP(g, k);

                if ((s[0] == HOST_VERB_DRAW && s[1] == HOST_SIDE_SELF) || (s[0] == HOST_VERB_TO_HAND && s[1] == HOST_SIDE_SELF && (s[4] & HOST_ZONE_DECK))) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int hp_on(unsigned int p) { return host_computer_plans_fusion >> (p & 1) & 1; }

static int hp_spell(unsigned int p)                            /* a Fusion Spell in its hand or on its field */
{
    const DuelPlayer *d = &duel.players[p & 1];
    int i, n = 0;

    for (i = 0; i < (int)d->n_hand; i++) {
        n += hp_fuses(d->hand[i].id);
    }
    for (i = 5; i < 11; i++) {
        n += d->field[i].card.id != 0 && hp_fuses(d->field[i].card.id);
    }
    return n;
}

/* The ATK of the best Fusion Monster it has the materials of, 0 for none. */
static int hp_best(unsigned int p)
{
    const DuelPlayer *d = &duel.players[p & 1];
    int i, k, atk, best = 0;

    for (i = 0; i < (int)d->n_18; i++) {
        int id = d->zone_c[i].id;

        for (k = 0; k < i && d->zone_c[k].id != id; k++) {
        }
        atk = card_get_atk(id);
        atk = atk < 1 ? 1 : atk;
        if (k == i && atk > best && duel_088A6B5C(p & 1, id)) {
            best = atk;
        }
    }
    return best;
}

/* The same if it had these cards in its hand too. */
static int hp_best_with(unsigned int p, const DuelCard *a, const DuelCard *b)
{
    DuelPlayer *d = &duel.players[p & 1];
    int n = d->n_hand, best, room = (int)(sizeof d->hand / sizeof d->hand[0]);
    DuelCard one, two;

    if (n + 2 > room) {
        return 0;
    }
    one = d->hand[n];
    two = d->hand[n + 1];
    d->hand[d->n_hand++] = *a;
    if (b != 0) {
        d->hand[d->n_hand++] = *b;
    }
    best = hp_best(p);
    d->n_hand = n;
    d->hand[n] = one;
    d->hand[n + 1] = two;
    return best;
}

/* How good card c would be in the hand, more than the cards that are there: a Fusion Monster at once, or with one more card of the deck; else its own ATK. */
static int hp_gain(unsigned int p, const DuelCard *c)
{
    const DuelPlayer *d = &duel.players[p & 1];
    int spell = hp_spell(p), have = hp_best(p), with, i, k, sum = 0, own = 0, held = 0;

    if ((card_get_attribute(c->id) & ~1) == 2) {
        return 0;                                  /* a Fusion Monster goes to the extra deck, not to the hand */
    }
    if (hp_fuses(c->id)) {
        return spell != 0 ? 0 : have != 0 ? 1500 + have : 300;
    }
    for (i = 0; i < (int)d->n_hand; i++) {
        held += d->hand[i].id == c->id;
    }
    if (card_is_monster(c->id)) {
        own = card_get_atk(c->id);
        own = own < 0 ? 0 : card_get_level(c->id) > 4 ? own / 10 : own / 4;      /* it can be Summoned */
    }
    own = held ? own / 2 : own;
    with = hp_best_with(p, c, 0);
    if (with > have) {
        return own + (spell ? 1500 : 700) + with - have;
    }
    if (host_thinking) {                           /* two cards ahead: only for the real choice */
        return own;
    }
    for (i = 0; i < (int)d->n_d; i++) {
        int n = 0;

        for (k = 0; k < (int)d->n_d; k++) {
            n += d->zone_d[k].id == d->zone_d[i].id;
            if (k < i && d->zone_d[k].id == d->zone_d[i].id) {
                n = 0;
                break;
            }
        }
        if (n > 0 && d->zone_d[i].id != c->id && hp_best_with(p, c, &d->zone_d[i]) > hp_best_with(p, &d->zone_d[i], 0)) {
            sum += n;
        }
    }
    return own + hc_least(sum, 9) * (spell ? 80 : 40);
}

/* One of the game's list of cards that come from its own deck or Graveyard to the hand of the computer: which. -1: as without this. */
int host_plan_card(unsigned int p, int id)
{
    int i, n = duel_0884C824(), best = -1, most = 0, extra = duel.players[p & 1].n_18;

    if (duel_player_type[p & 1] != 1 || !host_computer_tries || !(host_computer_thinks >> (p & 1) & 1) || !hp_on(p) || extra == 0) {
        return -1;
    }
    switch (id) {
    case 0x1A10: case 0x14D0: case 0x14D2: case 0x18F7: case 0x191F: case 0x17F1:      /* E - Emergency Call, Reinforcement of the Army, The Warrior Returning Alive,
                                                                      Wroughtweiler, Fusion Recovery, Dark Factory of Mass Production */
        break;
    default:
        return -1;
    }
    for (i = 0; i < n; i++) {
        if (!duel_08808364(i)) {
            int gain = hp_gain(p, duel_0884C7EC(i)) + 1;

            if (gain > most) {
                most = gain;
                best = i;
            }
        }
    }
    return best;
}

/* King of the Swamp gives itself up for Polymerization: only when there is none, and what is left can be fused. */
static int hp_swamp(const DuelAct *a)
{
    DuelPlayer *d = &duel.players[a->player & 1];
    int i, n = d->n_hand, best, k = 0;
    DuelCard gone;

    if (hp_spell(a->player)) {
        return 1;
    }
    for (i = 0; i < n && CARD_UID(d->hand[i]) != a->uid; i++) {
    }
    if (i == n) {
        return 0;
    }
    gone = d->hand[i];
    d->hand[i] = d->hand[n - 1];
    d->n_hand--;
    best = hp_best(a->player);
    d->n_hand++;
    d->hand[i] = gone;
    if (best != 0) {
        return 0;
    }
    for (i = 0; i < (int)d->n_d; i++) {            /* nothing to fuse yet, but there are more ways to it with the Spell in the hand: other ones like it, and searches */
        k += d->zone_d[i].id == a->id || hp_searches(d->zone_d[i].id);
    }
    for (i = 0; i < n; i++) {
        k += CARD_UID(d->hand[i]) != a->uid && (d->hand[i].id == a->id || hp_searches(d->hand[i].id));
    }
    return k < 3;
}

/* The computer leaves card a alone for now. */
int host_plan_refuses(void *act)
{
    const DuelAct *a = act;

    if (duel_player_type[a->player & 1] != 1 || !host_computer_tries || !(host_computer_thinks >> (a->player & 1) & 1) || !hp_on(a->player)) {
        return 0;
    }
    if (host_hold == (int)duel.turn + 1 && duel.turn_player == a->player && hp_fuses(a->id)) {
        return 1;
    }
    return a->id == 0x179C && a->zone == 0xB && hp_swamp(a);
}
#endif
