#ifndef TFGX_HOST_RITES_H
#define TFGX_HOST_RITES_H
/* A Ritual Summon with rules of its own. A part of include/host_effects.h. Where the materials come from is byte 4 (0: the plain one, the game's),
   what becomes of them byte 87 (HOST_CONSUME_*), which monsters it can bring the filter at 16, which materials the filter at 36, where the
   Ritual Monster is byte 12, and byte 13 HOST_BY_LEVEL_EXACT, HOST_OF_BOTH_FIELDS, HOST_WITH_ITSELF. */
#define HOST_RITE_MAX 16
static struct {
    int id, uid, level;                /* the Ritual Monster */
    int n, total, least;
    unsigned short took[HOST_RITE_MAX];
    unsigned int owners;               /* a bit for each player who gave one */
    unsigned int on_field;             /* a bit for each that is Tributed on the field */
} host_rite;
static const unsigned char host_any_card[HOST_FILTER_BYTES] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0xFF, 0xFF };
int duel_0884B078(int text, int n);
unsigned int duel_088D1BBC(DuelAct *a, unsigned int mask);
void duel_0884DB38(int a, int b);
void duel_088C78E0(unsigned int p);
int card_is_attribute9(int id);

/* A card says of itself what it is worth for the Ritual Summon of monster id (HOST_VERB_RITUAL_MATERIAL). */
static int host_rite_says(unsigned int p, int card, int uid, int id, int how)
{
    DuelAct a = { 0 };
    int k, i;

    if (host_card_slot(card) < 0) {
        return 0;
    }
    a.uid = uid;
    a.id = card;
    a.player = p;
    a.zone = 0xB;
    for (i = 0; i < host_card_effects(card) * HOST_PROGRAM_STEPS; i++) {
        const unsigned char *g = host_card_program_at(card, i / HOST_PROGRAM_STEPS);

        k = i % HOST_PROGRAM_STEPS;
        if (g != 0 && g[0] == HOST_WHEN_ALWAYS && k < g[2] && HOST_STEP(g, k)[0] == HOST_VERB_RITUAL_MATERIAL && HOST_STEP(g, k)[12] == how &&
            host_was_fits(&a, 0, id, p, HOST_STEP(g, k) + 36, p, 0) && host_condition(&a, p, g, 0)) {
            return 1;
        }
    }
    return 0;
}

/* For the game's own code about Rituals: the level of this card as the only material of monster id is enough. */
int host_ritual_whole(unsigned int p, int card, int uid, int id)
{
    return host_rite_says(p, card, uid, id, HOST_MATERIAL_WHOLE);
}

/* Player p has a card in the hand or on the field that is enough alone for monster id. */
int host_ritual_whole_any(unsigned int p, int id)
{
    const DuelPlayer *pl = &duel.players[p & 1];
    int i;

    for (i = 0; i < (int)pl->n_hand; i++) {
        if (card_is_monster(pl->hand[i].id) && host_ritual_whole(p, pl->hand[i].id, CARD_UID(pl->hand[i]), id)) {
            return 1;
        }
    }
    for (i = 0; i < 5; i++) {
        if (pl->field[i].card.id != 0 && host_ritual_whole(p, pl->field[i].card.id, CARD_UID(pl->field[i].card), id) && host_tributable(p, p, i) && host_use_ok(p, i, HOST_USE_RITUAL, id) && !duel_slot_immune(p, i, 0)) {
            return 1;
        }
    }
    return 0;
}

static int host_rite_from_grave(unsigned int p, const HostRef *r, int id)
{
    return r->zone == 0xE && r->p == (p & 1) && host_rite_says(p, host_ref_card(r)->id, r->uid, id, HOST_MATERIAL_GRAVEYARD);
}

/* Some of these levels complete the total: with each of them it was not yet enough, or with exact it is just that. */
static int host_rite_sum(unsigned char *of, int top, int left, int least, int exact)
{
    int lv, ok;

    for (lv = top; lv > 0; lv--) {
        if (of[lv] == 0) {
            continue;
        }
        if (lv >= left) {
            if (exact ? lv == left : lv - left < least) {
                return 1;
            }
            continue;
        }
        of[lv]--;
        ok = host_rite_sum(of, lv, left - lv, lv < least ? lv : least, exact);
        of[lv]++;
        if (ok) {
            return 1;
        }
    }
    return 0;
}

