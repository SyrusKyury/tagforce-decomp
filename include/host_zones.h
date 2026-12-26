#ifndef TFGX_HOST_ZONES_H
#define TFGX_HOST_ZONES_H
/* Zones that cannot be used as long as a card is on the field (HOST_VERB_BLOCK). A part of include/host_effects.h. The game asks duel_zone_usable for each zone. */
#define HOST_BLOCKS 16
static struct { unsigned short uid; unsigned int zones; /* a bit for each: zone + 16 * player */ } host_blocks[HOST_BLOCKS];
static void host_blocks_start(void) { duel_bzero(host_blocks, sizeof host_blocks); }

static void host_blocks_leave(int uid)
{
    int i;

    for (i = 0; i < HOST_BLOCKS; i++) {
        if (host_blocks[i].uid == uid) {
            host_blocks[i].uid = 0;
        }
    }
}

/* include/host_cards.h */
int host_zone_blocked(unsigned int p, int z)
{
    HostRef r;
    int i;

    for (i = 0; i < HOST_BLOCKS; i++) {
        if (host_blocks[i].uid != 0 && (host_blocks[i].zones >> (z + (p & 1) * 16) & 1) && host_find_uid(host_blocks[i].uid, &r) && r.zone <= 10 &&
            SLOT_ACTIVE(&duel.players[r.p].field[r.zone])) {
            return 1;
        }
    }
    return 0;
}

/* How many zones of the kind s asks for are free on the side of q. */
static int host_zones_free(unsigned int q, const unsigned char *s)
{
    return s[4] == HOST_ZONE_MONSTER ? duel_count_free_monster_zones(q) : duel_count_free_st_zones(q);
}

/* Up to n free zones of player q, first the outer ones, are closed for as long as card a is there. */
static void host_block(DuelAct *a, unsigned int q, const unsigned char *s, int n)
{
    static const unsigned char order[] = { 4, 0, 3, 1, 2 };
    unsigned int zones = 0;
    int i, first = s[4] == HOST_ZONE_MONSTER ? 0 : 5;

    for (i = 0; i < 5 && n > 0; i++) {
        int z = first + order[i];

        if (duel.players[q & 1].field[z].card.id == 0 && duel_zone_usable(q, z)) {
            zones |= 1u << (z + (q & 1) * 16);
            n--;
        }
    }
    for (i = 0; i < HOST_BLOCKS && host_blocks[i].uid != 0; i++) {
    }
    if (zones != 0 && i < HOST_BLOCKS) {
        host_blocks[i].uid = a->uid;
        host_blocks[i].zones = zones;
    }
}

/* The two zones are one above the other, for both players: the opponent looks from the other side. */
static int host_same_column(const HostRef *r, const HostRef *of)
{
    int x = r->zone % 5, y = of->zone % 5;

    return r->zone <= 9 && of->zone <= 9 && (r->p == of->p ? x == y : x == 4 - y);
}
#endif
