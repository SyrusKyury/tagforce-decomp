/* The computer player tries its moves before it makes one: the duel is copied, a move is made and the rest of the turn is played by the game's own code,
   what came of it is judged, and the duel is put back. The best move is made. Works for every card, because the cards' own code runs.
   Included by host_effects.h.

   What it may not know is not in the trial: the decks are shuffled, the opponent does not answer, and his face-down monsters are common ones. */
#ifndef HOST_THINK_H
#define HOST_THINK_H
#include "host_observer.h"

int host_computer_thinks = 3;                                  /* bit p: the computer as player p */
int host_think_guesses = 15;                                   /* bit p: in the trials the opponent has monsters in his hand; bit p + 2: the game says which ones are Set. A test turns it off */
int host_think_dry;                                            /* for a test: it tries, and then does nothing of it */
int host_thinking;                                             /* a trial is running: nothing is shown, nobody answers for the opponent */
int host_think_tries, host_think_left;                         /* how many trials were made; how many this turn still has */
int ht_w[11] = { 900, 800, 500, 60, 1700, 70, 40, 20, 3, 60, 200 };      /* a card in the hand, a Spell or Trap, a monster, % of its ATK, an attacker from the hand, % of a monster that can be beaten, % of a loss, % of LP over 2000, other choices, % of his next turn,
                                                                  what a Fusion Summon has to be worth more than waiting: it costs three cards for one */
#define HT_TIME 700                                            /* milliseconds for a move: after that the best one so far is made */
#define HT_TURN 160                                            /* trials in a turn */
#define HT_STEPS 3000                                          /* a trial that takes longer is given up */
#define HT_MOVES 40
#define HT_LUCK 4                                              /* orders of the cards that are tried when everything loses */
#define HT_NOT_TRIED (-3000000)                                /* there was no time for it */

/* From the host: the memory of the duel, part i; 0 after the last. */
int host_duel_memory(int i, void **at, unsigned int *size);
unsigned int host_duel_clock(void);                            /* milliseconds; it stops at 0 in the tests, which have to come out the same */
void *host_duel_copy(int i, unsigned int size);                /* room for a copy of part i, outside of that memory */

int duel_req_088D557C(void);
int duel_0884D72C(void);
int duel_088042D4(unsigned int p, int h, int a);               /* the game: Summons monster h of the hand; a: Set */
int duel_088066D0(unsigned int p);                             /* it can still Summon */
int duel_08827D98(unsigned int p, int uid);
int duel_can_special_summon(unsigned int p);
int duel_can_activate(unsigned int p);
int duel_08805DA4(unsigned int p, int id, int set, int tribute);      /* the game: 0 this monster is Summoned in attack position for what it does, 1 it is Set, -1 its ATK and DEF decide */
int duel_monster_can_act(unsigned int p, int z);
extern int duel_ai_main_step, duel_ai_phase;
extern unsigned int duel_089195C8;                             /* the duel's chance */
extern void (*duel_host_cb)(void);
extern int duel_host_args[4], duel_w_08917DC4, duel_w_089195EC;       /* the last one: a duel over the network */

static int ht_eager;                                           /* in this trial whatever can be used is used, once: a monster is Summoned for its effect */
typedef struct { int kind, z, i, arg; } HtMove;                /* 0 as the game would; 1 Summon hand card i, arg: Set; 2 use card i at z; 3 as the game would, without its Fusion Spells in this turn */

/* Other choices for the questions of one move: plan 0 is what the game or host_computer.h would choose, each other one is a different mix. A plan says the
   same for the same cards, whatever their order, so the real move does what its trial did. */
static int ht_plan, ht_asked;
static int ht_least;
static int ht_better(int key, int first)
{
    unsigned int h = ((unsigned int)key * 2654435761u ^ (unsigned int)ht_plan * 40503u ^ (unsigned int)ht_asked * 69069u) * 16777619u;
    int v = (h ^ h >> 15) & 0x7FFFFFFF;

    if (first || v < ht_least) {
        ht_least = v;
        return 1;
    }
    return 0;
}