static int host_rite_level(unsigned int p, const HostRef *r)
{
    int lv = r->zone <= 4 ? duel_field_level(r->p, r->zone) : duel_list_card_level(r->p, r->uid);

    return lv < 0 ? 0 : lv > 12 ? 12 : lv;
}

/* The card can be a material at all; not what its level is worth. */
static int host_rite_can(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r)
{
    int how = s[87], id = host_ref_card(r)->id, i;

    for (i = 0; i < host_rite.n; i++) {
        if (host_rite.took[i] == r->uid) {
            return 0;
        }
    }
    if (r->uid == host_rite.uid || !card_is_monster(id) || host_rite_level(p, r) == 0 || (r->p != (p & 1) && (r->zone > 4 || (how != 0 && !(s[13] & HOST_OF_BOTH_FIELDS))))) {
        return 0;
    }
    if (r->zone <= 4) {
        if (duel_slot_immune(r->p, r->zone, 0) || (r->p != (p & 1) && !duel.players[r->p].field[r->zone].faceup) ||
            !host_use_ok(r->p, r->zone, HOST_USE_RITUAL, host_rite.id) || (how == 0 ? !host_tributable(p, r->p, r->zone) : duel_field_protected(r->p, r->zone))) {
            return 0;
        }
    } else if (how != 0 || r->zone != 0xB) {
        if (duel_card_protected(id, r->uid) || (r->zone == 0xE && !duel_088DFE24(p, p))) {
            return 0;
        }
    }
    return 1;
}

static int host_rite_free(unsigned int p, const HostRef *r)
{
    return host_rite.n != 0 || duel_count_free_monster_zones(p) != 0 || (r->p == (p & 1) && r->zone <= 4 && duel_zone_usable(p, r->zone));
}

/* The cards that can be the next material of the monster in host_rite, so that others can complete it: into host_offer. */
static int host_rite_offer(DuelAct *a, unsigned int p, const unsigned char *s)
{
    const unsigned char *fits = s[4] != 0 ? s + 36 : host_any_card;
    int zones = s[4] != 0 ? s[4] : HOST_ZONE_HAND | HOST_ZONE_MONSTER, exact = s[13] & HOST_BY_LEVEL_EXACT;
    int left = host_rite.level - host_rite.total, n, k = 0, i, lv;
    HostAsker old = host_ask(a->uid, a);
    unsigned char of[13] = { 0 };

    n = host_collect(a, p, HOST_SIDE_BOTH, zones | HOST_ZONE_GRAVEYARD | HOST_ZONE_MONSTER, host_any_card, 1, host_offer);
    for (i = 0; i < n; i++) {
        HostRef *r = &host_offer[i];
        int bit = r->zone <= 4 ? HOST_ZONE_MONSTER : r->zone == 0xB ? HOST_ZONE_HAND : r->zone == 0xD ? HOST_ZONE_DECK : r->zone == 0xE ? HOST_ZONE_GRAVEYARD : HOST_ZONE_BANISHED;

        if (host_rite_can(a, p, s, r) && (((zones & bit) && host_filter(fits, r, p, 1)) || host_rite_from_grave(p, r, host_rite.id))) {
            host_offer[k++] = *r;
            of[host_rite_level(p, r)]++;
        }
    }
    host_asker = old;
    for (i = 0, n = 0; i < k; i++) {
        HostRef r = host_offer[i];
        int least;

        lv = host_rite_level(p, &r);
        least = host_rite.least < lv ? host_rite.least : lv;
        of[lv]--;
        if (host_rite_free(p, &r) && (!(s[13] & HOST_WITH_ITSELF) || host_rite.n != 0 || r.uid == a->uid) && host_rite.n < HOST_RITE_MAX &&
            ((host_rite.n == 0 && host_ritual_whole(p, host_ref_card(&r)->id, r.uid, host_rite.id)) ||
             (lv >= left ? (exact ? lv == left : lv - left < least) : host_rite_sum(of, 12, left - lv, least, exact)))) {
            host_offer[n++] = r;
        }
        of[lv]++;
    }
    return host_offered = n;
}

