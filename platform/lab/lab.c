/* See lab.h. The tables of functions are those of the original module's data, as far as the rules need them: the checks of the phases that belong
   to single cards of the game are left out, none of those cards is in a duel here. */
#include <string.h>
#include "duel.h"
#include "duel_setup.h"
#include "card_db.h"
#include "host_cards.h"
#include "synthetic_disc.h"
#include "lab.h"

typedef int (*Step)();

extern Step duel_end_steps[7], duel_ev_funcs[15], duel_ai_checks_08907CE4[40], duel_ai_checks_08907D84[32], duel_ai_checks_08907E04[5],
    duel_ai_checks_08907E38[67], duel_ai_checks_08907F44[4];
int duel_08842C24(), duel_0883F3A0(), duel_088420F4(), duel_08842D98(), duel_088451E8(), duel_08833DC0();
int duel_088373A4(), duel_08837500(), duel_08837B9C(), duel_088385C8(), duel_08838980(), duel_08838A84(), duel_08839360(), duel_0883A2BC(),
    duel_0883AEF8(), duel_0883B4A8(), duel_0883BB00(), duel_0883D798(), duel_0883E63C();
extern struct { unsigned int key; Step fn; } duel_w_08912988[0x16D];                  /* what fills the list of cards of each question, by its key */
void duel_08836370();                                          /* the cards of a pile that can be used */
extern Step duel_ai_phases[];                                  /* the computer's turn */
typedef struct AiCard { unsigned int id; Step cond; } AiCard;
extern AiCard duel_ai_summons[], duel_ai_field_cards[], duel_ai_monster_cards[], duel_ai_st_cards[], duel_ai_cards[], duel_ai_chain_cards[], duel_ai_cards_08906D80[], duel_ai_cards_08906DA0[];
int duel_ai_step_08820E08(), duel_08804828(), duel_08804EDC(), duel_088050D8(), duel_08804FEC(), duel_08804BAC(), duel_ai_step_08821ABC();
extern int duel_player_type[2], duel_zone_order[5], duel_zone_order_st[5];
extern unsigned int duel_view_player, duel_ai_player;          /* the player at the machine; the one who has the cursor */
extern unsigned int duel_w_089149D0;                           /* who can answer an event */
extern int duel_w_089148EC;                                    /* step of a chain: 14 the player of its last link can answer it, before that the other */
extern int duel_w_08919624, duel_w_08919630, duel_w_08919634, duel_w_08919638, duel_w_08919640;       /* the answer; what is asked with the cursor; it is answered; how */
extern int duel_w_089195E4, duel_w_08917DC4, duel_w_089195FC, duel_w_08919600;
extern struct { int player, kind, cur; unsigned int n; } duel_w_0891524C;            /* the list of cards to choose from (duel_pick.c) */

void duel_host_cb_set(void (*cb)(void));
void duel_host_args_get(int *out);
int duel_0884B184(void);                                       /* a normal start */
int duel_req_088D557C(void);                                   /* carries out the queued commands */
int duel_0884D72C(void);                                       /* one step of the duel */
unsigned int duel_08835AEC(unsigned int p, int z, unsigned int i);   /* what can be done with a card: one bit each */
void duel_08835F34(unsigned int p, int z, int i, int k);       /* does it */
unsigned int duel_0884C718(void);                              /* how many cards of the list */
void duel_0884CB8C(int i, int v);
int duel_slot_e68a0(unsigned int p, int z);                    /* the counters on a card */
void duel_field_stats(unsigned int p, int z, DuelStats *st);

/* ---- chance: its own, so that the duel's stays as in the game */
static unsigned int chance;
static int roll(int n)
{
    chance = chance * 1103515245u + 12345u;
    return n > 0 ? (int)((chance >> 16) % (unsigned int)n) : 0;
}

/* ---- the robot */
static const char *wrong;
static int asked_again;                                        /* the same question of the cursor, answered with "no", with nothing in between */