/* A zone of mask (bit z, + 16 for the second player), player | zone << 8, or -1: as without a plan. */
int host_think_zone(unsigned int mask)
{
    int i, found = -1;

    for (i = 0; ht_plan != 0 && i < 32; i++) {
        if (mask >> i & 1 && ht_better(i + 1, found < 0)) {
            found = i >> 4 | (i & 15) << 8;
        }
    }
    ht_asked++;
    return found;
}

/* An entry of the game's list of cards, or -1. */
unsigned int duel_0884C824(void);
DuelCard *duel_0884C7EC(int i);
int duel_08808364(int i);                                      /* it is taken already */
int host_think_card(void)
{
    int i, found = -1;

    for (i = 0; ht_plan != 0 && i < (int)duel_0884C824(); i++) {
        if (!duel_08808364(i) && ht_better(duel_0884C7EC(i)->id + 64, found < 0)) {
            found = i;
        }
    }
    ht_asked++;
    return found;
}

static int ht_can(void)                                        /* this host can copy the duel */
{
    void *at;
    unsigned int size;
    int i;

    for (i = 0; host_duel_memory(i, &at, &size); i++) {
        if (host_duel_copy(i, size) == 0) {
            return 0;
        }
    }
    return i > 0;
}

static void ht_copy(int back)
{
    void *at, *copy;
    unsigned int size;
    int i;

    for (i = 0; host_duel_memory(i, &at, &size); i++) {
        copy = host_duel_copy(i, size);
        memcpy(back ? at : copy, back ? copy : at, size);
    }
}

static void ht_answer(void)                                    /* the game asks its player something in a trial */
{
    extern int duel_w_08919624;

    if (duel_host_args[0] == 0x31 || duel_host_args[0] == 0x32) {
        duel_w_08919624 = 1;
    }
}

static int ht_for;                                             /* + 1: the player who thinks */
int host_think_hides(unsigned int p) { return host_thinking && ht_for != (int)(p & 1) + 1; }

static unsigned int ht_seed;
static int ht_roll(int n)
{
    ht_seed = ht_seed * 1103515245u + 12345u;
    return n > 0 ? (int)((ht_seed >> 16) % (unsigned int)n) : 0;
}

static int ht_game_sets(unsigned int p) { return host_think_guesses >> ((p & 1) + 2) & 1; }
static int ht_guesses(unsigned int p) { return (host_think_guesses >> (p & 1) & 1) && host_common_attacker() != 0; }
static void ht_forget(unsigned int p)                          /* what player p does not know becomes something else */
{
    int q, i, k;

    for (q = 0; q < 2; q++) {
        DuelPlayer *d = &duel.players[q];

        for (i = (int)d->n_d - 1; i > 0; i--) {
            DuelCard c = d->zone_d[i];

            k = ht_roll(i + 1);
            d->zone_d[i] = d->zone_d[k];
            d->zone_d[k] = c;
        }
    }
    for (i = 0; i < 5; i++) {
        DuelSlot *s = &duel.players[1 - (p & 1)].field[i];

        if (s->card.id != 0 && s->faceup == 0 && !(s->flags >> 7 & 1) && host_common_monster() != 0) {     /* bit 7: it has been seen */
            duel.list[CARD_UID(s->card)].id = s->card.id = host_common_monster();
        }
    }
    for (i = 0; i < (int)duel.players[1 - (p & 1)].n_hand && ht_guesses(p); i++) {      /* his hand: monsters one usually has. He plays one a turn */
        DuelCard *c = &duel.players[1 - (p & 1)].hand[i];

        duel.list[CARD_UID(*c)].id = c->id = host_common_attacker();
    }
    duel_089195C8 = ht_seed;
    duel_player_type[1 - (p & 1)] = 1;
}

static int ht_stat(unsigned int p, int z, int def)             /* as the one who thinks knows it */
{
    DuelStats st;

    if (!duel.players[p & 1].field[z].faceup) {
        return def ? 1200 : 1000;
    }
    duel_field_stats(p, z, &st);
    return def ? st.def : st.atk + host_battle_grows(p, z);
}

