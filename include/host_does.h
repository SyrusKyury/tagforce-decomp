#ifndef TFGX_HOST_DOES_H
#define TFGX_HOST_DOES_H
/* What the effect of an activation does, for the effects that answer it. A part of include/host_effects.h.
   Of the cards of the game its own lists say it (src/libduel_eng/effect_live.c); for what they do not have (Special Summons, drawing), the two lists here,
   by the text of the cards. Of a card of the player its program says it, also to the game's own cards. */

/* The cards of the game whose effect or activation Special Summons; those that draw cards. In order. */
static const unsigned short host_summoning[] = {
    0x10E4, 0x114A, 0x1232, 0x124B, 0x125A, 0x125C, 0x1294, 0x12A0, 0x12A1, 0x12A4, 0x12BA, 0x12C5, 0x12CA, 0x12D2, 0x12DE, 0x12EA, 0x1303, 0x1315,
    0x1331, 0x1333, 0x1335, 0x1339, 0x133A, 0x133B, 0x133C, 0x133E, 0x133F, 0x1342, 0x135B, 0x1362, 0x1365, 0x1366, 0x1369, 0x136A, 0x137D, 0x138A,
    0x13A1, 0x13A6, 0x13C7, 0x13ED, 0x13EF, 0x13FC, 0x13FE, 0x13FF, 0x140B, 0x143D, 0x1442, 0x1446, 0x146E, 0x146F, 0x1472, 0x1476, 0x1481, 0x1488,
    0x149C, 0x14A7, 0x14B3, 0x14BA, 0x14C1, 0x14C6, 0x14DD, 0x14F6, 0x1507, 0x1508, 0x151E, 0x1522, 0x1529, 0x152F, 0x1534, 0x1536, 0x153B, 0x1543,
    0x156A, 0x156B, 0x156D, 0x1572, 0x1579, 0x157A, 0x1585, 0x158B, 0x1595, 0x159A, 0x15A3, 0x15AC, 0x15B0, 0x15B3, 0x15B5, 0x15B6, 0x15BC, 0x15C6,
    0x15CE, 0x15CF, 0x15D0, 0x15D1, 0x15D3, 0x15D4, 0x15D5, 0x15D6, 0x15D7, 0x15E0, 0x15E1, 0x15E6, 0x15ED, 0x15F5, 0x15F7, 0x1600, 0x1610, 0x1611,
    0x1612, 0x1619, 0x1620, 0x1631, 0x1636, 0x1642, 0x164F, 0x1653, 0x1655, 0x165A, 0x165B, 0x166A, 0x1678, 0x167D, 0x167E, 0x168F, 0x1693, 0x1698,
    0x1699, 0x169E, 0x16A4, 0x16BE, 0x16D8, 0x16F6, 0x16F9, 0x16FD, 0x1710, 0x1712, 0x1713, 0x1715, 0x1716, 0x1741, 0x1768, 0x1771, 0x1774, 0x1788,
    0x1791, 0x1795, 0x17A7, 0x17B2, 0x17B7, 0x17BE, 0x17C3, 0x17C5, 0x17C7, 0x17C8, 0x17C9, 0x17CC, 0x17D1, 0x17D2, 0x17D3, 0x17D5, 0x17D7, 0x17D8,
    0x17D9, 0x17DA, 0x17DE, 0x17E5, 0x17E6, 0x17F5, 0x17F8, 0x17F9, 0x1809, 0x180E, 0x1810, 0x1812, 0x1814, 0x1817, 0x1818, 0x1820, 0x1821, 0x1822,
    0x1825, 0x1836, 0x183D, 0x185C, 0x185D, 0x185E, 0x1867, 0x1870, 0x1871, 0x1872, 0x1876, 0x1879, 0x187E, 0x187F, 0x1880, 0x1881, 0x1889, 0x188F,
    0x1895, 0x189A, 0x189E, 0x18A3, 0x18A4, 0x18BC, 0x18C5, 0x18CC, 0x18D4, 0x18EC, 0x18F4, 0x18FE, 0x1900, 0x1907, 0x1908, 0x190A, 0x1916, 0x1917,
    0x1918, 0x191E, 0x1920, 0x1921, 0x1927, 0x192B, 0x1939, 0x1944, 0x194B, 0x194F, 0x1951, 0x195C, 0x1965, 0x1968, 0x1969, 0x1971, 0x1972, 0x1973,
    0x1978, 0x198E, 0x1990, 0x19A5, 0x19A7, 0x19AC, 0x19AF, 0x19B1, 0x19B5, 0x19B6, 0x19CB, 0x19D2, 0x19D7, 0x19D8, 0x19D9, 0x19EC, 0x19F4, 0x19FE,
    0x1A03, 0x1A0C, 0x1A12, 0x1A13, 0x1A17, 0x1A1A, 0x1A1C, 0x1A28, 0x1A2B, 0x1A2C, 0x1A2D, 0x1A2E, 0x1A31, 0x1A36, 0x1A37, 0x1A42, 0x1A50, 0x1A58,
    0x1A5C, 0x1A5D, 0x1A61, 0x1A62, 0x1A64, 0x1A6B, 0x1A6C, 0x1A76, 0x1A7B, 0x1A7C, 0x1A7F, 0x1A8D, 0x1A8F, 0x1A92, 0x1A95, 0x1A98, 0x1A9B, 0x1A9F,
    0x1AA1
};
static const unsigned short host_drawing[] = {
    0x1082, 0x1175, 0x11B1, 0x11C2, 0x11F5, 0x1209, 0x12CC, 0x12D5, 0x12EC, 0x131F, 0x1356, 0x139F, 0x1403, 0x1420, 0x145A, 0x14E2, 0x14E8, 0x14FB,
    0x1501, 0x1533, 0x1539, 0x1548, 0x1563, 0x1567, 0x15AA, 0x15DC, 0x161A, 0x162A, 0x1662, 0x16BB, 0x16BD, 0x16C1, 0x16CD, 0x16D2, 0x16D9, 0x16F7,
    0x16FB, 0x1738, 0x1739, 0x1740, 0x1748, 0x1776, 0x1790, 0x17A5, 0x17D5, 0x17D6, 0x17F3, 0x1801, 0x1839, 0x1841, 0x1847, 0x184E, 0x187D, 0x1888,
    0x18F9, 0x191A, 0x1932, 0x1944, 0x1966, 0x196F, 0x198D, 0x19B7, 0x19C7, 0x1A07, 0x1A0B, 0x1A1F, 0x1A22, 0x1A5B, 0x1A63
};
/* Those that stay on the field do it with a later effect, but these when they are activated. */
static const unsigned short host_summons_at_once[] = { 0x1366, 0x137D, 0x1472, 0x1636, 0x1768, 0x17B7, 0x1809, 0x1880, 0x1881, 0x19D7, 0x1A42, 0x1A9B };

