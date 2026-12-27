/* What has changed in the duel since the last look, as the events of platform/lab/lab.h. Included by platform/lab/lab.c, for the duels without the game, and by
   duel_log.c, for those of the game. The one who includes it has duel.h, lab.h, memset and `static const char *wrong`: what is unsound in the duel. */
#ifndef DUEL_WATCH_H
#define DUEL_WATCH_H

int duel_slot_e68a0(unsigned int p, int z);                    /* the counters on a card */
void duel_field_stats(unsigned int p, int z, DuelStats *st);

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
#endif