/* How good this is for player p at the end of its turn, in points. */
static int ht_worth(unsigned int p, int after, int held)       /* after: he has had his turn, held: with that many cards more */
{
    unsigned int q = 1 - (p & 1), s;
    int z, i, k, sum = 0, threat[6], n = 0, loss = 0;

    p &= 1;
    if (duel.players[q].lp <= 0) {
        return 1000000;
    }
    if (duel.players[p].lp <= 0) {
        return -1000000;
    }
    for (s = 0; s < 2; s++) {
        unsigned int w = s ? q : p;
        const DuelPlayer *d = &duel.players[w];
        int v = 0, life = d->lp;

        v += (life < 2000 ? life : 2000) * 6 / 10 + (life > 2000 ? life - 2000 : 0) * ht_w[7] / 100;
        v += ht_w[0] * (int)hc_least(d->n_hand + (s ? held : 0), 6);
        for (z = 5; z < 11; z++) {
            v += d->field[z].card.id != 0 ? ht_w[1] : 0;
        }
        for (z = 0; z < 5; z++) {
            if (d->field[z].card.id != 0) {
                int a = w == q ? ht_stat(w, z, 0) : 0, f = 0;

                if (w == p) {
                    DuelStats st;
                    unsigned int up = d->field[z].faceup;

                    duel.players[p].field[z].faceup = 1;
                    duel_field_stats(p, z, &st);
                    duel.players[p].field[z].faceup = up;
                    a = st.atk;
                    f = st.def;
                } else {
                    f = ht_stat(w, z, 1);
                }
                v += ht_w[2] + (a > f ? a : (a + f) / 2) * ht_w[3] / 100 + (w == q && host_battle_beats(p, z) < 0 ? 800 : 0);
            }
        }
        for (i = k = 0; !s && i < (int)d->n_hand; i++) {       /* a second Fusion Spell waits for the first one: it is not a whole card */
            k += hp_fuses(d->hand[i].id);
        }
        v -= k > 1 && ht_game_sets(p) ? (k - 1) * 700 : 0;
        if (!s && hp_on(p) && d->n_18 != 0 && d->n_hand > 0) {     /* the parts of a Fusion Monster are worth more together */
            v += hp_best(p) != 0 ? hp_spell(p) ? 250 : 80 : 0;
        }
        sum += s ? -v : v;
    }
    for (z = 0; z < 5 && !after; z++) {            /* what can attack next */
        if (duel.players[q].field[z].card.id != 0 && duel.players[q].field[z].faceup) {
            threat[n++] = ht_stat(q, z, 0);
        }
    }
    if (!after && duel.players[q].n_hand > 0 && n < 5) {
        threat[n++] = ht_w[4];                        /* and one from the hand */
    }
    for (i = 0; i < n; i++) {
        for (k = i + 1; k < n; k++) {
            if (threat[k] > threat[i]) {
                int t = threat[i];

                threat[i] = threat[k];
                threat[k] = t;
            }
        }
    }
    {
        int hit[5] = { 0 }, left = 0, best, most, face, life = duel.players[p].lp;

        for (z = 0; z < 5; z++) {
            left += duel.players[p].field[z].card.id != 0;
        }
        for (i = 0; i < n; i++) {
            best = -1;
            most = 0;
            if (left == 0) {
                loss += threat[i];
                continue;
            }
            for (z = 0; z < 5; z++) {
                DuelSlot *d = &duel.players[p].field[z];
                DuelStats st;
                unsigned int up = d->faceup;
                int g, wall;

                if (d->card.id == 0 || hit[z]) {
                    continue;
                }
                d->faceup = 1;
                duel_field_stats(p, z, &st);
                d->faceup = up;
                face = d->pos == 0;                /* in attack position */
                wall = face ? st.atk : st.def;
                if (threat[i] <= wall) {
                    continue;
                }
                g = ht_w[2] + (st.atk > st.def ? st.atk : (st.atk + st.def) / 2) * ht_w[3] / 100 + (face ? threat[i] - wall : 0);
                if (g > most) {
                    most = g;
                    best = z;
                }
            }
            if (best >= 0) {
                DuelStats st;

                hit[best] = 1;
                left--;
                duel_field_stats(p, best, &st);
                sum -= (ht_w[2] + (st.atk > st.def ? st.atk : (st.atk + st.def) / 2) * ht_w[3] / 100) * ht_w[5] / 100;
                if (duel.players[p].field[best].pos == 0) {
                    loss += threat[i] - st.atk;
                }
            }
        }
        if (loss >= life) {
            sum -= 6000;
        } else {
            sum -= loss * ht_w[6] / 100;
        }
    }
    return sum;
}