static int host_among(const unsigned short *list, int n, int id)
{
    int i;

    for (i = 0; i < n && list[i] < id; i++) {
    }
    return i < n && list[i] == id;
}
#define HOST_AMONG(list, id) host_among(list, sizeof list / sizeof list[0], id)

/* The zones the cards of action s are in, or can be in (HOST_ZONE_*); chosen: those of the action before. */
static int host_step_zones(DuelAct *b, const unsigned char *g, const unsigned char *s, int first, int chosen)
{
    HostRef r;
    int i, zones = 0;

    if (first && b->n_targets != 0 && s[2] == HOST_PICK_CHOOSE) {
        for (i = 0; i < b->n_targets && i < 5; i++) {
            zones |= host_zone_bit(duel_act_target(b, i) >> 8 & 0xFF);
        }
        return zones;
    }
    switch (s[2]) {
    case HOST_PICK_SELF:
        return host_find_uid(b->uid, &r) ? host_zone_bit(r.zone) : 0;
    case HOST_PICK_CULPRIT:
    case HOST_PICK_OTHER:
        return host_about(b, g[0], s[2] == HOST_PICK_OTHER, &r) ? host_zone_bit(r.zone) : 0;
    case HOST_PICK_EQUIPPED:
        return HOST_ZONE_MONSTER;
    case HOST_PICK_CHOSEN:
        return chosen;
    }
    return s[4];
}