static int bit(unsigned int mask)                              /* one of the bits, by chance */
{
    int n = 0, i, found = 0;

    for (i = 0; i < 32; i++)
        if (mask >> i & 1 && roll(++n) == 0) found = i;
    return found;
}

static void question(int kind, int arg)
{
    switch (kind) {
    case 1: duel_w_08919624 = roll(4) != 0; break;             /* yes or no */
    case 2: duel_w_08919624 = arg == 2 && roll(4) != 0; break; /* answer with a card: 2 when there is one */
    case 4: duel_w_08919624 = bit(arg & 0x38); break;          /* a phase */
    case 5: duel_w_08919624 = bit(arg); break;                 /* one of a set */
    case 6: duel_w_08919624 = (arg & 0xFFFF) + roll((arg >> 16) - (arg & 0xFFFF) + 1); break;
    case 7: duel_w_08919624 = roll(2); break;                  /* attack or defense position */
    case 9: duel_w_08919624 = roll(arg & 0xFFFF ? arg & 0xFFFF : 1); break;
    case 10: duel_w_08919624 = 1 + roll(arg >> 24 & 0xFF); break;
    default: duel_w_08919624 = 1;
    }
}

static void choose_cards(int kind)
{
    int need = duel_0884C718(), n = duel_w_0891524C.n, i;

    if (n == 0) { duel_w_08919624 = 0; return; }
    duel_w_0891524C.cur = roll(n);
    duel_w_08919624 = 1;
    if (kind <= 6 || kind == 0x4A) return;
    for (i = 1; i <= need;) {                                  /* some cards, numbered in the order they are chosen */
        int k = roll(n), taken = ((unsigned short *)&duel_w_0891524C)[(0x810 / 2) + k] >> 8;

        if (!taken) duel_0884CB8C(k, i++);
    }
}

static int in_request;                                         /* the engine carries out a queued command */
static void host(void)
{
    int a[4];

    duel_host_args_get(a);
    if (a[0] == 0x31) question(a[1], a[3]);
    if (a[0] == 0x32) choose_cards(a[2]);
    if (a[0] == 0xB && in_request) {                           /* an attack begins; before that the same call only draws the arrow of the cursor */
        const DuelPlayer *q = &duel.players[(int)a[2] & 1], *from = &duel.players[1 - (a[2] & 1)];

        lab_event(LAB_ATTACK, from->field[a[1]].card.id, a[3] >= 0 && a[3] < 5 ? q->field[a[3]].card.id : 0, 1 - (a[2] & 1), 0);
    }
}

/* The cursor: something the engine allows, by chance; sometimes nothing. */
static void cursor(void)
{
    enum { VIEW = 1 << 1, SURRENDER = 1 << 10 };
    int kind = duel_w_08919630, p, z, i, n = 0, count, found[4] = { 0 };
    unsigned int can;

    /* the machine has one person: here the one who plays is always the one whose turn it is, so say who answers */
    if (kind == 4) duel_ai_player = duel_w_089149D0;
    if (kind == 5) duel_ai_player = duel_w_089148EC == 14 ? duel_chain.acts[duel_chain.len - 1].player : 1 - duel_chain.acts[duel_chain.len - 1].player;
    for (p = 0; p < 2; p++)
        for (z = 0; z < 16; z++) {
            count = z == 11 ? (int)duel.players[p].n_hand : 1;
            for (i = 0; i < count; i++) {
                can = duel_08835AEC(p, z, i) & ~(VIEW | SURRENDER);
                if (can && roll(++n) == 0) { found[0] = p; found[1] = z; found[2] = i; found[3] = bit(can); }
            }
        }
    if (n != 0 && !(kind > 1 && kind <= 5 && roll(12) == 0)) {
        asked_again = 0;
        duel_08835F34(found[0], found[1], found[2], found[3]);
        return;
    }
    if (n == 0 && kind > 5 && ++asked_again > 50) wrong = "a choice has nothing to choose from";
    duel_w_08919630 = 0;                                       /* nothing: the phase ends, or the choice is given up */
    duel_w_08919638 = 0;
    duel_w_08919640 = kind == 2 ? (duel.phase == 2 && roll(3) ? 16 : 18) : kind == 3 ? 17 + roll(2) : 0;
}