static int ht_moves(unsigned int p, HtMove *m)
{
    DuelPlayer *pl = &duel.players[p & 1];
    int i, k, n = 1;

    memset(m, 0, 2 * sizeof *m);
    if (hp_on(p) && hp_spell(p) && hp_best(p) && (!ht_game_sets(p) || hp_spell(p) == 1 || hc_strongest(p, 1 - (p & 1)) >= hp_best(p))) {      /* with a second Fusion Spell there is nothing to wait for, as the game thinks */
        m[n++].kind = 3;
    }
    if (duel_088066D0(p) != 0 && !(pl->flags >> 17 & 1)) {
        for (i = 0; i < (int)pl->n_hand && n < HT_MOVES - 2; i++) {
            unsigned int can;

            for (k = 0; k < i && pl->hand[k].id != pl->hand[i].id; k++) {
            }
            if (k < i || !card_is_monster(pl->hand[i].id)) {      /* another one of the same is the same move */
                continue;
            }
            can = duel_08827D98(p, CARD_UID(pl->hand[i]));
            /* the game knows monsters that have to be Set. Where it only compares ATK and DEF it is too careful: both positions are tried */
            k = ht_game_sets(p) && (can & 0x40) && duel_08805DA4(p, pl->hand[i].id, 0, 0) == 1 && !host_battle_wins_with(p, pl->hand[i].id);
            if ((can & 0x10) && !k) {
                m[n].kind = 1; m[n].i = i; m[n].arg = 0; m[n++].z = 0xB;
            }
            if (can & 0x40) {
                m[n].kind = 1; m[n].i = i; m[n].arg = 1; m[n++].z = 0xB;
            }
        }
    }
    for (i = 0; i < 11 + (int)pl->n_hand && n < HT_MOVES; i++) {
        DuelAct t = { 0 };

        t.id = i < 11 ? pl->field[i].card.id : pl->hand[i - 11].id;
        for (k = 11; k < i && pl->hand[k - 11].id != t.id; k++) {
        }
        if (i > 11 && k < i) {
            continue;
        }
        if (t.id == 0 || (host_card_slot(t.id) >= 0 && hc_used_up(t.id)) || (i < 11 && ((pl->field[i].flags >> 5 & 1) || (pl->field[i].flags >> 1 & 1))) || (i >= 11 && duel_0880AFC4(p) == 0)) {
            continue;
        }
        t.player = p;
        t.zone = i < 11 ? i : 0xB;
        t.uid = i < 11 ? CARD_UID(pl->field[i].card) : CARD_UID(pl->hand[i - 11]);
        if ((i < 11 && pl->field[i].faceup != 0 ? duel_0886981C(&t, 0) : duel_08869ACC(&t, 0)) == 0 || duel_ai_0882054C(&t) != 0) {
            continue;
        }
        if (!card_is_monster(t.id) && card_get_type(t.id) == 0x17 && i < 11 && pl->field[i].faceup == 0) {
            continue;
        }
        m[n].kind = 2; m[n].z = t.zone; m[n].arg = 0; m[n++].i = i < 11 ? 0 : i - 11;
    }
    return n;
}