/* What activation b does (HOST_DOES_*), as player p sees it: "you" is p. */
static int host_own_does(DuelAct *b, unsigned int p)
{
    const unsigned char *g = host_program_of(b);
    unsigned int q = host_effect_owner(b);
    int k, does = 0, chosen = 0, zones, hits;

    for (k = 0; g != 0 && k < g[2]; k++) {
        const unsigned char *s = HOST_STEP(g, k);

        if (g[61] && HOST_CHOSEN_STEP(b) >= 0 && HOST_CHOSEN_STEP(b) != k) {
            continue;
        }
        zones = host_step_zones(b, g, s, k == host_first_step(b, g), chosen);
        if (s[2] <= HOST_PICK_RANDOM && s[4] != 0) {
            chosen = zones;
        }
        hits = s[1] == HOST_SIDE_BOTH || (s[1] == HOST_SIDE_SELF) == (p == q);         /* the action is about player p */
        does |= zones & HOST_ZONE_GRAVEYARD ? HOST_DOES_GRAVEYARD : 0;
        switch (s[0]) {
        case HOST_VERB_DESTROY:
            does |= (zones & HOST_ZONE_MONSTER ? HOST_DOES_MONSTER : 0) | (zones & HOST_ZONE_SPELL_TRAP ? HOST_DOES_SPELL_TRAP : 0);
            break;
        case HOST_VERB_DAMAGE:
            does |= HOST_DOES_DAMAGE | (hits ? HOST_DOES_DAMAGE_YOU : 0);
            break;
        case HOST_VERB_DISCARD:
            does |= hits ? HOST_DOES_DISCARD_YOU : 0;
            break;
        case HOST_VERB_DRAW:
            does |= HOST_DOES_DRAW;
            break;
        case HOST_VERB_ATTACH:
            does |= s[4] == HOST_ZONE_MONSTER ? 0 : HOST_DOES_SUMMON;
            break;
        case HOST_VERB_UNION:
            does |= b->zone > 4 ? HOST_DOES_SUMMON : 0;
            break;
        case HOST_VERB_SUMMON:
        case HOST_VERB_TOKEN:
        case HOST_VERB_FUSION:
        case HOST_VERB_RITUAL:
            does |= HOST_DOES_SUMMON;
            break;
        }
    }
    return does;
}

int duel_act_e30c0(DuelAct *a);
int duel_act_e3920(DuelAct *a);
int duel_act_e403c(DuelAct *a);
int duel_act_e4168(DuelAct *a);
int duel_act_e50ec(DuelAct *a);

static int host_does(DuelAct *b, unsigned int p)
{
    int n, does = 0, me = host_effect_owner(b) == p ? 1 : 2;       /* the bit of player p in the answers of the game */
    int stays = !card_is_monster(b->id) && b->b3_4 == 0 && (card_get_prop5_hi(b->id) == 2 || card_get_prop5_hi(b->id) == 3 || card_get_prop5_hi(b->id) == 4);

    if (host_card_slot(b->id) >= 0) {
        return host_own_does(b, p);
    }
    does |= duel_act_e30c0(b) ? HOST_DOES_MONSTER : 0;
    does |= duel_act_e3920(b) >= 2 ? HOST_DOES_SPELL_TRAP : 0;
    n = duel_act_e4168(b);
    does |= (n ? HOST_DOES_DAMAGE : 0) | (n & me ? HOST_DOES_DAMAGE_YOU : 0);
    does |= duel_act_e403c(b) & me ? HOST_DOES_DISCARD_YOU : 0;
    does |= duel_act_e50ec(b) ? HOST_DOES_GRAVEYARD : 0;
    if (HOST_AMONG(host_summoning, b->id) && (!stays || HOST_AMONG(host_summons_at_once, b->id))) {
        does |= HOST_DOES_SUMMON;
    }
    return does | (HOST_AMONG(host_drawing, b->id) && !stays ? HOST_DOES_DRAW : 0);
}

int host_act_does(void *act, int what)
{
    DuelAct *a = act;
    unsigned int q = host_effect_owner(a);
    int own = host_own_does(a, q), foe = host_own_does(a, 1 - q);

    switch (what) {
    case HOST_ASK_MONSTER:
        return (own & HOST_DOES_MONSTER) != 0;
    case HOST_ASK_SPELL_TRAP:
        return !(own & HOST_DOES_SPELL_TRAP) ? 0 : a->n_targets != 0 ? 2 : 4;
    case HOST_ASK_DISCARD:
        return (own & HOST_DOES_DISCARD_YOU ? 1 : 0) | (foe & HOST_DOES_DISCARD_YOU ? 2 : 0);
    case HOST_ASK_DAMAGE:
        return (own & HOST_DOES_DAMAGE_YOU ? 1 : 0) | (foe & HOST_DOES_DAMAGE_YOU ? 2 : 0);
    }
    return 0;
}

/* ---- the battle that is going on, from the declaration of the attack to the end of the damage step */

/* Monster k of it: 0 what attacks, 1 what is attacked; 0 when there is none. */
static int host_battling(int k, HostRef *r)
{
    int z = duel_special.zone[k];

    if (duel.phase != 3 || !(duel.mode & 3) || (k != 0 && duel_special.unk8 != 0) || z < 0 || z > 4) {
        return 0;
    }
    r->p = duel_special.player[k] & 1;
    r->zone = z;
    r->i = 0;
    r->uid = CARD_UID(duel.players[r->p].field[z].card);
    return duel.players[r->p].field[z].card.id != 0 && (k != 0 || r->uid == duel_special.uid);
}