/* ---- what has changed since the last time */
typedef struct Seen { unsigned short id; unsigned char place, look; } Seen;
static struct State {
    Seen card[512];
    int lp[2], turn, player, phase, chain;
    int atk[2][5], def[2][5], counters[2][11], stat_uid[2][11];
} was, is;
static int twice, for_long;                                     /* a card is in two places: while the engine moves it that is right */

static void see(int p, int z, DuelCard c, int look)
{
    Seen *s = &is.card[CARD_UID(c)];

    if (c.id == 0) return;
    if (s->place != LAB_NOWHERE) twice = 1;
    s->id = c.id;
    s->place = p * 16 + z;
    s->look = look;
}

static void look(void)
{
    int p, z, i;
    DuelStats st;

    memset(&is, 0, sizeof is);
    twice = 0;
    for (i = 0; i < 512; i++) is.card[i].place = LAB_NOWHERE;
    for (p = 0; p < 2; p++) {
        const DuelPlayer *q = &duel.players[p];

        if (q->n_hand > 160 || (unsigned int)q->n_d > 160 || (unsigned int)q->n_18 > 60 || q->n_grave > 220 || q->n_f > 220 || q->lp < 0) { wrong = "a number is out of its range"; return; }
        for (z = 0; z < 11; z++) {
            see(p, z, q->field[z].card, (q->field[z].faceup != 0) | (q->field[z].pos != 0) << 1);
            if (q->field[z].card.id == 0) continue;
            is.stat_uid[p][z] = CARD_UID(q->field[z].card) + 1;
            is.counters[p][z] = duel_slot_e68a0(p, z);
            if (z < 5 && q->field[z].faceup) { duel_field_stats(p, z, &st); is.atk[p][z] = st.atk; is.def[p][z] = st.def; }
        }
        for (i = 0; i < (int)q->n_hand; i++) see(p, 11, q->hand[i], 0);
        for (i = 0; i < q->n_18; i++) see(p, 12, q->zone_c[i], 0);
        for (i = 0; i < q->n_d; i++) see(p, 13, q->zone_d[i], 0);
        for (i = 0; i < (int)q->n_grave; i++) see(p, 14, q->grave[i], 1);
        for (i = 0; i < (int)q->n_f; i++) see(p, 15, q->zone_f[i], 1);
        is.lp[p] = q->lp;
    }
    for (i = 0; i < 2; i++)                                    /* the two monsters of a battle are held here while it is decided */
        if (duel_special.slot[i].card.id != 0 && is.card[CARD_UID(duel_special.slot[i].card)].place == LAB_NOWHERE && duel_special.zone[i] >= 0 && duel_special.zone[i] < 5)
            see(duel_special.player[i], duel_special.zone[i], duel_special.slot[i].card, (duel_special.slot[i].faceup != 0) | (duel_special.slot[i].pos != 0) << 1);
    for_long = twice ? for_long + 1 : 0;
    if (for_long > 200) wrong = "a card is in two places";
    is.turn = duel.turn;
    is.player = duel.turn_player;
    is.phase = duel.phase;
    is.chain = duel_chain.len;
}

