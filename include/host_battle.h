/* The attacks of the computer player. The game compares ATK and DEF for one attack and takes the first good one; here is what it does not think of:
   - all attacks of a turn together, when they win the duel;
   - monsters that make a good attack a bad one: Sanga of the Thunder, Kazejin and Suijin, those that take the attacker with them, the player's own cards;
   - a face-down monster that is stronger than it looks, when life points are low.
   Included by src/libduel_eng/ai_0880B448.c. It knows what the computer sees (duel_w_08913CF4), not what is face-down. */
#ifndef HOST_BATTLE_H
#define HOST_BATTLE_H
#include "host_cards.h"
#include "host_observer.h"

int host_battle_thinks = 15;                                   /* bit p: the computer as player p; bit p + 2: it leaves monsters alone that give something when they are gone */
#define HB_WORTH_IT 1000               /* unless an attack on one of them does that much damage */
static int hb_raw;                                             /* the game's own judgement is asked for */
static int hb_simulates;                                       /* the game goes through the attacks of a turn: positions are settled */
static int hb_spent;                                           /* in the plan of a turn: zones whose effect that works once has been used */

int duel_slot_effect_kind(unsigned int p, int z, int id, int kind);
int duel_count_facedown_st(unsigned int p);
extern int duel_player_type[2];
int duel_0886C448(DuelAct *a);
int duel_0886C2E0(int q, int id);
void duel_0880EFAC(unsigned int p, int id, int n, unsigned short *list, DuelStats *st);
int duel_act_can_target(DuelAct *a, unsigned int p, int z);
int duel_0880C50C(unsigned int p, int skip, int check);
void duel_0880E388(DuelSlot *buf, unsigned int p);
void duel_0880E3CC(DuelSlot *buf, unsigned int p);
void duel_0880E414(unsigned int p);
static void hb_judge(unsigned int p, int z, int tz, int force, DuelAtkGuess *g);
int duel_08805DA4(unsigned int p, int id, int set, int tribute);      /* the game: 0 this monster is Summoned in attack position for what it does, 1 it is Set, -1 its ATK and DEF decide */
int duel_count_monsters(unsigned int p);
static inline void duel_ai_view_refresh(void);

static int hb_on(unsigned int p) { return duel_player_type[p & 1] == 1 && (host_battle_thinks >> (p & 1) & 1); }

/* The effect of the monster in zone tz of q does nothing: it is negated, by a card on it or by one for the whole field (Skill Drain), it cannot be
   activated, or it cannot target the attacker (p, z). Then that monster is one like all others. */
static int hb_silent(unsigned int q, int tz, unsigned int p, int z, int targets)
{
    const DuelSlot *s = &duel.players[q].field[tz];
    DuelAct a = { 0 };

    a.id = s->card.id;
    a.player = q;
    a.zone = tz;
    a.uid = CARD_UID(s->card);
    a.kind = 0xD;
    a.b3_4 = 1;
    return !SLOT_ACTIVE(s) || (duel.zone_off >> (tz + q * 16) & 1) || duel_0886C448(&a) || duel_0886C2E0(q, a.id) || (targets && !duel_act_can_target(&a, p, z));
}

/* Monster z of q gives its player something when it is gone. by: HB_BATTLE destroyed in battle, HB_AWAY sent to the Graveyard by an effect. The game has both lists: the
   monsters it likes to lose (duel_088070A8, duel_088071E8), and what each of them asks for in leave_field.c. */