static int ht_make(unsigned int p, const HtMove *m)            /* 0: it is not done after all */
{
    if (m->kind == 3) {
        host_hold = duel.turn + 1;
        return 1;
    }
    if (m->kind == 1) {
        return duel_088042D4(p, m->i, m->arg) >= 0;
    }
    if (m->kind == 2) {
        DuelPlayer *pl = &duel.players[p & 1];

        if (hc_used.turn == duel.turn && hc_used.n < HC_USES) {
            hc_used.ids[hc_used.n++] = m->z == 0xB ? pl->hand[m->i].id : pl->field[m->z].card.id;
        }
        duel_ai_player = p;
        duel_08835F34(p, m->z, m->i, 3);
        duel_w_0891963C = 1;
    }
    return 1;
}

static int ht_try(unsigned int p, const HtMove *m, int eager, int plan)             /* the duel as it is now is in the copy */
{
    unsigned int t = duel.turn;
    int k, w;

    host_thinking = 1;
    host_hold = 0;
    ht_for = (int)(p & 1) + 1;
    ht_eager = eager;
    ht_plan = plan;
    ht_asked = 0;
    duel_host_cb = ht_answer;
    ht_forget(p);
    if (!ht_make(p, m)) {
        w = -2000000;
    } else {
        for (k = 0; k < HT_STEPS && duel.turn == t; k++) {
            if (duel_req_088D557C() == 0 && duel_0884D72C() != 0) {
                break;
            }
        }
        w = k == HT_STEPS ? -1500000 : ht_worth(p, 0, 0);
        if (ht_w[9] != 0 && k < HT_STEPS && duel_w_08917DC4 == 0) {            /* what he does with what can be seen of him, and the card he draws */
            DuelPlayer *his = &duel.players[1 - (p & 1)];
            int held = ht_guesses(p) ? 0 : his->n_hand, set = 0, z;

            t = duel.turn;
            his->n_hand = held != 0 ? 0 : his->n_hand;
            for (z = 5; z < 11; z++) {                 /* nor does his turn know them */
                if (his->field[z].card.id != 0 && his->field[z].faceup == 0) {
                    his->field[z].card.id = 0;
                    set++;
                }
            }
            ht_eager = 0;
            for (k = 0; k < HT_STEPS && duel.turn == t; k++) {
                if (duel_req_088D557C() == 0 && duel_0884D72C() != 0) {
                    break;
                }
            }
            w = (w * (100 - ht_w[9]) + (ht_worth(p, 1, held) - ht_w[1] * set) * ht_w[9]) / 100;
        }
        if (duel_w_08917DC4 != 0) {
            const int *mine = duel.players[p & 1].unk20, *his = duel.players[1 - (p & 1)].unk20;

            w = mine[3] != 0 && his[3] == 0 ? 1000000 : mine[3] == 0 && his[3] != 0 ? -1000000 : 0;
        }
    }
    ht_copy(1);
    host_hold = 0;
    return w;
}

static unsigned int ht_look(unsigned int p)                    /* what the last decision was about */
{
    unsigned int h = duel.turn * 31 + duel.phase, i, q;

    for (q = 0; q < 2; q++) {
        const DuelPlayer *d = &duel.players[q];

        h = (h * 16777619u ^ d->n_hand) * 16777619u ^ d->lp ^ d->n_grave << 8;
        for (i = 0; i < 11; i++) {
            h = (h ^ d->field[i].card.id ^ d->field[i].faceup << 14 ^ d->field[i].pos << 15) * 16777619u;
        }
    }
    return h;
}

/* ---- a card that answers in the turn of the opponent, a Trap: the rest of his turn is played with it and without it */
int host_computer_answers_well = 3;                            /* bit p: the computer as player p */
static struct { unsigned int seen; int refused; } ht_reply;
static int ht_holds;                                           /* in this trial the card with that uid is not used */