static void report(void)
{
    int i, p, z;

    look();
    if (wrong) return;
    if (is.turn != was.turn) lab_event(LAB_TURN, is.player, is.turn, 0, 0);
    if (is.phase != was.phase && is.phase < 6) lab_event(LAB_PHASE, is.player, is.phase, 0, 0);
    for (i = was.chain; i < is.chain; i++) lab_event(LAB_USE, duel_chain.acts[i].id, duel_chain.acts[i].player ^ duel_chain.acts[i].opp, duel_chain.acts[i].player * 16 + duel_chain.acts[i].zone, 0);
    for (i = 0; i < 512; i++) {
        const Seen *a = &was.card[i], *b = &is.card[i];

        if (a->place != b->place) lab_event(LAB_MOVE, b->place != LAB_NOWHERE ? b->id : a->id, a->place, b->place, b->look);
        else if (b->place != LAB_NOWHERE && a->look != b->look) lab_event(LAB_FACE, b->id, b->place, 0, b->look);
    }
    for (p = 0; p < 2; p++) {
        if (is.lp[p] != was.lp[p]) lab_event(LAB_LP, p, was.lp[p], is.lp[p], 0);
        for (z = 0; z < 5; z++)
            if (is.stat_uid[p][z] && is.stat_uid[p][z] == was.stat_uid[p][z] && (is.atk[p][z] != was.atk[p][z] || is.def[p][z] != was.def[p][z]) && duel.players[p].field[z].faceup)
                lab_event(LAB_STATS, duel.players[p].field[z].card.id, p * 16 + z, is.atk[p][z], is.def[p][z]);
        for (z = 0; z < 11; z++)
            if (is.stat_uid[p][z] && is.stat_uid[p][z] == was.stat_uid[p][z] && is.counters[p][z] != was.counters[p][z])
                lab_event(LAB_COUNTERS, duel.players[p].field[z].card.id, p * 16 + z, is.counters[p][z], 0);
    }
    was = is;
}

/* ---- the duel */
/* The other Tokens of the game: number, type, attribute, level, ATK and DEF / 10, as printed on them. */
static const unsigned short tokens_of_the_game[][6] = {
    { 0x1730, 11, 5, 1, 0, 0 }, { 0x14F8, 3, 2, 1, 30, 20 }, { 0x1670, 11, 1, 2, 0, 100 }, { 0x1422, 10, 5, 4, 50, 120 }, { 0x1813, 6, 5, 4, 100, 150 },
    { 0x15BD, 20, 5, 3, 120, 120 }, { 0x189C, 15, 2, 4, 100, 100 }, { 0x19EE, 13, 6, 1, 0, 0 }, { 0x13FB, 10, 5, 1, 10, 10 }, { 0x15BE, 13, 3, 2, 70, 70 },
    { 0x1639, 3, 2, 1, 0, 0 }, { 0x195A, 3, 2, 1, 100, 100 }, { 0x19BA, 3, 2, 1, 0, 0 }, { 0x14FA, 14, 3, 1, 50, 50 }, { 0x189B, 17, 1, 1, 30, 30 },
    { 0x1815, 18, 6, 5, 200, 120 }, { 0x154E, 3, 2, 4, 100, 100 }, { 0x1603, 13, 5, 1, 80, 80 } };

static void more_tokens(void)
{
    int i;

    for (i = 0; i < (int)(sizeof tokens_of_the_game / sizeof *tokens_of_the_game); i++) {
        const unsigned short *t = tokens_of_the_game[i];

        int_id[t[0] - 4000] = 2474 - i;
        prop[2474 - i] = prop[2478];
        prop[2474 - i].unk0 = t[0]; prop[2474 - i].type = t[1]; prop[2474 - i].kind = t[2]; prop[2474 - i].level = t[3]; prop[2474 - i].atk = t[4]; prop[2474 - i].def = t[5];
    }
}

static int ready;
static int nothing(void) { return 1; }
static int never(void) { return 0; }
/* The computer's turn: the game's own handlers. Their order in the original is in its data; this one is as their code reads: from the 7th on it is Main Phase 2. */
static void computer(void)
{
    static const Step phases[] = { duel_ai_step_08820E08, duel_08804828, duel_08804EDC, duel_088050D8, nothing, nothing, nothing, duel_08804FEC, duel_08804BAC, duel_ai_step_08821ABC, 0 };
    static const struct { AiCard *list; int n; } lists[] = { { duel_ai_field_cards, 0x3D }, { duel_ai_monster_cards, 0x103 }, { duel_ai_st_cards, 0x57 }, { duel_ai_cards, 0x101 },
        { duel_ai_chain_cards, 0x56 }, { duel_ai_cards_08906D80, 4 }, { duel_ai_cards_08906DA0, 5 }, { duel_ai_summons, 0xB6 } };
    int i, k;

    for (i = 0; i < (int)(sizeof phases / sizeof *phases); i++) duel_ai_phases[i] = phases[i];
    for (k = 0; k < (int)(sizeof lists / sizeof *lists); k++)
        for (i = 0; i < lists[k].n; i++) { lists[k].list[i].id = 1; lists[k].list[i].cond = never; }      /* no card */
    duel_ai_summons[0].id = 0x1379;                            /* the end of the list */
}