/* One that condition c is about battles now, in the role it says. */
static int host_battle_is(DuelAct *a, unsigned int p, const unsigned char *c, const unsigned char *f)
{
    HostRef r, worn;
    int k;

    if (c[3] == HOST_ROLE_DIRECT && (duel_special.unk8 == 0 || !host_battling(0, &r))) {
        return 0;
    }
    for (k = 0; k < 2; k++) {
        if ((c[3] == HOST_ROLE_TARGET ? k == 0 : c[3] != HOST_ROLE_ANY && k == 1) || !host_battling(k, &r)) {
            continue;
        }
        if (c[1] == 3) {                           /* the card itself, or the monster it is on */
            if (r.uid == a->uid || (host_wearer(a->uid, &worn) && worn.uid == r.uid)) {
                return 1;
            }
        } else if ((c[1] == HOST_SIDE_BOTH || (r.p == p) == (c[1] == HOST_SIDE_SELF)) && host_uid_fits(a, r.uid, f, p)) {
            return 1;
        }
    }
    return 0;
}

/* What program g says about the target of the attack: byte 93, the filter at 116. */
static int host_target_fits(DuelAct *a, const unsigned char *g, unsigned int p)
{
    HostRef r;

    if (g[HOST_PROGRAM_AIMS] == HOST_AIMS_ANY) {
        return 1;
    }
    if (g[HOST_PROGRAM_AIMS] == HOST_AIMS_PLAYER) {
        return duel_special.unk8 != 0;
    }
    return host_battling(1, &r) && (g[HOST_PROGRAM_AIMS] != HOST_AIMS_SELF || r.uid == a->uid) && host_uid_fits(a, r.uid, g + HOST_CAUSE_USED, p);
}

/* The other card of an event: what is attacked, what a monster battles, what did it to a card that is gone. */
static int host_other(DuelAct *a, int when, HostRef *r)
{
    int uid = a->idx & 0x1FF, k;

    switch (when) {
    case HOST_WHEN_THEY_ATTACK:
    case HOST_WHEN_OTHER_ATTACKS:
        return host_battling(1, r);
    case HOST_WHEN_OTHER_BATTLES:
        for (k = 0; k < 2; k++) {
            if (host_battling(k, r) && r->uid == uid) {
                return host_battling(1 - k, r);
            }
        }
        return 0;
    case HOST_WHEN_OTHER_DESTROYED:
    case HOST_WHEN_OTHER_SENT:
    case HOST_WHEN_OTHER_BANISHED:
    case HOST_WHEN_OTHER_TO_HAND:
    case HOST_WHEN_OTHER_TO_DECK:
        return host_moves[uid].uid > 1 && host_moves[uid].uid != uid && host_find_uid(host_moves[uid].uid, r);
    case HOST_WHEN_OTHER_POSITION:
        return host_turns[uid].uid > 1 && host_turns[uid].uid != uid && host_find_uid(host_turns[uid].uid, r);
    }
    return 0;
}

static int host_about(DuelAct *a, int when, int other, HostRef *r)
{
    return other ? host_other(a, when, r) : host_culprit(a, when, r);
}

/* The number of link a of the chain: the next one while it is not in it yet. After a chain: how many it had. */
static int host_link_number(DuelAct *a, const unsigned char *g)
{
    if (g != 0 && g[0] == HOST_WHEN_CHAIN_OVER) {
        return a->idx & 0x1FF;
    }
    return a >= duel_chain.acts && a < duel_chain.acts + 16 ? (int)(a - duel_chain.acts) + 1 : duel_chain.len + 1;
}

void host_battle_counts(void)
{
    HostRef r;
    int k;

    for (k = 0; k < 2; k++) {
        if (host_battling(k, &r)) {
            host_tell(HOST_MOMENT_GONE, -1, r.uid | r.p << 9 | HOST_GONE_BATTLES);
        }
    }
}

void host_chain_over(int n)
{
    int i, others = 0;

    for (i = 0; i < n && i < 16; i++) {            /* one of only such effects would begin the next one, and so on */
        others += duel_chain.acts[i].kind != HOST_MOMENT_GONE || !(duel_chain.acts[i].idx & HOST_GONE_CHAIN);
    }
    if (n > 1 && others != 0) {
        host_tell(HOST_MOMENT_GONE, -1, n | HOST_GONE_CHAIN);
    }
}
#endif
