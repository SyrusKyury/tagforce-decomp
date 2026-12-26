#ifndef TFGX_HOST_GEMINI_H
#define TFGX_HOST_GEMINI_H
/* Gemini monsters. A part of include/host_effects.h. On the field and in the Graveyard they are Normal Monsters; when one is Normal Summoned again, or an
   effect says so, it is an Effect Monster for as long as it is face-up on the field (HOST_VERB_WAKE). */
#define HOST_SUMMONED 17                           /* the flag of a player: the Normal Summon of the turn is used */
enum { HOST_ASLEEP, HOST_AWAKE, HOST_WAS_AWAKE /* when it left the field: what happens because of that */ };
static unsigned char host_awake[HOST_UIDS];
static void host_gemini_start(void) { duel_bzero(host_awake, sizeof host_awake); }

static int host_is_gemini(int id) { return host_card_class(id) == HOST_CLASS_GEMINI; }

/* include/host_cards.h: a Gemini in zone z that is a Normal Monster now. */
int host_gemini_asleep(unsigned int p, int z)
{
    const DuelSlot *s = &duel.players[p & 1].field[z];

    return z >= 0 && z <= 4 && s->faceup && host_is_gemini(s->card.id) && host_awake[CARD_UID(s->card) & (HOST_UIDS - 1)] != HOST_AWAKE;
}

static void host_gemini_leaves(int uid)
{
    unsigned char *w = &host_awake[uid & (HOST_UIDS - 1)];

    *w = *w != HOST_ASLEEP ? HOST_WAS_AWAKE : HOST_ASLEEP;         /* it can be told twice */
}

static void host_gemini_comes(int uid) { host_awake[uid & (HOST_UIDS - 1)] = HOST_ASLEEP; }

/* Those that were turned face-down are Normal Monsters again. */
static void host_gemini_look(void)
{
    int i;

    for (i = 0; i < 22; i++) {
        const DuelSlot *s = &duel.players[i / 11].field[i % 11];

        if (i % 11 <= 4 && s->card.id != 0 && host_is_gemini(s->card.id) && !s->faceup) {
            host_awake[CARD_UID(s->card) & (HOST_UIDS - 1)] = HOST_ASLEEP;
        }
    }
}

/* An effect of the card itself can happen. */
static int host_gemini_can(DuelAct *a, const unsigned char *g)
{
    int wake = HOST_STEP(g, 0)[0] == HOST_VERB_WAKE && HOST_STEP(g, 0)[2] == HOST_PICK_SELF, state;
    HostRef r;

    if (!host_is_gemini(a->id)) {
        return 1;
    }
    state = host_awake[a->uid & (HOST_UIDS - 1)];
    if (host_find_uid(a->uid, &r) && r.zone <= 4) {
        return wake ? state != HOST_AWAKE : state != HOST_ASLEEP;      /* it is told that it leaves a moment before it does */
    }
    return !wake && !host_by_hand(a) && state != HOST_ASLEEP;       /* it left the field as an Effect Monster */
}

/* Player p can Normal Summon it again. */
static int host_gemini_turn(unsigned int p)
{
    return !(duel.players[p & 1].flags >> HOST_SUMMONED & 1) && duel_can_special_summon(p) != 0;
}

static void host_wake(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r)
{
    if (s[2] == HOST_PICK_SELF) {
        if (!host_gemini_turn(p)) {
            return;
        }
        duel_088C7DD4(p, HOST_SUMMONED, 1);
    }
    host_awake[r->uid & (HOST_UIDS - 1)] = HOST_AWAKE;
}
#endif