static void host_rite_take(unsigned int p, const HostRef *r)
{
    int lv = host_rite_level(p, r);
    DuelCard *c = host_ref_card(r);

    if (host_rite.n == 0 && host_ritual_whole(p, c->id, r->uid, host_rite.id)) {
        lv = lv < host_rite.level ? host_rite.level : lv;
    }
    host_rite.total += lv;
    host_rite.least = lv < host_rite.least ? lv : host_rite.least;
    host_rite.took[host_rite.n++] = r->uid;
    if (r->zone > 4 || !card_is_attribute9(c->id)) {
        host_rite.owners |= 1u << c->owner;
    }
}

static void host_rite_ask(const HostRef *r)
{
    host_rite.id = host_ref_card(r)->id;
    host_rite.uid = r->uid;
    host_rite.level = card_get_level(host_rite.id);
    host_rite.n = host_rite.total = host_rite.owners = 0;
    host_rite.least = 99;
}

/* The Ritual Monsters it can bring now, into host_offer. */
static int host_rite_list(DuelAct *a, unsigned int p, const unsigned char *s)
{
    static HostRef found[60];
    HostAsker old;
    int count = host_collect(a, p, HOST_SIDE_SELF, s[12] != 0 ? s[12] : HOST_ZONE_HAND, host_any_card, 1, host_offer), i, k, n = 0;

    for (i = 0; i < count && n < 60; i++) {
        int id = host_ref_card(&host_offer[i])->id;

        if (card_get_attribute_icon(id) == 2 && card_is_monster(id) && !duel_card_protected(id, -1)) {
            found[n++] = host_offer[i];
        }
    }
    old = host_ask(a->uid, a);
    for (i = 0, k = 0; i < n; i++) {
        if (s[4] == 0 || host_filter(s + 16, &found[i], p, 1)) {
            host_rite_ask(&found[i]);
            if (host_rite_offer(a, p, s) != 0) {
                found[k++] = found[i];
            }
        }
    }
    host_asker = old;
    for (i = 0; i < k; i++) {
        host_offer[i] = found[i];
    }
    return host_offered = k;
}

/* The game's own Ritual Summon does it: a Ritual Spell without rules of its own, and no card of the Graveyard that helps. */
static int host_rite_plain(unsigned int p, const unsigned char *s)
{
    HostRef r;
    int i, k;

    if (s[4] != 0) {
        return 0;
    }
    r.p = p & 1;
    r.zone = 0xE;
    for (i = 0; i < (int)duel.players[p & 1].n_grave; i++) {
        r.i = i;
        r.uid = CARD_UID(duel.players[p & 1].grave[i]);
        for (k = 0; k < (int)duel.players[p & 1].n_hand; k++) {
            int id = duel.players[p & 1].hand[k].id;

            if (card_get_attribute_icon(id) == 2 && host_rite_from_grave(p, &r, id)) {
                return 0;
            }
        }
    }
    return 1;
}

static int host_rite_ready(DuelAct *a, unsigned int p, const unsigned char *s)
{
    return duel_phase_ok2(p) != 0 && duel_count_active(0x13F2) == 0 && host_rite_list(a, p, s) != 0;
}

/* The choices until now, with the cards as they are now. */
static int host_rite_again(DuelAct *a, unsigned int p)
{
    unsigned short took[HOST_RITE_MAX];
    HostRef r;
    int n = host_rite.n, i;

    for (i = 0; i < n; i++) {
        took[i] = host_rite.took[i];
    }
    if (!host_find_uid(host_rite.uid, &r)) {
        return 0;
    }
    host_rite_ask(&r);
    for (i = 0; i < n; i++) {
        if (!host_find_uid(took[i], &r)) {
            return 0;
        }
        host_rite_take(p, &r);
    }
    return 1;
}