/* The cards of p; what has cost more than one card, a Tribute or a Fusion Summon, counts twice. A Token is none. */
static int ht_cards(unsigned int p)
{
    const DuelPlayer *d = &duel.players[p & 1];
    int z, n = d->n_hand;

    for (z = 0; z < 11; z++) {
        int id = d->field[z].card.id;

        n += id != 0 && !host_is_token(id) ? 1 + (z < 5 && d->field[z].faceup != 0 && (card_get_level(id) > 4 || (card_get_attribute(id) & ~1) == 2)) : 0;
    }
    return n;
}

/* Card id can take more than one card at once: it is worth waiting for. */
static int ht_hits_many(int id)
{
    int i, k;

    switch (id) {
    case 0x13FA: case 0x10F6: case 0x10F7: case 0x131B: case 0x1317: case 0x16E2:      /* Torrential Tribute, Dark Hole, Raigeki, Heavy Storm, Mirror Force, Dark Mirror Force */
        return 1;
    }
    for (i = 0; i < HOST_EFFECTS && host_card_slot(id) >= 0; i++) {
        const unsigned char *g = host_card_program_at(id, i);

        for (k = 0; g != 0 && k < g[2]; k++) {
            const unsigned char *s = HOST_STEP(g, k);

            if (s[2] == HOST_PICK_ALL && (s[4] & HOST_ZONE_MONSTER) && (s[0] == HOST_VERB_DESTROY || s[0] == HOST_VERB_BANISH || s[0] == HOST_VERB_SEND || s[0] == HOST_VERB_TO_HAND || s[0] == HOST_VERB_TO_DECK)) {
                return 1;
            }
        }
    }
    return 0;
}

/* A card that destroys all monsters is worth it when he loses one card more than p does with it: what has cost him more counts twice, one that gives him something when it
   goes to the Graveyard not at all. And when what he has now could be the end. */
static int ht_pays(unsigned int p)
{
    unsigned int q = 1 - (p & 1);
    int z, his = 0, mine = 1, atk = 0;

    p &= 1;
    for (z = 0; z < 5; z++) {
        const DuelSlot *s = &duel.players[q].field[z];
        DuelStats st;

        mine += duel.players[p].field[z].card.id != 0 && !host_is_token(duel.players[p].field[z].card.id);
        if (s->card.id == 0) {
            continue;
        }
        if (s->faceup) {
            duel_field_stats(q, z, &st);
            atk += s->pos == 0 ? st.atk : 0;
        }
        his += host_is_token(s->card.id) || host_battle_gives(q, z) ? 0 : 1 + (s->faceup && (card_get_level(s->card.id) > 4 || (card_get_attribute(s->card.id) & ~1) == 2));
    }
    return his > mine || atk >= duel.players[p].lp;
}

typedef struct { int worth, cards, lp; } HtEnd;
static int ht_rest(unsigned int p, int holds, unsigned int seed, HtEnd *e)      /* the rest of his turn; 0: it does not come to an end */
{
    static const signed char at[] = { 0, 0, 1, 3, 7, 9 };
    unsigned int t = duel.turn;
    int k;

    host_thinking = 1;
    ht_for = (int)(p & 1) + 1;
    ht_eager = ht_plan = ht_asked = 0;
    ht_holds = holds;
    ht_seed = seed;
    duel_host_cb = ht_answer;
    if (duel_player_type[1 - (p & 1)] != 1) {      /* the person's turn goes on as one of the computer, from this phase */
        duel_ai_phase = duel.phase < 6 ? at[duel.phase] : 9;
        duel_ai_main_step = duel.phase == 3 ? 2 : 0;
    }
    ht_forget(p);
    for (k = 0; k < HT_STEPS && duel.turn == t; k++) {
        if (duel_req_088D557C() == 0 && duel_0884D72C() != 0) {
            break;
        }
    }
    if (duel_w_08917DC4 != 0) {
        const int *mine = duel.players[p & 1].unk20, *his = duel.players[1 - (p & 1)].unk20;

        e->worth = mine[3] != 0 && his[3] == 0 ? 1000000 : mine[3] == 0 && his[3] != 0 ? -1000000 : 0;
    } else {
        e->worth = ht_worth(p, 1, 0);
    }
    e->cards = ht_cards(p) - ht_cards(1 - p);
    e->lp = duel.players[p & 1].lp;
    ht_holds = 0;
    ht_copy(1);
    return k < HT_STEPS;
}

