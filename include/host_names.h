#ifndef TFGX_HOST_NAMES_H
#define TFGX_HOST_NAMES_H
/* A card with the name of another one. A part of include/host_effects.h. The card itself says it, on the field or in the Graveyard (HOST_VERB_NAME of a
   program that holds, byte 12 HOST_NAME_*), or an effect has given a monster of the field a name until the end of a turn or for as long as it is there. */
#define HOST_CALLED 64
static struct { unsigned short uid, id; int until; /* the last turn, 0: as long as it is there */ } host_called[HOST_CALLED];
static void host_names_start(void) { duel_bzero(host_called, sizeof host_called); }

/* The card a name in a step is about: a number of the game, or a card of the player. */
static int host_name_wanted(const unsigned char *s)
{
    int n = HOST_U16(s + 36 + 16);

    return n > HOST_CARDS_MAX ? n : n != 0 ? host_card_duel_number(n - 1) : 0;
}

static void host_call(int uid, int id, int until)
{
    static int next;
    int i;

    for (i = 0; i < HOST_CALLED && host_called[i].uid != uid; i++) {
    }
    for (; i >= HOST_CALLED && i < 2 * HOST_CALLED && host_called[i - HOST_CALLED].uid != 0; i++) {
    }
    i = i < HOST_CALLED ? i : i < 2 * HOST_CALLED ? i - HOST_CALLED : next++ % HOST_CALLED;      /* full: the oldest one goes */
    host_called[i].uid = uid;
    host_called[i].id = id;
    host_called[i].until = until;
}

static void host_uncall(int uid)
{
    int i;

    for (i = 0; i < HOST_CALLED; i++) {
        if (host_called[i].uid == uid) {
            host_called[i].uid = 0;
        }
    }
}

/* The card whose name it has at a place, HOST_NAME_*; its own without a change. */
static int host_name_of(int id, int uid, unsigned int p, int zone, int place)
{
    static int inside;                 /* a condition can ask for names again */
    DuelAct a = { 0 };
    int i;

    for (i = 0; place == HOST_NAME_FIELD && i < HOST_CALLED; i++) {
        if (host_called[i].uid == uid && uid != 0 && (host_called[i].until == 0 || (int)duel.turn <= host_called[i].until)) {
            return host_called[i].id;
        }
    }
    if (inside || host_card_slot(id) < 0 || (place == HOST_NAME_FIELD && !SLOT_ACTIVE(&duel.players[p & 1].field[zone]))) {
        return id;
    }
    a.id = id;
    a.uid = uid;
    a.player = p & 1;
    a.zone = zone;
    for (i = 0; i < host_card_effects(id) * HOST_PROGRAM_STEPS; i++) {
        const unsigned char *g = host_card_program_at(id, i / HOST_PROGRAM_STEPS), *s = g != 0 ? HOST_STEP(g, i % HOST_PROGRAM_STEPS) : 0;

        if (g != 0 && g[0] == HOST_WHEN_ALWAYS && i % HOST_PROGRAM_STEPS < g[2] && s[0] == HOST_VERB_NAME && (s[12] & place) && host_name_wanted(s) != 0) {
            int ok;

            inside = 1;
            ok = host_condition(&a, p, g, 0);
            inside = 0;
            if (ok) {
                return host_name_wanted(s);
            }
        }
    }
    return id;
}

/* include/host_cards.h */
int host_field_name(unsigned int p, int z, int id)
{
    const DuelSlot *s = &duel.players[p & 1].field[z];

    return z < 0 || z > 10 || s->card.id == 0 || !s->faceup ? id : host_name_of(id, CARD_UID(s->card), p, z, HOST_NAME_FIELD);
}

int host_grave_name(unsigned int p, int i)
{
    const DuelCard *c = &duel.players[p & 1].grave[i];

    return host_name_of(c->id, CARD_UID(*c), p, 0xE, HOST_NAME_GRAVEYARD);
}

static int host_ref_name(const HostRef *r)
{
    return r->zone <= 10 ? host_field_name(r->p, r->zone, field_get_card(r->p, r->zone)) : r->zone == 0xE ? host_grave_name(r->p, r->i) : host_ref_card(r)->id;
}
#endif