/* Material k goes away. Those of the field that are Tributed go together, before. */
static void host_rite_consume(DuelAct *a, unsigned int p, int how, int k)
{
    unsigned char move[HOST_PROGRAM_STEP] = { 0 };
    HostRef r;
    DuelCard *c;

    if (!host_find_uid(host_rite.took[k], &r)) {
        return;
    }
    c = host_ref_card(&r);
    if (r.zone <= 10) {
        duel_act_apply(a, 1u << (r.zone + (r.p & 1) * 16), how == HOST_CONSUME_BANISH ? 0xF : 0xD, HOST_AS_MATERIAL);
    } else if (r.zone == 0xB && how == 0) {
        duel_088CABF4(p, r.i, 1);
    } else if (r.zone == 0xF) {
        host_from_banished(a, p, &r, how);
    } else if (how == HOST_CONSUME_DECK) {
        if (r.zone != 0xD) {
            host_way_consume(p, r.uid, how);
        }
    } else if (r.zone == 0xE) {                    /* from there they are always banished */
        duel_088CB44C(p, c, HOST_AS_MATERIAL);
        host_banished(c, 0);
    } else {
        move[0] = how == HOST_CONSUME_BANISH ? HOST_VERB_BANISH : HOST_VERB_SEND;
        host_apply_pile(a, p, move, &r);
    }
    if (r.zone == 0xD || how == HOST_CONSUME_DECK) {
        host_run.shuffle |= 1u << p;
    }
}

/* One step of it, 0 when it is over. */
static int host_rite_do(DuelAct *a, unsigned int p, const unsigned char *s)
{
    HostRef r;
    unsigned int mask = 0;
    int i, how = s[87];

    switch (host_run.phase) {
    case 0:
        if (!host_rite_ready(a, p, s)) {
            return 0;
        }
        duel_0884ACD8(p, 0x11E);
        host_run.phase = 1;
        return 1;
    case 1:
        if (host_rite_list(a, p, s) == 0) {
            return 0;
        }
        if (host_pick_open(p, a->id)) {
            host_run.phase = 2;
        }
        return 1;
    case 2:
        host_rite_list(a, p, s);
        i = host_chosen();
        if (i == -2) {
            host_run.phase = 1;
            return 1;
        }
        if (i < 0) {
            return 0;
        }
        r = host_offer[i];
        host_rite_ask(&r);
        if (duel_player_type[p] == 0) {
            duel_0884B078(0xCF, host_rite.level);
        }
        host_run.phase = 3;
        return 1;
    case 3:
        if (!host_rite_again(a, p) || host_rite_offer(a, p, s) == 0) {
            return 0;                              /* nothing has been given up yet */
        }
        if (host_pick_open(p, a->id)) {
            host_run.phase = 4;
        }
        return 1;
    case 4:
        if (!host_rite_again(a, p)) {
            return 0;
        }
        host_rite_offer(a, p, s);
        i = host_chosen();
        if (i == -2) {
            host_run.phase = 3;
            return 1;
        }
        if (i < 0) {
            return 0;
        }
        r = host_offer[i];
        host_rite_take(p, &r);
        host_run.phase = host_rite.total < host_rite.level ? 3 : 5;
        host_run.left = 0;
        return 1;
    case 5:
        host_rite.on_field = 0;
        for (i = 0; i < host_rite.n; i++) {
            host_use(host_rite.took[i], p, 0);
            if (how == 0 && host_find_uid(host_rite.took[i], &r) && r.zone <= 10) {
                host_rite.on_field |= 1u << i;
                mask |= 1u << (r.zone + (r.p & 1) * 16);
            }
        }
        host_run.phase = 6;
        host_run.doing = 1;
        if (mask != 0) {
            duel_088D1BBC(a, mask);
        }
        return 1;
    case 6:
        if (host_run.left < host_rite.n) {
            i = host_run.left++;
            if (!(host_rite.on_field >> i & 1)) {
                host_rite_consume(a, p, how, i);
            }
            return 1;
        }
        if (host_find_uid(host_rite.uid, &r) && duel_count_free_monster_zones(p) != 0) {
            host_note_chosen(s, &r);               /* the next actions can be about it */
            duel_088263A8(p, host_ref_card(&r), 1, 1);
            if (duel_player_type[p] == 0) {
                duel_0884DB38(0x24, 1);
            }
        }
        host_run.phase = 7;
        return 1;
    case 7:                                        /* 0x19DA: a card for each player who gave a material */
        if (duel_count_active(0x19DA)) {
            for (i = 0; i < 2; i++) {
                if (host_rite.owners >> (i ? 1 - p : p) & 1) {
                    duel_088C78E0(i ? 1 - p : p);
                }
            }
        }
        host_run.phase = 8;
        return 1;
    }
    return 0;
}
#endif