/* The computer is about to answer with card a: 1 when it keeps it. It answers when it wins cards with it, when it would lose the duel or most of its life points without
   it, and when an attack costs it as much. One that takes several cards at once waits until it wins at least one. */
int host_answer_refused(void *act)
{
    const DuelAct *a = act;
    unsigned int p = a->player & 1, look, seed;
    int i, n = 0, gain = 0, better = 0, need, uid = a->uid;
    HtEnd with, without;

    if (host_thinking) {
        return ht_holds != 0 && ht_holds == uid;
    }
    if (!host_computer_tries) {
        return duel_player_type[p] == 1 && ht_hits_many(a->id) && duel.turn_player != p && !card_is_monster(a->id) && duel.phase != 3 && !ht_pays(p);
    }
    if (duel.turn_player == p || duel_w_089195EC != 0 || duel_player_type[p] != 1 || !(host_computer_answers_well >> p & 1) || !(host_computer_thinks >> p & 1) || a->zone == 0xB || card_is_monster(a->id) || !ht_can()) {
        return 0;
    }
    look = ((ht_look(p) * 16777619u ^ uid) * 16777619u ^ duel_chain.len ^ duel_special.uid << 4) | 1;
    if (ht_reply.seen == look) {
        return ht_reply.refused;
    }
    seed = duel_089195C8 ^ duel.turn * 2654435761u;
    ht_copy(0);
    for (i = 0; i < 3; i++) {                      /* three orders of the cards that come */
        if (!ht_rest(p, 0, seed + i * 7919u, &with) || !ht_rest(p, uid, seed + i * 7919u, &without)) {
            continue;
        }
        n++;
        gain += with.cards - without.cards;
        better += with.worth - without.worth;
        if (without.worth <= -900000 || (without.lp < 2000 && with.lp - without.lp >= 1000)) {
            better += 1000000;                     /* life or death */
            gain += 100;
        }
    }
    need = ht_hits_many(a->id) && duel.phase != 3 ? n : 0;
    ht_reply.seen = look;
    ht_reply.refused = n != 0 && (gain < need || better < -300 * n);
    return ht_reply.refused;
}

static int ht_turn;                                            /* + 1 */
static unsigned int ht_seen;
void host_think_starts(void)                                   /* a new duel */
{
    ht_turn = 0;
    ht_seen = 0;
    ht_reply.seen = 0;
}