#define HB_BATTLE 1
#define HB_AWAY 2
int duel_088070A8(int id);
int duel_088071E8(int id);
static int hb_gives(unsigned int q, int z, int by)
{
    const DuelSlot *s = &duel.players[q & 1].field[z];
    int id = s->card.id;

    if (id == 0 || s->faceup == 0 || hb_silent(q & 1, z, 1 - (q & 1), 0, 0)) {
        return 0;
    }
    if (host_card_slot(id) < 0) {
        switch (id) {
        case 0xFD6: case 0x11E4: case 0x13E9: case 0x10D6: case 0x10DD: case 0x10DF: case 0x10E0: case 0x10E7: case 0x1174: case 0x133B:
        case 0x13E3: case 0x1185: case 0x1309: case 0x17C5: case 0x19FE:       /* wherever they come from the field to the Graveyard */
            return 1;
        }
        return (by & HB_BATTLE) && (duel_088070A8(id) || duel_088071E8(id));
    }
    return host_gives_back(q, z, by & HB_BATTLE, by & HB_AWAY);
}

int host_battle_gives(unsigned int q, int z) { return hb_gives(q, z, HB_AWAY); }      /* by an effect */

/* What happens to p's monster z that attacks zone tz of the opponent; less: how much ATK it loses. */
static int hb_threat(unsigned int p, int z, int tz, int *less)
{
    unsigned int q = 1 - (p & 1);
    const DuelSlot *s = &duel.players[q].field[tz];

    *less = 0;
    if (s->card.id == 0 || s->faceup == 0) {
        return HOST_THREAT_NONE;
    }
    switch (field_get_card(q, tz)) {
    case 0x1119: case 0x111A: case 0x111B:         /* Sanga of the Thunder, Kazejin, Suijin: ATK 0, once while it is face-up */
        return (hb_spent >> tz & 1) || duel_slot_effect_kind(q, tz, 0x1119, 3) || hb_silent(q, tz, p, z, 1) ? HOST_THREAT_NONE : HOST_THREAT_ZERO;
    case 0x13A7:                                   /* Injection Fairy Lily: 3000 more for 2000 life points, every time */
        *less = duel.players[q].lp > 2000 && !hb_silent(q, tz, p, z, 0) ? 3000 : 0;
        return *less ? HOST_THREAT_LESS : HOST_THREAT_NONE;
    case 0x10A6: case 0x1657: case 0x172C:         /* D.D. Warrior, D.D. Warrior Lady, D.D. Assailant */
    case 0x156C: case 0x1591: case 0x1310:         /* Newdoria, Yomi Ship, Wall of Illusion */
        return hb_silent(q, tz, p, z, 0) ? HOST_THREAT_NONE : HOST_THREAT_TRADE;
    }
    if (host_attack_threat(q, tz, p, z, less) == HOST_THREAT_NONE || hb_silent(q, tz, p, z, 0)) {
        *less = 0;
        return HOST_THREAT_NONE;
    }
    return host_attack_threat(q, tz, p, z, less);
}

static int hb_wall(unsigned int q, int tz) { return duel.players[q].field[tz].pos != 0 ? duel_w_08913CF4.st[q][tz].def : duel_w_08913CF4.st[q][tz].atk; }

static int hb_worth(unsigned int p, int z)
{
    const DuelStats *st = &duel_w_08913CF4.st[p & 1][z];

    return 500 + (st->atk > st->def ? st->atk : (st->atk + st->def) / 2);
}

static void hb_ask(unsigned int p, int z, int tz, DuelAtkGuess *g)      /* the game's own judgement */
{
    int raw = hb_raw;

    hb_raw = 1;
    duel_0880C60C(p, z, tz, 0, g);
    hb_raw = raw;
}

/* Attackers of p that would beat zone tz; the least of them in *first. */
static int hb_stronger(unsigned int p, int tz, int *first)
{
    DuelAtkGuess g;
    int z, n = 0;

    *first = -1;
    for (z = 0; z < 5; z++) {
        if (duel_can_attack_any(p, z, 1) && duel_can_attack_target(p, z, 1 - p, tz, 1)) {
            hb_ask(p, z, tz, &g);
            if (g.won && !g.lost) {
                n++;
                *first = *first < 0 || hb_worth(p, z) < hb_worth(p, *first) ? z : *first;
            }
        }
    }
    return n;
}

