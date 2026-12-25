#ifndef TFGX_HOST_LINKS_H
#define TFGX_HOST_LINKS_H
/* The cards a card is linked to: "when this card leaves the field, destroy that monster", "that monster cannot attack". A part of include/host_effects.h.
   An action writes a link for each card it takes (HOST_STEP_LINK); it lasts until one of the two leaves its place. A filter asks for it (HOST_WAS_LINKED). */
#define HOST_LINKS 64
static struct { unsigned short from, to; unsigned char ends, fresh; } host_links[HOST_LINKS];
static unsigned char host_had_links[HOST_UIDS];                  /* the card has had one since it came */
/* What happens to a linked card because the other one has left: done when the game asks for cards that go by a rule (host_perishes). */
static struct { unsigned short to, id; unsigned char ends, p; } host_endings[HOST_LINKS];

static void host_links_start(void)
{
    duel_bzero(host_links, sizeof host_links);
    duel_bzero(host_had_links, sizeof host_had_links);
    duel_bzero(host_endings, sizeof host_endings);
}

static int host_linked(int from, int to)
{
    int i;

    for (i = 0; i < HOST_LINKS; i++) {
        if (host_links[i].from == from && host_links[i].to == to && from > 1) {
            return 1;
        }
    }
    return 0;
}

/* fresh: the card has yet to go to the place where the link holds. */
static void host_link_add(int from, int to, int ends, int fresh)
{
    int i;

    if (from <= 1 || to <= 1 || from == to || host_linked(from, to)) {
        return;
    }
    for (i = 0; i < HOST_LINKS && host_links[i].from != 0; i++) {
    }
    if (i < HOST_LINKS) {
        host_links[i].from = from;
        host_links[i].to = to;
        host_links[i].ends = ends;
        host_links[i].fresh = fresh;
        host_had_links[from & (HOST_UIDS - 1)] = 1;
    }
}

/* It has not had one yet: "none left" is not true before the first one. */
static int host_never_linked(int uid) { return !host_had_links[uid & (HOST_UIDS - 1)]; }

/* Card uid, of id, leaves its place; p: who had it. */
static void host_links_leave(int uid, unsigned int p)
{
    int i, k;

    for (i = 0; i < HOST_LINKS; i++) {
        if (host_links[i].to == uid && host_links[i].from != 0) {
            if (host_links[i].fresh) {
                host_links[i].fresh = 0;
            } else {
                host_links[i].from = 0;
            }
        } else if (host_links[i].from == uid && uid != 0) {
            for (k = 0; k < HOST_LINKS && host_endings[k].to != 0; k++) {
            }
            if (host_links[i].ends != HOST_LINK_KEEP && k < HOST_LINKS) {
                host_endings[k].to = host_links[i].to;
                host_endings[k].id = duel.list[uid].id;
                host_endings[k].ends = host_links[i].ends;
                host_endings[k].p = p & 1;
            }
            host_links[i].from = 0;
        }
    }
    host_had_links[uid & (HOST_UIDS - 1)] = 0;
}

/* One ending; 1 when it did something. */
static int host_link_ends(void)
{
    static const unsigned char piles[] = { 0, 0, 0, 0xF, 0xB, 0xD, 0xE };
    HostRef r;
    int i;

    for (i = 0; i < HOST_LINKS; i++) {
        DuelAct t = { 0 };
        int to = host_endings[i].to, ends = host_endings[i].ends;

        if (to == 0) {
            continue;
        }
        host_endings[i].to = 0;
        if (!host_find_uid(to, &r) || r.zone > 10) {
            continue;
        }
        host_acts(0, 0);
        t.player = host_endings[i].p;
        if (ends == HOST_LINK_DESTROY) {
            if (duel_088D1438(r.p, r.zone, 0, host_endings[i].id) != 0) {
                return 1;
            }
        } else if (ends == HOST_LINK_CONTROL) {
            duel_088C89BC(r.p, r.zone, host_endings[i].id, 1);
            return 1;
        } else {
            duel_act_apply(&t, 1u << (r.zone + r.p * 16), piles[ends], 0);
            if (ends == HOST_LINK_DECK) {
                duel_088C78E0(r.uid & 1);
            }
            return 1;
        }
    }
    return 0;
}
#endif
