#ifndef TFGX_HOST_SHOW_H
#define TFGX_HOST_SHOW_H
/* What a player has declared, and the cards that have been shown. A part of include/host_effects.h.
   A declaration belongs to a card and is kept as long as the card is on the field; the cards that were shown, as long as the effect goes on. */
#define HOST_DECLARED 64
static struct { unsigned short uid, value; unsigned char kind; } host_declared[HOST_DECLARED];
static unsigned char host_shown[64];

static void host_show_start(void)
{
    duel_bzero(host_declared, sizeof host_declared);
    duel_bzero(host_shown, sizeof host_shown);
}

static int host_is_shown(int uid) { return host_shown[uid >> 3 & 63] >> (uid & 7) & 1; }

static void host_undeclare(int uid)
{
    int i;

    for (i = 0; i < HOST_DECLARED; i++) {
        if (host_declared[i].uid == uid) {
            host_declared[i].uid = 0;
        }
    }
}

static void host_declare(int uid, int kind, int value)
{
    int i;

    for (i = 0; i < HOST_DECLARED - 1 && host_declared[i].uid != 0; i++) {
    }
    host_declared[i].uid = uid;
    host_declared[i].kind = kind;
    host_declared[i].value = value;
}

/* The last thing of this kind card uid has a declaration of, 0 = none (a level, a type, an attribute, a name) */
int host_declared_value(int uid, int kind)
{
    int i, value = 0;

    for (i = 0; i < HOST_DECLARED; i++) {
        if (host_declared[i].uid == uid && host_declared[i].kind == kind && uid != 0) {
            value = host_declared[i].value;
        }
    }
    return value;
}

/* For a request that leaves out what was declared before. */
static unsigned int host_declared_bits(int uid, int kind)
{
    unsigned int bits = 0;
    int i;

    for (i = 0; i < HOST_DECLARED; i++) {
        if (host_declared[i].uid == uid && host_declared[i].kind == kind) {
            bits |= 1u << (host_declared[i].value & 31);
        }
    }
    return bits;
}

/* The card is what was declared for card uid: of each kind of thing one of those declared. */
static int host_declared_fits(int uid, const HostNote *is)
{
    unsigned int asked = 0, right = 0;
    int i, v, monster = card_is_monster(is->id) != 0;

    for (i = 0; i < HOST_DECLARED; i++) {
        if (host_declared[i].uid != uid || uid == 0) {
            continue;
        }
        v = host_declared[i].value;
        asked |= 1 << host_declared[i].kind;
        switch (host_declared[i].kind) {
        case HOST_DECLARE_RACE:
            v = monster && is->race == v;
            break;
        case HOST_DECLARE_ATTRIBUTE:
            v = monster && is->attribute == v;
            break;
        case HOST_DECLARE_LEVEL:
            v = monster && is->stat[HOST_STAT_LEVEL] == v;
            break;
        case HOST_DECLARE_KIND:
            v = v == 0 ? monster : card_get_type(is->id) == 0x15 + v;
            break;
        default:
            v = card_same_name(is->id, v) != 0;
        }
        right |= (v != 0) << host_declared[i].kind;
    }
    return asked != 0 && asked == right;
}

/* What the computer declares: what most cards of the other player have, first those that everybody sees; `bits` are left out. */
static int host_computer_declares(unsigned int p, int kind, unsigned int bits)
{
    static const unsigned char most[HOST_DECLARE_NAME] = { 20, 6, 12, 2 };
    const DuelPlayer *q = &duel.players[(1 - p) & 1];
    int count[32], best = 0, i, z, n, first = kind == HOST_DECLARE_KIND ? 0 : 1;
    HostNote note;
    HostRef r;

    if (kind == HOST_DECLARE_NAME) {
        for (z = 0; z < 5; z++) {
            if (q->field[z].card.id != 0 && q->field[z].faceup) {
                return q->field[z].card.id;
            }
        }
        for (i = 0, n = 0; i < 512; i++) {
            if ((i & 1) != p && duel.list[i].id != 0 && card_is_attribute9(duel.list[i].id) == 0 && duel_rand(++n) == 0) {
                best = duel.list[i].id;
            }
        }
        return best != 0 ? best : 4007;
    }
    if (kind == HOST_DECLARE_KIND) {
        return duel_rand(4) < 2 ? 0 : 1 + duel_rand(2);
    }
    for (i = 0; i < 32; i++) {
        count[i] = bits >> i & 1 ? -1 : 0;
    }
    for (z = 0; z < 5; z++) {
        r.p = 1 - p;
        r.zone = z;
        r.i = 0;
        if (q->field[z].card.id != 0 && q->field[z].faceup) {
            r.uid = CARD_UID(q->field[z].card);
            host_look(&note, &r, 1);
            i = kind == HOST_DECLARE_RACE ? note.race : kind == HOST_DECLARE_ATTRIBUTE ? note.attribute : note.stat[HOST_STAT_LEVEL];
            count[i & 31] += count[i & 31] < 0 ? 0 : 100;
        }
    }
    for (i = 0; i < 512; i++) {
        if ((i & 1) != p && duel.list[i].id != 0 && card_is_monster(duel.list[i].id)) {
            n = kind == HOST_DECLARE_RACE ? card_get_type(duel.list[i].id) : kind == HOST_DECLARE_ATTRIBUTE ? card_get_kind(duel.list[i].id) : card_get_level(duel.list[i].id);
            count[n & 31] += count[n & 31] >= 0;
        }
    }
    for (i = best = first; i <= most[kind - 1]; i++) {
        if (count[i] > count[best]) {
            best = i;
        }
    }
    return best;
}

/* The person is asked; the answer comes in duel_w_08919624. */
static void host_ask_declare(unsigned int p, int kind, unsigned int bits, int id)
{
    switch (kind) {
    case HOST_DECLARE_RACE:
        duel_0884AF34(0xF1, ~bits);
        break;
    case HOST_DECLARE_ATTRIBUTE:
        duel_0884AF48(0xF2, 1, 0xFF & ~bits);
        break;
    case HOST_DECLARE_LEVEL:
        duel_0884AFD8(0x118, 0x130, 1, 12);
        break;
    case HOST_DECLARE_KIND:
        duel_0884ADAC(0x104, 0x1B8, 0x1B9, 0x1BA, 0, 0xF);
        break;
    default:
        duel_0884C588(p, 0x4B, id, 0);
    }
}

/* The other player reads it. */
static void host_tell_declared(unsigned int p, int kind, int value)
{
    static char text[] = "The declared Level is 12.";

    switch (kind) {
    case HOST_DECLARE_RACE:
        duel_08832960(p, 0x1357, value);
        break;
    case HOST_DECLARE_ATTRIBUTE:
        duel_08832960(p, 0x171F, value);
        break;
    case HOST_DECLARE_LEVEL:
        text[22] = value > 9 ? '1' : '0' + value;
        text[23] = value > 9 ? '0' + value - 10 : '.';
        text[24] = value > 9 ? '.' : 0;
        duel_0884ACD8(p, (int)host_words(text));
        break;
    case HOST_DECLARE_KIND:
        duel_08832974(p, 0x15A5, value);
        break;
    default:
        duel_08832974(p, 0x1368, value);
    }
}
#endif