/* The game's judgement of an attack on a monster is in g: what it left out. */
static void hb_judge(unsigned int p, int z, int tz, int force, DuelAtkGuess *g)
{
    unsigned int q = 1 - (p & 1);
    int less, first, hidden, lp = duel.players[p & 1].lp, atk = duel_w_08913CF4.st[p & 1][z].atk, ok = g->ok, wall = hb_wall(q, tz);
    const DuelSlot *s = &duel.players[q].field[tz];

    p &= 1;
    if (hb_raw || !hb_on(p)) {
        return;
    }
    if (s->faceup == 0 && !(s->flags >> 7 & 1)) {
        if (host_computer_tries && ok && atk < 2000 && 2000 - atk >= lp / 4) {        /* a common one has up to 2000 DEF: not with the last life points */
            ok = 0;
        }
    } else {
        switch (hb_threat(p, z, tz, &less)) {
        case HOST_THREAT_ZERO:
            less = atk;
            /* no break */
        case HOST_THREAT_LESS:
            if (atk - less > wall) {
                break;
            }
            hidden = duel_count_facedown_st(q);
            /* the first attack uses it up and the second one wins: the least of them goes first, and a face-down card can stop the second */
            ok = less == atk && g->won && !g->lost && hb_stronger(p, tz, &first) >= 2 + (hidden > 1) && first == z;
            g->dmg_opp = 0;
            g->won = s->pos == 0 && atk - less == wall && wall > 0;
            g->lost = s->pos == 0 && wall > 0;
            g->dmg_self = wall - (atk - less);
            ok = ok && lp > g->dmg_self + (hidden > 0 ? 2000 : 0);
            break;
        case HOST_THREAT_TAKEN:                    /* it is gone before the damage */
            ok = 0;
            g->won = g->dmg_opp = 0;
            g->lost = 1;
            break;
        case HOST_THREAT_TRADE:
            if (g->won) {
                g->lost = 1;
                ok = ok && hb_worth(p, z) <= hb_worth(q, tz) + 300 + g->dmg_opp / 2;
            }
            break;
        }
    }
    if (ok && g->won && g->dmg_opp < HB_WORTH_IT && g->dmg_opp < (int)duel.players[q].lp && (host_battle_thinks >> (p + 2) & 1) && hb_gives(q, tz, HB_BATTLE)) {
        ok = 0;                                    /* he gets another one for it: it stays where it is, before a stronger one. When all attacks together win, hb_wins says so */
    }
    if (force == 0) {
        g->ok = ok;
    }
}

/* ---- all attacks of the turn together */
typedef struct {
    int n, at[5];                                              /* the attackers */
    int dmg[5][6], self[5][6];                                 /* of attacker i on zone tz; 5: on the player */
    unsigned char can[5][6], falls[5][6], uses[5][6];          /* uses: the target's effect, and the attack comes to nothing */
    short best[32][243];
    unsigned char how[32][243];
} HbTurn;
#define HB_MORE 1000                    /* what the cards of the game can add to the damage */
static HbTurn hb_turn;
static const short hb_pow[6] = { 1, 3, 9, 27, 81, 243 };

/* The most damage; left: attackers, a bit each; foes: of each zone 0 empty, 1 a monster, 2 one whose effect is still to come (base 3). */
static int hb_most(int left, int foes)
{
    HbTurn *t = &hb_turn;
    int i, tz, d, n, most = 0;

    if (t->best[left][foes] >= 0) {
        return t->best[left][foes];
    }
    t->how[left][foes] = 0xFF;
    for (i = 0; i < t->n; i++) {
        if (!(left >> i & 1)) {
            continue;
        }
        for (tz = 0; tz < 6; tz++) {
            d = tz < 5 ? foes / hb_pow[tz] % 3 : 0;
            if (!t->can[i][tz] || (tz < 5 ? d == 0 : foes != 0 && t->can[i][5] != 2)) {
                continue;
            }
            if (d == 2) {
                n = hb_most(left & ~(1 << i), foes - (t->uses[i][tz] ? hb_pow[tz] : 0));
            } else {
                n = t->dmg[i][tz] + hb_most(left & ~(1 << i), tz < 5 && t->falls[i][tz] ? foes - hb_pow[tz] : foes);
            }
            if (n > most) {
                most = n;
                t->how[left][foes] = i << 4 | tz;
            }
        }
    }
    t->best[left][foes] = most > 32000 ? 32000 : most;
    return t->best[left][foes];
}

