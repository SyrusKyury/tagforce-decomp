#ifndef TFGX_HOST_COPIES_H
#define TFGX_HOST_COPIES_H
/* A monster that has the name and the effects of another card instead of its own (HOST_VERB_COPY): until the end of a turn, or as long as it is on the
   field. A part of include/host_effects.h. The game asks field_get_card what is in a Monster Zone, for its own card that does this (0x1A74) too; what is
   not in there, the picture, the ATK and the rest of what is printed on the card, stays that of the card itself. */
#define HOST_COPIED 32
static struct { unsigned short uid, id; int until; /* the last turn, 0: as long as it is there */ } host_copied[HOST_COPIED];
static int host_copies;                                        /* how many of them have been in use */
static void host_copies_start(void) { host_copies = 0; duel_bzero(host_copied, sizeof host_copied); }

static void host_uncopy(int uid)
{
    int i;

    for (i = 0; i < HOST_COPIED; i++) {
        if (host_copied[i].uid == uid) {
            host_copied[i].uid = 0;
        }
    }
}

static void host_copy(int uid, int id, int until)
{
    static int next;
    int i;

    host_uncopy(uid);
    for (i = 0; i < HOST_COPIED && host_copied[i].uid != 0 && !(host_copied[i].until != 0 && (int)duel.turn > host_copied[i].until); i++) {
    }
    i = i < HOST_COPIED ? i : next++ % HOST_COPIED;      /* full: the oldest one goes */
    host_copies = host_copies > i ? host_copies : i + 1;
    host_copied[i].uid = uid;
    host_copied[i].id = id;
    host_copied[i].until = until;
}

/* include/host_cards.h */
int host_copy_of(const void *slot)
{
    const DuelSlot *s = slot;
    int i, id = s->card.id, uid = CARD_UID(s->card);

    for (i = 0; i < host_copies && s->faceup && host_card_slot(id) >= 0; i++) {
        if (host_copied[i].uid == uid && uid != 0 && (host_copied[i].until == 0 || (int)duel.turn <= host_copied[i].until)) {
            return host_copied[i].id;
        }
    }
    return id;
}
#endif