/* The computer has nothing under way in its Main Phase. 1 when it has made a move of its own; else the game goes on as it would. */
int host_computer_plans(unsigned int p)
{
    HtMove m[HT_MOVES];
    int worth[HT_MOVES];               /* the better of the two trials of each, for host_observer */
    int i, n, w, best = 0, most = 0, k, first = 0, first_worth = 0, own = 0, own_worth = 0, own_eager = 0, plan = 0;
    unsigned int seed, t0;

    if (!host_thinking || ht_asked > 0) {          /* the move is over; a trial goes on until something has been chosen */
        ht_plan = 0;
    }
    if (host_thinking && ht_eager && duel.turn_player == (p & 1) && (duel.phase == 2 || duel.phase == 4)) {
        n = ht_moves(p, m);
        for (i = 1; i < n; i++) {
            int id = m[i].kind != 2 ? 0 : m[i].z == 0xB ? duel.players[p & 1].hand[m[i].i].id : duel.players[p & 1].field[m[i].z].card.id;

            hc_used_up(0);
            for (k = 0; id != 0 && k < hc_used.n; k++) {
                id = hc_used.ids[k] == id ? 0 : id;
            }
            if (id != 0) {
                return ht_make(p, &m[i]);
            }
        }
        return 0;
    }

    if (host_thinking || duel_w_089195EC != 0 || duel_player_type[p & 1] != 1 || !host_computer_tries || !(host_computer_thinks >> (p & 1) & 1) || (duel.phase != 2 && duel.phase != 4) || duel.turn_player != (p & 1)) {
        return 0;
    }
    if (ht_turn != (int)duel.turn + 1) {
        ht_turn = duel.turn + 1;
        host_think_left = HT_TURN;
        ht_seen = 0;
    }
    if (ht_seen == ht_look(p)) {
        return 0;
    }
    ht_seen = ht_look(p);
    host_hold = 0;
    n = ht_moves(p, m);
    if (n < 2 || host_think_left < n) {
        return 0;
    }
    hc_used_up(0);
    if (!ht_can()) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        worth[i] = HT_NOT_TRIED;
    }
    t0 = host_duel_clock();
    seed = duel_089195C8 ^ duel.turn * 2654435761u;
    ht_copy(0);
    for (k = 0; k < 2 * HT_LUCK; k++) {
        if (k >= 2 && k % 2 == 0) {                /* every move loses: what if the cards come in another order? */
            if (most > -900000) {
                break;
            }
            seed = seed * 69069u + 1;
            best = first = own = 0;
        }
        for (i = 0; i < n; i++) {
            if ((k % 2 == 1 && i == 0) || host_duel_clock() - t0 > HT_TIME) {
                continue;
            }
            ht_seed = seed;
            w = ht_try(p, &m[i], k % 2, 0);
            w += m[i].kind == 3 && w > -1000000 ? ht_w[10] : 0;
            if (hp_on(p) && m[i].kind == 2 && w > -1000000 && (first == 0 || w > first_worth) && hp_searches(m[i].z == 0xB ? duel.players[p & 1].hand[m[i].i].id : duel.players[p & 1].field[m[i].z].card.id)) {
                first = i;
                first_worth = w;
            }
            if (worth[i] == HT_NOT_TRIED || w > worth[i]) {
                worth[i] = w;
            }
            if (i != 0 && (own == 0 || w > own_worth)) {
                own_worth = w;
                own = i;
                own_eager = k % 2;
            }
            if ((i == 0 && k % 2 == 0) || w > most + (best == 0 ? 50 : 0)) {
                most = w;
                best = i;
            }
        }
    }
    for (k = 1; k <= ht_w[8] && own_worth > most - 1000 && host_duel_clock() - t0 <= HT_TIME; k++) {
        ht_seed = seed;
        w = ht_try(p, &m[own], own_eager, k);
        if (w > most + (best == 0 ? 50 : 0)) {
            most = w;
            best = own;
            plan = k;
        }
    }
    if (first != 0 && best != first && most < 900000 && first_worth > most - 2000) {      /* a card from the deck first: then it knows more, and what was better before it can still be done */
        best = first;
        plan = 0;
    }
    if (best == first && duel.players[p & 1].n_18 != 0) {      /* which card: the one for a Fusion Monster (host_plan.h), not the best for this turn alone */
        plan = 0;
    }
    for (i = 0; i < n && host_observer != 0 && !host_think_dry; i++) {
        host_observer(HOST_WATCH_CHOICE, (p & 1) | (i == best ? HOST_WATCH_CHOSEN : 0), m[i].kind | m[i].arg << 3,
                   m[i].kind == 1 ? duel.players[p & 1].hand[m[i].i].id : m[i].kind == 2 ? (m[i].z == 0xB ? duel.players[p & 1].hand[m[i].i].id : duel.players[p & 1].field[m[i].z].card.id) : 0, worth[i]);
    }
    host_think_left -= n;
    host_think_tries += 2 * n - 1;
    if (best == 0 || host_think_dry) {
        return 0;
    }
    if (m[best].kind == 3) {                       /* nothing has been done yet: the game goes on, and is asked again when the field changes */
        host_hold = duel.turn + 1;
        return 0;
    }
    ht_seen = 0;
    ht_plan = plan;
    ht_asked = 0;
    return ht_make(p, &m[best]);
}
#endif