/* 1 when the attacks of this turn can win the duel; the next of them in g. z: only when that one is next, or -1. */
static int hb_wins(unsigned int p, int only, DuelAtkGuess *g)
{
    HbTurn *t = &hb_turn;
    unsigned int q = 1 - (p & 1);
    DuelSlot field[10];
    DuelAtkGuess r;
    int z, tz, i, less, sum = 0, foes = 0, left, self = 0, first, lp = duel.players[q].lp;

    p &= 1;
    if (!hb_on(p) || lp <= 0) {
        return 0;
    }
    t->n = 0;
    for (z = 0; z < 5; z++) {
        if (duel.players[p].field[z].card.id != 0 && duel_can_attack_any(p, z, 1)) {
            t->at[t->n++] = z;
            sum += duel_w_08913CF4.st[p][z].atk;
        }
    }
    if (t->n == 0) {
        return 0;
    }
    if (sum + HB_MORE < lp) {
        return 0;
    }
    duel_bzero(t->can, sizeof t->can);
    duel_bzero(t->uses, sizeof t->uses);
    duel_bzero(t->falls, sizeof t->falls);
    for (tz = 0; tz < 5; tz++) {
        const DuelSlot *s = &duel.players[q].field[tz];

        if (s->card.id == 0) {
            continue;
        }
        foes += hb_pow[tz];
        for (i = 0; i < t->n; i++) {
            int threat = hb_threat(p, t->at[i], tz, &less), atk = duel_w_08913CF4.st[p][t->at[i]].atk;

            if (!duel_can_attack_target(p, t->at[i], q, tz, 1)) {
                continue;
            }
            hb_ask(p, t->at[i], tz, &r);
            if (threat == HOST_THREAT_TAKEN || threat == HOST_THREAT_LESS) {        /* it can come every time */
                continue;
            }
            if (s->faceup == 0 && !(s->flags >> 7 & 1) && atk <= 2000) {
                r.won = r.dmg_opp = 0;
                r.dmg_self = 2000 - atk;
            }
            t->can[i][tz] = 1;
            t->falls[i][tz] = r.won != 0;
            t->dmg[i][tz] = r.dmg_opp;
            t->self[i][tz] = r.dmg_self;
            if (threat == HOST_THREAT_ZERO) {
                t->uses[i][tz] = 1;
                t->self[i][tz] = hb_wall(q, tz);
            }
        }
        if (hb_threat(p, t->at[0], tz, &less) == HOST_THREAT_ZERO) {
            foes += hb_pow[tz];
        }
    }
    for (i = 0; i < t->n; i++) {                   /* on the player: now, or when no monster is left */
        int now = duel_can_direct_attack(p, t->at[i]) != 0;

        duel_0880E388(field, p);
        for (tz = 0; tz < 5; tz++) {
            duel.players[q].field[tz].card.id = 0;
        }
        if (now || duel_can_direct_attack(p, t->at[i]) != 0) {
            hb_ask(p, t->at[i], 5, &r);
            t->can[i][5] = now ? 2 : 1;
            t->dmg[i][5] = r.dmg_opp;
            t->self[i][5] = r.dmg_self;
        }
        duel_0880E3CC(field, p);
    }
    for (i = 0; i < 32 * 243; i++) {
        t->best[0][i] = -1;
    }
    left = (1 << t->n) - 1;
    if (hb_most(left, foes) < lp) {
        return 0;
    }
    first = t->how[left][foes];
    if (only >= 0 && t->at[first >> 4] != only) {
        return 0;
    }
    for (i = foes; left != 0 && t->how[left][i] != 0xFF;) {    /* the damage it takes on the way */
        int k = t->how[left][i] >> 4;

        tz = t->how[left][i] & 15;
        self += t->self[k][tz];
        left &= ~(1 << k);
        i -= tz < 5 && (i / hb_pow[tz] % 3 == 2 ? t->uses[k][tz] : t->falls[k][tz]) ? hb_pow[tz] : 0;
    }
    if (self >= duel.players[p].lp) {
        return 0;
    }
    if (g != 0) {
        hb_ask(p, t->at[first >> 4], first & 15, g);
        g->ok = 1;
    }
    return 1;
}

