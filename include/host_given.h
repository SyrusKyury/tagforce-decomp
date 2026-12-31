#ifndef TFGX_HOST_GIVEN_H
#define TFGX_HOST_GIVEN_H
/* Effects that a card gives to a monster (HOST_VERB_GIVE): the monster of the field has them besides its own, until the end of a turn or as long as it
   is there, wherever the card that gave them is by then. A part of include/host_effects.h. The programs are those of the giving card with
   HOST_PROGRAM_GIVEN; that card itself does not have them. An effect that happens then has the number of the giving card and the instance of the monster. */
#define HOST_GIVEN 64
static struct { unsigned short uid, id; int until; /* the last turn, 0: as long as it is there */ } host_given[HOST_GIVEN];
static void host_given_start(void) { duel_bzero(host_given, sizeof host_given); }

/* Card n of those that have given effects to instance uid, or 0. */
static int host_giver(int uid, int n)
{
    int i;

    for (i = 0; uid != 0 && i < HOST_GIVEN && host_given[i].uid != 0; i++) {
        if (host_given[i].uid == uid && (host_given[i].until == 0 || (int)duel.turn <= host_given[i].until) && n-- == 0) {
            return host_given[i].id;
        }
    }
    return 0;
}

static void host_given_drop(int i)     /* the entries stay together, in the order they came */
{
    for (; i < HOST_GIVEN - 1; i++) {
        host_given[i] = host_given[i + 1];
    }
    host_given[i].uid = 0;
}

static void host_ungive(int uid)
{
    int i;

    for (i = HOST_GIVEN - 1; i >= 0; i--) {
        if (host_given[i].uid != 0 && (host_given[i].uid == uid || (host_given[i].until != 0 && (int)duel.turn > host_given[i].until))) {
            host_given_drop(i);
        }
    }
}

static void host_give(int uid, int id, int until)
{
    int i, n = 0, first = -1;

    host_ungive(0);                                /* those that are over */
    for (i = HOST_GIVEN - 1; i >= 0; i--) {
        if (host_given[i].uid == uid && host_given[i].id == id) {
            if (host_given[i].until == 0 || (until != 0 && host_given[i].until > until)) {
                until = host_given[i].until;       /* the longer one */
            }
            host_given_drop(i);
        } else if (host_given[i].uid == uid) {
            n++;
            first = i;
        }
    }
    if (n >= HOST_GIVEN_EACH) {
        host_given_drop(first);
    }
    if (host_given[HOST_GIVEN - 1].uid != 0) {
        host_given_drop(0);
    }
    for (i = 0; host_given[i].uid != 0; i++) {
    }
    host_given[i].uid = uid;
    host_given[i].id = id;
    host_given[i].until = until;
}

/* The effect is one the monster was given. When it has some of its own card too, those come first. */
static int host_is_given(DuelAct *a, int moment)
{
    int n, id;

    for (n = 0; (id = host_giver(a->uid, n)) != 0; n++) {
        if (id == a->id) {
            return a->uid <= 0 || duel.list[a->uid & (HOST_UIDS - 1)].id != a->id || host_card_program_nth(a->id, moment, 0) == 0;
        }
    }
    return 0;
}

/* Something is on q,i that custom cards look at: a card of the player, or a monster with given effects. */
static int host_slot_acts(const DuelSlot *s) { return s->card.id != 0 && (host_card_slot(s->card.id) >= 0 || host_giver(CARD_UID(s->card), 0) != 0); }

/* Program e of card q,i: 0 to HOST_EFFECTS - 1 its own, or of the one it copies, then the given ones. *id: the card it is from. */
static const unsigned char *host_slot_program(unsigned int q, int i, int e, int *id)
{
    if (e < HOST_EFFECTS) {
        *id = field_get_card(q, i);
        return host_card_program_at(*id, e);
    }
    *id = host_giver(CARD_UID(duel.players[q & 1].field[i].card), e / HOST_EFFECTS - 1);
    return *id != 0 ? host_card_given_at(*id, e % HOST_EFFECTS) : 0;
}

/* For a scan of the field (place, effect, action): where to go on when effect e of card q,i is not there. */
static int host_slot_next(unsigned int q, int i, int e, int place)
{
    e++;
    if (e < HOST_EFFECTS && e >= host_card_effects(field_get_card(q, i))) {
        e = HOST_EFFECTS;
    }
    if (e >= HOST_EFFECTS && host_giver(CARD_UID(duel.players[q & 1].field[i].card), 0) == 0) {
        e = HOST_SLOT_EFFECTS;
    }
    return (place * HOST_SLOT_EFFECTS + e) * HOST_PROGRAM_STEPS;
}

/* A monster has a moment: its given effects happen. How many did. */
static int host_post_given(unsigned int p, int z, int kind, int when, unsigned int ev)
{
    DuelSlot *s = &duel.players[p & 1].field[z];
    int moment = when == HOST_WHEN_WATCH_SUMMON ? HOST_MOMENT_WATCH_SUMMON : when == HOST_WHEN_DESTROYS ? HOST_MOMENT_DESTROYS : kind;
    int n, id, said = 0;

    for (n = 0; z <= 4 && s->card.id != 0 && SLOT_ACTIVE(s) && (id = host_giver(CARD_UID(s->card), n)) != 0; n++) {
        if (when != 0 ? host_card_when(id, moment | HOST_MOMENT_GIVEN, when) : host_card_program_nth(id, moment | HOST_MOMENT_GIVEN, 0) != 0) {
            said += duel_0884F30C((p & 1) << 31 | (unsigned int)kind << 25 | 1 << 21 | z << 16 | id, CARD_UID(s->card), ev) != 0;
        }
    }
    return said;
}

/* include/host_cards.h */
int host_given_phase(unsigned int p, int z) { return host_post_given(p, z, HOST_MOMENT_STANDBY, 0, 0); }
#endif