void lab_start(const LabDeck decks[2], unsigned int seed, int first, const int type[2])
{
    static const Step turn[] = { duel_08842C24, duel_0883F3A0, duel_088451E8, duel_08842D98, duel_088420F4, duel_08833DC0, 0 };
    static const Step battle[] = { duel_088373A4, duel_08837500, duel_08837B9C, duel_088385C8, duel_08838980, duel_08838A84, duel_08839360,
                                   duel_0883A2BC, duel_0883AEF8, duel_0883B4A8, duel_0883BB00, duel_0883D798, duel_0883E63C, 0 };
    int i, p;

    chance = seed * 2654435761u + 1;
    wrong = 0;
    asked_again = for_long = 0;
    if (!ready) { disc(); more_tokens(); }                     /* and reads the cards, once */
    ready = 1;
    duel_host_cb_set(host);
    for (i = 0; i < 7; i++) duel_end_steps[i] = turn[i];
    for (i = 0; i < 14; i++) duel_ev_funcs[i] = battle[i];
    for (i = 0; i < 40; i++) duel_ai_checks_08907CE4[i] = nothing;
    for (i = 0; i < 32; i++) duel_ai_checks_08907D84[i] = nothing;
    for (i = 0; i < 5; i++) duel_ai_checks_08907E04[i] = nothing;
    for (i = 0; i < 67; i++) duel_ai_checks_08907E38[i] = nothing;
    for (i = 0; i < 4; i++) duel_ai_checks_08907F44[i] = nothing;
    computer();
    duel_w_08912988[0x16B].key = 0xFFFE;
    duel_w_08912988[0x16B].fn = (Step)duel_08836370;
    duel_w_08912988[0x16C].key = 0xFFFF;
    for (i = 0; i < 5; i++) duel_zone_order[i] = duel_zone_order_st[i] = i;
    memset(&duel_setup, 0, sizeof duel_setup);
    duel_setup.mode = seed;                                    /* the duel's own chance: the order of the decks */
    duel_setup.view_player = 0;
    duel_setup.unk10 = first;
    for (p = 0; p < 2; p++) {
        duel_player_type[p] = type[p];
        duel_setup.deck[p].n_main = decks[p].n_main;
        duel_setup.deck[p].n_side = decks[p].n_extra;          /* the engine's name for the extra deck */
        for (i = 0; i < decks[p].n_main; i++) duel_setup.deck[p].main_ids[i] = decks[p].main[i];
        for (i = 0; i < decks[p].n_extra; i++) duel_setup.deck[p].side_ids[i] = decks[p].extra[i];
    }
    duel_w_08917DC4 = duel_w_089195E4 = duel_w_089195FC = duel_w_08919600 = duel_w_08919630 = 0;
    duel_0884B184();
    look();
    was = is;
}

int lab_step(void)
{
    int over = 0, i;

    if (duel_player_type[0] == duel_player_type[1]) duel_view_player = duel.turn_player;
    in_request = 1;
    i = duel_req_088D557C();
    in_request = 0;
    if (i != 0) asked_again = 0;
    if (i == 0) {
        over = duel_0884D72C();
        if (duel_w_08919630 != 0 && duel_w_08919634 != 0 && !over) cursor();     /* the engine shows the cursor one step after it asks */
    }
    if (i != 0 || over || duel_chain.len != was.chain) report();          /* only commands change the field */
    if (over) lab_event(LAB_END, duel_w_089195E4 == 3 ? 3 : (duel_w_089195E4 == 1) == (duel_view_player == 0) ? 1 : 2, duel.players[0].unk20[3], duel.players[1].unk20[3], 0);
    return over;
}

const char *lab_wrong(void) { return wrong; }