/* What a question about the field depends on, in one number: the answer is asked for again and again before anything changes. */
static unsigned int hb_field(unsigned int p)
{
    unsigned int h = p + duel.turn * 8 + duel.phase, i, q;

    for (q = 0; q < 2; q++) {
        const unsigned int *w = (const unsigned int *)duel.players[q].field;

        for (i = 0; i < sizeof duel.players[q].field / 4; i++) {
            h = (h ^ w[i]) * 16777619u;
            h ^= h >> 15;
        }
        h = ((h ^ duel.players[q].lp) * 16777619u ^ duel.players[q].effects) * 16777619u ^ duel.players[q].n_hand << 8 ^ duel.players[q].n_grave;
    }
    return h * 16777619u ^ duel.zone_off;
}

/* In the Main Phase: with all its monsters in attack position the computer wins in this turn. */
int host_battle_all_in(unsigned int p)
{
    static int busy, was;
    static unsigned int seen;
    unsigned int before = duel_w_08913CF4.player;
    DuelSlot field[10];
    int won, z, sum = HB_MORE;

    p &= 1;
    if (busy || hb_simulates || !hb_on(p) || duel.turn_player != p || duel.phase != 2) {
        return 0;
    }
    if (seen == hb_field(p)) {
        return was;
    }
    seen = hb_field(p);
    was = 0;
    for (z = 0; z < 5; z++) {
        if (duel.players[p].field[z].card.id != 0) {
            DuelStats st;

            duel_field_stats(p, z, &st);
            sum += st.atk > card_get_atk(duel.players[p].field[z].card.id) ? st.atk : card_get_atk(duel.players[p].field[z].card.id);
        }
    }
    if (sum < duel.players[1 - p].lp || duel_08836868(p) == 0) {
        return 0;
    }
    busy = 1;
    duel_0880E388(field, p);
    duel_0880E414(p);
    duel_w_08913CF4.player = p;
    duel_ai_view_refresh();
    won = hb_wins(p, -1, 0);
    duel_0880E3CC(field, p);
    duel_w_08913CF4.player = before;
    duel_ai_view_refresh();
    busy = 0;
    was = won;
    return won;
}

/* Injection Fairy Lily, and cards of the player like it: it fights with 3000 more than one can see. */
int host_battle_grows(unsigned int p, int z)
{
    if (duel.players[p & 1].field[z].card.id == 0 || hb_silent(p & 1, z, 1 - (p & 1), 0, 0)) {
        return 0;
    }
    if (field_get_card(p, z) != 0x13A7) {
        return host_attack_grows(p, z);
    }
    return duel.players[p & 1].lp > 2000 ? 3000 : 0;
}

/* It has nobody in its way and wins in this turn when monster id is Summoned. */
int host_battle_wins_with(unsigned int p, int id)
{
    int z, sum;
    DuelStats st;

    p &= 1;
    if (duel_count_monsters(1 - p) != 0 || duel_08836868(p) == 0) {
        return 0;
    }
    duel_0880EFAC(p, id, 0, 0, &st);
    for (z = 0, sum = st.atk; z < 5; z++) {
        if (duel.players[p].field[z].card.id != 0 && duel_monster_can_act(p, z)) {
            duel_field_stats(p, z, &st);
            sum += st.atk;
        }
    }
    return sum >= duel.players[1 - p].lp;
}

/* The computer would Summon monster id in attack position: 1 when it is only a gift for the opponent, who has a stronger one or can be
   expected to have. Not when it wins with it now, and not when it comes for its effect: a Set monster has none. */
int host_battle_exposed(unsigned int p, int id)
{
    unsigned int q = 1 - (p & 1);
    int z, i, gap, threat = 0, atk, sum, none = 1, effect, lp = duel.players[p & 1].lp;
    DuelStats own;

    p &= 1;
    if (!host_computer_tries || !hb_on(p)) {
        return 0;
    }
    duel_0880EFAC(p, id, 0, 0, &own);              /* as it would be there: an ATK of "?" grows by its own effect */
    sum = atk = own.atk < 0 ? 0 : own.atk;
    for (z = 0; z < 5; z++) {
        const DuelSlot *s = &duel.players[q].field[z];
        DuelStats st;

        if (s->card.id != 0) {
            none = 0;
            if (s->faceup) {
                duel_field_stats(q, z, &st);
                st.atk += host_battle_grows(q, z);
                threat = st.atk > threat ? st.atk : threat;
            }
        }
        if (duel.players[p].field[z].card.id != 0 && duel_monster_can_act(p, z)) {
            duel_field_stats(p, z, &st);
            sum += st.atk;
        }
    }
    if (none && duel_08836868(p) != 0 && sum >= duel.players[q].lp) {
        return 0;                                  /* it wins */
    }
    if (none && duel.players[q].n_hand > 0) {
        threat = 1700;                             /* one from his hand */
    }
    gap = threat - atk;
    if (gap <= 0) {
        return 0;
    }
    if (gap >= lp) {
        return 1;                                  /* that attack would be the end */
    }
    if (host_card_slot(id) >= 0) {
        for (i = 0, effect = 0; i < HOST_EFFECTS; i++) {
            const unsigned char *g = host_card_program_at(id, i);

            effect |= g != 0 && (g[0] == HOST_WHEN_SUMMON || g[0] == HOST_WHEN_NORMAL_SUMMON || (g[0] == HOST_WHEN_MANUAL && atk > 0));
        }
    } else {
        effect = host_think_guesses >> (p + 2) & 1 ? duel_08805DA4(p, id, 0, 0) == 0 : card_get_attribute(id) != 0;      /* the game's own list of those that come for what they do */
    }
    return !effect && gap >= (lp <= 2000 ? 300 : 600);
}

/* For the choice of a target: 1 when a monster of p beats zone tz in this turn, without a loss. -1: attacking it is a mistake. */
int host_battle_beats(unsigned int p, int tz)
{
    unsigned int q = 1 - (p & 1);
    DuelSlot field[10];
    DuelAtkGuess g;
    int z, less, r = 0;
    unsigned int before = duel_w_08913CF4.player;

    p &= 1;
    if (duel.players[q].field[tz].card.id == 0 || duel.players[q].field[tz].faceup == 0 || !(host_battle_thinks >> p & 1)) {
        return 0;
    }
    duel_w_08913CF4.player = p;
    duel_ai_view_refresh();
    if (hb_threat(p, 0, tz, &less) != HOST_THREAT_NONE) {
        r = -1;
    } else if (duel.turn_player == p && duel.phase == 2 && duel_08836868(p) != 0) {
        duel_0880E388(field, p);
        duel_0880E414(p);
        duel_ai_view_refresh();
        for (z = 0; z < 5 && r == 0; z++) {
            if (duel.players[p].field[z].card.id != 0 && duel_can_attack_any(p, z, 1) && duel_can_attack_target(p, z, q, tz, 1)) {
                hb_ask(p, z, tz, &g);
                r = g.won && !g.lost;
            }
        }
        duel_0880E3CC(field, p);
    }
    duel_w_08913CF4.player = before;
    duel_ai_view_refresh();
    return r;
}
#endif
