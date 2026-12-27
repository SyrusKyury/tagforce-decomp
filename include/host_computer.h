/* The computer player and the player's own cards. The game has a list of its cards with a condition written for each; a card of the player is in none of them.
   Here an effect is weighed instead: what its actions gain for the one who uses it, less what they cost. The unit is about a point of ATK or of life.
   Included by host_effects.h. The computer weighs what it sees: a face-down card of the opponent is worth what one usually is, and nothing here
   looks at the opponent's hand. */
#ifndef HOST_COMPUTER_H
#define HOST_COMPUTER_H

extern int duel_w_0891963C;
int duel_0880AFC4(unsigned int p);                             /* it can use cards of the hand */
int duel_0886981C(DuelAct *a, int b);                          /* a face-up card can be used now; the next one: a Set card, or one of the hand */
int duel_08869ACC(DuelAct *a, int b);
int duel_ai_0882054C(DuelAct *a);

#define HC_WON 1000000
#define HC_CARD 800                    /* a card more in the hand */
#define HC_HIDDEN 1300                 /* what is taken for the ATK of a face-down monster of the opponent */

int host_computer_votes = 3;
static struct { int uid, effect, step; } host_vote;      /* what was best for the card that is activated now */

static int host_votes(unsigned int p) { return duel_player_type[p & 1] == 1 && (host_computer_votes >> (p & 1) & 1); }
static int hc_least(int a, int b) { return a < b ? a : b; }

/* The strength a monster has in a battle as player p sees it. */
static int hc_strength(unsigned int p, unsigned int q, int z)
{
    const DuelSlot *s = &duel.players[q & 1].field[z];
    DuelStats st;

    if (s->card.id == 0) {
        return 0;
    }
    if (s->faceup == 0 && (q & 1) != (p & 1)) {
        return HC_HIDDEN;
    }
    if (s->faceup == 0) {
        return card_get_def(s->card.id);
    }
    duel_field_stats(q, z, &st);
    return s->pos != 0 ? st.def : st.atk;
}

/* What a monster of the player's own cards does to one that attacks it: only what its effects say, and only when they can be used now (include/host_cards.h). */
int host_attack_threat(unsigned int q, int tz, unsigned int p, int z, int *less)
{
    const DuelSlot *slot = &duel.players[q & 1].field[tz];
    DuelAct a = { 0 };
    HostRef attacker = { 0 };
    const unsigned char *g;
    int i, k, threat = HOST_THREAT_NONE;

    *less = 0;
    if (host_card_slot(slot->card.id) < 0) {
        return HOST_THREAT_NONE;
    }
    a.id = slot->card.id;
    a.player = q & 1;
    a.zone = tz;
    a.uid = CARD_UID(slot->card);
    attacker.p = p & 1;
    attacker.zone = z;
    attacker.uid = CARD_UID(duel.players[p & 1].field[z].card);
    for (i = 0; i < HOST_EFFECTS; i++) {
        int role, before, after;

        if ((g = host_card_program_at(a.id, i)) == 0) {
            continue;
        }
        role = g[60] == HOST_ROLE_ANY || g[60] == HOST_ROLE_TARGET;
        before = g[0] == HOST_WHEN_ATTACKED || (g[0] == HOST_WHEN_BATTLES && role);
        after = g[0] == HOST_WHEN_DESTROYED_BATTLE || g[0] == HOST_WHEN_DESTROYED || (g[0] == HOST_WHEN_BATTLED && role);
        if ((!before && !after) || host_limit_used(&a, q, g) || (g[6] != 0 && !host_condition(&a, q, g, 1)) || !host_effect_affordable(&a, q, g)) {
            continue;
        }
        for (k = 0; k < g[2]; k++) {
            const unsigned char *s = HOST_STEP(g, k);
            int self = s[2] == HOST_PICK_SELF, it = s[2] == HOST_PICK_CULPRIT || s[2] == HOST_PICK_OTHER
                || (s[2] <= HOST_PICK_RANDOM && s[1] != HOST_SIDE_SELF && (s[4] & HOST_ZONE_MONSTER));
            int now, n;

            switch (s[0]) {
            case HOST_VERB_DESTROY: case HOST_VERB_BANISH: case HOST_VERB_SEND: case HOST_VERB_TO_HAND: case HOST_VERB_TO_DECK: case HOST_VERB_CONTROL:
                if (it) {
                    threat = before ? HOST_THREAT_TAKEN : threat == HOST_THREAT_NONE ? HOST_THREAT_TRADE : threat;
                }
                break;
            case HOST_VERB_ATK:
                if (!before || (!it && !self) || (self && slot->pos != 0)) {       /* in defense position its DEF counts */
                    break;
                }
                now = self ? hc_strength(p, q, tz) : hc_strength(p, p, z);
                n = host_step_amount(&a, q, s, 1, &attacker);
                n = s[7] >> 1 == 1 ? n - now : s[7] >> 1 == 2 ? now : s[7] >> 1 == 3 ? -now / 2 : n;
                n = self ? n : -n;
                if (n > 0 && threat != HOST_THREAT_TAKEN) {
                    *less += n;
                    threat = HOST_THREAT_LESS;
                }
                break;
            }
        }
    }
    return threat;
}

/* Monster z of q, a card of the player, does something when it is destroyed in battle, or when an effect sends it to the Graveyard. */
int host_gives_back(unsigned int q, int z, int battle, int away)
{
    const DuelSlot *slot = &duel.players[q & 1].field[z];
    DuelAct a = { 0 };
    int i;

    a.id = slot->card.id;
    a.player = q & 1;
    a.zone = z;
    a.uid = CARD_UID(slot->card);
    for (i = 0; i < HOST_EFFECTS && host_card_slot(a.id) >= 0; i++) {
        const unsigned char *g = host_card_program_at(a.id, i);

        if (g != 0 && (g[0] == HOST_WHEN_TO_GRAVEYARD || g[0] == HOST_WHEN_LEAVES || g[0] == HOST_WHEN_DESTROYED || (g[0] == HOST_WHEN_DESTROYED_BATTLE && battle) || (g[0] == HOST_WHEN_DESTROYED_EFFECT && away)) &&
            !host_limit_used(&a, q & 1, g)) {
            return 1;
        }
    }
    return 0;
}

/* How much ATK monster z of p, a card of the player, gives itself when it battles or attacks. */
int host_attack_grows(unsigned int p, int z)
{
    const DuelSlot *slot = &duel.players[p & 1].field[z];
    DuelAct a = { 0 };
    HostRef self = { 0 };
    int i, k, sum = 0;

    if (host_card_slot(slot->card.id) < 0 || slot->faceup == 0) {
        return 0;
    }
    a.id = slot->card.id;
    a.player = self.p = p & 1;
    a.zone = self.zone = z;
    a.uid = self.uid = CARD_UID(slot->card);
    for (i = 0; i < HOST_EFFECTS; i++) {
        const unsigned char *g = host_card_program_at(a.id, i);

        if (g == 0 || !(g[0] == HOST_WHEN_ATTACKS || (g[0] == HOST_WHEN_BATTLES && (g[60] == HOST_ROLE_ANY || g[60] == HOST_ROLE_ATTACKER)))
            || host_limit_used(&a, p & 1, g) || (g[6] != 0 && !host_condition(&a, p & 1, g, 1)) || !host_effect_affordable(&a, p & 1, g)) {
            continue;
        }
        for (k = 0; k < g[2]; k++) {
            const unsigned char *s = HOST_STEP(g, k);
            int n = s[0] == HOST_VERB_ATK && s[2] == HOST_PICK_SELF && s[7] >> 1 == 0 ? host_step_amount(&a, p & 1, s, 1, &self) : 0;

            sum += n > 0 ? n : 0;
        }
    }
    return sum;
}

/* What a card is worth to the player who has it. */
static int hc_worth(unsigned int p, const HostRef *r)
{
    int id = host_ref_card(r)->id, n;

    if (r->zone <= 4) {
        const DuelSlot *s = &duel.players[r->p].field[r->zone];

        n = hc_strength(p, r->p, r->zone);
        if (s->faceup != 0 && s->pos != 0) {       /* it can attack again later */
            DuelStats st;

            duel_field_stats(r->p, r->zone, &st);
            n = st.atk > n ? st.atk : n;
        }
        return n + (host_is_token(id) ? 100 : 500);
    }
    if (r->zone <= 10) {
        return r->p != (p & 1) || duel.players[r->p].field[r->zone].faceup != 0 ? 1000 : 900;
    }
    if (r->zone == 0xB) {
        return r->p != (p & 1) ? HC_CARD : card_is_monster(id) ? 400 + hc_least(card_get_atk(id), 3000) / 4 + (card_get_level(id) > 6 ? -200 : 0) : HC_CARD;
    }
    return 100;
}

static int hc_life(unsigned int p, unsigned int q, int n)      /* player q loses n */
{
    int lp = duel.players[q & 1].lp;

    if (n <= 0) {
        return 0;
    }
    if (n >= lp) {
        return (q & 1) == (p & 1) ? -HC_WON : HC_WON;
    }
    n = n / 2 + n * 2000 / lp;                     /* the fewer are left, the more they are worth */
    return (q & 1) == (p & 1) ? -n : n;
}

/* The strongest monster of q that can be attacked, 0 without one. */
static int hc_strongest(unsigned int p, unsigned int q)
{
    int z, best = 0, n;

    for (z = 0; z < 5; z++) {
        n = hc_strength(p, q, z);
        best = n > best ? n : best;
    }
    return best;
}

/* p's monster of the field gains n ATK now. */
static int hc_atk(unsigned int p, const HostRef *r, int n, int lasts)
{
    unsigned int q = 1 - (r->p & 1);
    int now, top = 0, z, gain = lasts ? n / 2 : 0, turn = duel.turn_player == (r->p & 1);

    if (r->zone > 4 || duel.players[r->p].field[r->zone].faceup == 0) {
        return 0;
    }
    now = hc_strength(p, r->p, r->zone);
    if (duel.phase == 3 || (turn && duel.phase == 2 && duel.turn > 1 && duel.players[r->p].field[r->zone].pos == 0)) {
        for (z = 0; z < 5; z++) {                  /* the best it can beat only now */
            int foe = hc_strength(p, q, z);

            if (foe > 0 && foe >= now && foe < now + n) {
                top = foe + 500 > top ? foe + 500 : top;
            }
        }
        if (top == 0 && duel_count_monsters(q) == 0 && turn) {
            top = n >= (int)duel.players[q].lp - now && now < (int)duel.players[q].lp ? HC_WON : n / 2;
        }
        gain += top;
    }
    return gain;
}

/* An effect takes this card of the opponent: more for a monster that should not be attacked, less for one that a battle removes just as well. */
static int hc_removed(unsigned int p, const HostRef *r, int w)
{
    int beats = r->zone <= 4 && host_votes(p) ? host_battle_beats(p, r->zone) : 0;

    return beats < 0 ? w + 800 : beats > 0 ? w / 2 : w;
}

/* What action s does to card r, for player p. */
static int hc_on_card(DuelAct *a, unsigned int p, const unsigned char *s, const HostRef *r)
{
    int mine = r->p == (p & 1), w = hc_worth(p, r), field = r->zone <= 10, n;
    int sign = mine ? -1 : 1;

    switch (s[0]) {
    case HOST_VERB_DESTROY: case HOST_VERB_BANISH: case HOST_VERB_SEND: case HOST_VERB_DISCARD:
        w = mine ? w : hc_removed(p, r, w);
        if (field || r->zone == 0xB) {
            return sign * w;
        }
        return r->zone == 0xD ? (s[0] == HOST_VERB_BANISH ? sign * 30 : -sign * 100) : r->zone == 0xE ? sign * 120 : 0;
    case HOST_VERB_TO_HAND:
        if (field) {
            return mine ? 500 - w : hc_removed(p, r, w) - 600;
        }
        if (mine && r->zone >= 0xD && hp_on(p)) {              /* its own, from the deck or the Graveyard: what it can become */
            return HC_CARD + hp_gain(p, host_ref_card(r)) / 5;
        }
        return -sign * (HC_CARD + (card_is_monster(host_ref_card(r)->id) ? hc_least(card_get_atk(host_ref_card(r)->id), 3000) / 10 : 100));
    case HOST_VERB_TO_DECK:
        return field || r->zone == 0xB ? sign * (mine ? w : hc_removed(p, r, w)) : sign * 60;
    case HOST_VERB_SUMMON:
        n = hc_least(card_get_atk(host_ref_card(r)->id), 6000);
        n = (n < 0 ? 1000 : n) + 500;
        n = r->zone == 0xB && mine ? n - w : n;
        return s[63] ? -n : n;
    case HOST_VERB_CONTROL:
        return mine ? -2 * w : (s[7] & 1 ? 2 * w : duel.turn_player == p && duel.phase == 2 ? w : 100);
    case HOST_VERB_ATK: case HOST_VERB_DEF:
        n = host_step_amount(a, p, s, 1, r);
        if (s[7] >> 1) {                           /* set, doubled or halved */
            int now = hc_strength(p, r->p, r->zone);

            n = s[7] >> 1 == 1 ? n - now : s[7] >> 1 == 2 ? now : -now / 2;
        }
        if (s[0] == HOST_VERB_DEF) {
            return -sign * n / 5;
        }
        return n >= 0 ? -sign * hc_atk(p, r, n, s[7] & 1) : sign * hc_least(-n, w) * 2 / 3;
    case HOST_VERB_DISABLE: case HOST_VERB_FACE_DOWN:
        return sign * (!mine && field && host_votes(p) && r->zone <= 4 && host_battle_beats(p, r->zone) < 0 ? 1200 : 400);      /* then it can be attacked */
    case HOST_VERB_POSITION:
        return field && hc_strength(p, r->p, r->zone) > hc_strongest(p, 1 - r->p) ? sign * 500 : sign * 50;
    case HOST_VERB_COPY:
        return w / 3;
    case HOST_VERB_ATTACK_AGAIN:
        return mine ? hc_strength(p, r->p, r->zone) * 2 / 3 : 0;
    case HOST_VERB_EQUIP: case HOST_VERB_WEAR: case HOST_VERB_UNION: case HOST_VERB_ATTACH: case HOST_VERB_RULE: case HOST_VERB_IMMUNE: case HOST_VERB_GIVE:
        return 600;                                /* whoever wrote the card knows what for */
    case HOST_VERB_PLACE: case HOST_VERB_LAY:
        return mine ? 500 : 700;
    case HOST_VERB_CHOOSE: case HOST_VERB_REVEAL:
        return 0;
    }
    return 100;
}

/* The cards action s can take: the best of them for player p first; their number. */
static HostRef hc_cards[HOST_REFS];
static int hc_gain[HOST_REFS];
static int hc_find(DuelAct *a, unsigned int p, const unsigned char *g, const unsigned char *s)
{
    int n = 0, i, k;
    HostRef r;

    switch (s[2]) {
    case HOST_PICK_SELF:
        n = host_self_ref(a, &hc_cards[0]);
        break;
    case HOST_PICK_CULPRIT:
        n = host_culprit(a, g[0], &hc_cards[0]);
        break;
    case HOST_PICK_OTHER:
        n = host_about(a, g[0], 1, &hc_cards[0]);
        break;
    case HOST_PICK_CHOOSE: case HOST_PICK_ALL: case HOST_PICK_RANDOM:
        n = host_step_cards(a, p, s, 0);
        for (i = 0; i < n; i++) {
            hc_cards[i] = host_offer[i];
        }
        break;
    }
    n = n > 0 && hc_cards[0].zone <= 0xF ? n : 0;  /* not one that is between two zones */
    for (i = 0; i < n; i++) {
        hc_gain[i] = hc_on_card(a, p, s, &hc_cards[i]);
        r = hc_cards[i];
        for (k = i; k > 0 && hc_gain[k - 1] < hc_gain[k]; k--) {
            int g0 = hc_gain[k];

            hc_gain[k] = hc_gain[k - 1];
            hc_cards[k] = hc_cards[k - 1];
            hc_gain[k - 1] = g0;
            hc_cards[k - 1] = r;
        }
    }
    return n;
}

static int hc_link(DuelAct *b, unsigned int p);
static int hc_paid;                    /* the effect is on the chain: its cost and its card are gone already */
/* What action s gains for player p. first: the cards of the action that chooses, for those after it. */
static int hc_step(DuelAct *a, DuelAct *b, unsigned int p, const unsigned char *g, const unsigned char *s, HostRef *chosen, int *n_chosen)
{
    int q, n = 0, i, k, total = 0;

    switch (s[0]) {
    case HOST_VERB_DAMAGE: case HOST_VERB_PAY:
    case HOST_VERB_GAIN_LP: case HOST_VERB_DRAW: case HOST_VERB_MILL: case HOST_VERB_LIFE: case HOST_VERB_FORBID:
        n = host_step_amount(a, p, s, 1, 0);
        for (q = 0; q < 2; q++) {
            int mine = q == (int)(p & 1);
            const DuelPlayer *o = &duel.players[q];

            if (s[0] == HOST_VERB_PAY ? !mine : s[1] != HOST_SIDE_BOTH && s[1] != (mine ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT)) {
                continue;
            }
            switch (s[0]) {
            case HOST_VERB_DAMAGE: case HOST_VERB_PAY:
                total += hc_life(p, q, n);
                break;
            case HOST_VERB_GAIN_LP:
                total += (mine ? 1 : -1) * (n / 4 + (o->lp < 3000 ? n / 2 : 0));
                break;
            case HOST_VERB_DRAW:
                total += (mine ? 1 : -1) * ((int)o->n_d < n ? -HC_WON : (int)o->n_d < n + 3 ? -HC_CARD : n * HC_CARD);
                break;
            case HOST_VERB_MILL:
                total += (mine ? -1 : 1) * ((int)o->n_d <= n ? HC_WON / 2 : mine ? -20 * n : 20 * n);
                break;
            case HOST_VERB_LIFE:
                k = s[7] >> 1 == 1 ? n - (int)o->lp : s[7] >> 1 == 2 ? (int)o->lp : -(int)o->lp / 2;
                total += k > 0 ? (mine ? k / 3 : -k / 3) : hc_life(p, q, -k);
                break;
            case HOST_VERB_FORBID:
                total += mine ? -500 : 700;
            }
        }
        return total;
    case HOST_VERB_TOKEN:
        n = (s[3] ? s[3] : 1) * (hc_least(HOST_S16(s + 8), 5000) + 300);
        return s[1] == HOST_SIDE_OPPONENT ? -n : n;
    case HOST_VERB_BECOMES:
        return HOST_S16(s + 8) + 300;
    case HOST_VERB_NEGATE:
        return b != 0 ? hc_link(b, p) : 0;
    case HOST_VERB_NEGATE_SUMMON:
        return 1500;
    case HOST_VERB_NEGATE_ATTACK: case HOST_VERB_END_BATTLE: {
        unsigned int from = duel_special.player[0] & 1;
        int atk = hc_strength(p, from, duel_special.zone[0]), foe = duel_atk_tz >= 0 && duel_atk_tz < 5 ? hc_strength(p, 1 - from, duel_atk_tz) : 0;

        if (from == (p & 1)) {
            return -1000;
        }
        return foe == 0 ? -hc_life(p, p, atk) : atk > foe ? foe + 500 : -500;
    }
    case HOST_VERB_FUSION: case HOST_VERB_RITUAL:
        return 1800;
    case HOST_VERB_WIN:
        return s[1] == HOST_SIDE_OPPONENT ? -HC_WON : HC_WON;
    case HOST_VERB_COUNTER:
        return 200;
    case HOST_VERB_LOOK_HAND: case HOST_VERB_LOOK_DECK: case HOST_VERB_ORDER: case HOST_VERB_REVEAL: case HOST_VERB_DECLARE: case HOST_VERB_THROW:
        return 60;
    case HOST_VERB_NOTHING: case HOST_VERB_CHOOSE:
        break;
    case HOST_VERB_MORE_SUMMONS:
        for (i = 0; i < (int)duel.players[p & 1].n_hand; i++) {
            n += card_is_monster(duel.players[p & 1].hand[i].id) && card_get_level(duel.players[p & 1].hand[i].id) < 5;
        }
        return n > 0 ? 700 : -100;
    case HOST_VERB_DAMAGE_RULE: case HOST_VERB_HAND_LIMIT: case HOST_VERB_DRAW_MORE: case HOST_VERB_BLOCK: case HOST_VERB_ONE_KIND:
        return 400;
    }
    if (s[2] == HOST_PICK_CHOSEN) {                /* those an action before has chosen: as it would choose them for this one */
        for (i = 0; i < *n_chosen; i++) {
            total += hc_on_card(a, p, s, &chosen[i]);
        }
        return total;
    }
    n = hc_find(a, p, g, s);
    k = s[2] == HOST_PICK_CHOOSE || s[2] == HOST_PICK_RANDOM ? hc_least(host_step_count(a, p, s), n) : n;
    for (i = 0; i < n && (s[2] == HOST_PICK_RANDOM || i < k); i++) {
        if (s[2] == HOST_PICK_CHOOSE && s[89] && i > 0 && hc_gain[i] <= 0) {
            k = i;                                 /* "up to": no more than are good */
            break;
        }
        total += hc_gain[i];
        if (i < 5) {
            chosen[i] = hc_cards[i];
        }
    }
    *n_chosen = hc_least(k, 5);
    return s[2] == HOST_PICK_RANDOM && n > 0 ? total * k / n : total;
}

/* What one of the ways to pay takes: the cheapest cards. */
static int hc_costs(DuelAct *a, unsigned int p, const unsigned char *g)
{
    int first, i, k, j, best = HC_WON;
    HostRef self;

    if (host_costs_n(g) == 0) {
        return HOST_U16(g + 62) ? -hc_life(p, p, HOST_U16(g + 62)) : 0;
    }
    for (first = 0; first < host_costs_n(g); first = host_way_end(g, first)) {
        int total = 0;

        if (!host_way_payable(a, p, g, first)) {
            continue;
        }
        for (i = first; i < host_way_end(g, first); i++) {
            HostCost c = host_cost(g, i);
            int need = c.up_to ? 1 : c.n, used[8] = { 0 };

            switch (c.kind) {
            case HOST_COST_LIFE: total -= hc_life(p, p, c.n); continue;
            case HOST_COST_HALF_LIFE: total -= hc_life(p, p, duel.players[p & 1].lp / 2); continue;
            case HOST_COST_COUNTERS: total += 100 * c.n; continue;
            case HOST_COST_MILL: total += (int)duel.players[p & 1].n_d <= c.n + 3 ? 3000 : 10 * c.n; continue;
            case HOST_COST_SEND_DECK: total -= 50; continue;
            case HOST_COST_REVEAL: total += 30; continue;
            }
            if (host_cost_self(c.kind)) {
                if (host_self_ref(a, &self) && self.zone <= 0xB) {
                    total += c.kind == HOST_COST_SELF_TO_HAND ? hc_worth(p, &self) - 500 : hc_worth(p, &self);
                }
                continue;
            }
            host_cost_cards(a, p, &c, 0, 0);
            for (k = 0; k < need && k < 8 && k < host_offered; k++) {
                int least = HC_WON, at = -1;

                for (j = 0; j < host_offered; j++) {
                    int w = host_offer[j].p == (p & 1) ? hc_worth(p, &host_offer[j]) : -hc_worth(p, &host_offer[j]), t;

                    for (t = 0; t < k && used[t] != host_offer[j].uid; t++) {
                    }
                    if (t == k && w < least) {
                        least = w;
                        at = j;
                    }
                }
                if (at >= 0) {
                    used[k] = host_offer[at].uid;
                    total += c.kind == HOST_COST_TO_HAND ? least - 500 : least;
                }
            }
        }
        best = total < best ? total : best;
    }
    return best;
}

/* Effect n of card a, which is g: what it gains for its player. *step: which action, when one is to be chosen. */
static int hc_effect(DuelAct *a, DuelAct *b, const unsigned char *g, int *step)
{
    unsigned int p = host_effect_owner(a);
    const unsigned char *before = host_asked;
    HostAsker old = host_ask(a->uid, a);
    HostRef chosen[5];
    int k, n, total = 0, best = 0, n_chosen = 0;

    host_asked = g;
    *step = -1;
    for (k = 0; k < g[2]; k++) {
        const unsigned char *s = HOST_STEP(g, k);

        if (g[61] ? !host_step_ready(a, b, p, g, k) : !host_only_now(a, p, g, s, 1)) {
            continue;
        }
        n = hc_step(a, b, p, g, s, chosen, &n_chosen);
        if (s[0] == HOST_VERB_CHOOSE && k + 1 < g[2]) {              /* chosen for what the next action does */
            unsigned char as[HOST_PROGRAM_STEP];

            memcpy(as, s, sizeof as);
            as[0] = HOST_STEP(g, k + 1)[0];
            memcpy(as + 7, HOST_STEP(g, k + 1) + 7, 5);
            hc_step(a, b, p, g, as, chosen, &n_chosen);
        }
        if (HOST_STEP_RESULTS(s)) {
            n /= 2;
        }
        if (g[61]) {
            if (*step < 0 || (g[61] == HOST_THEY_CHOOSE ? n < best : n > best)) {
                best = n;
                *step = k;
            }
        } else {
            total += n;
        }
    }
    total = g[61] ? best : total;
    if (g[12] != 0 && !g[HOST_LUCK_EACH] && total > 0) {             /* a throw decides whether it happens */
        total /= 2;
    }
    total -= hc_paid ? 0 : hc_costs(a, p, g);
    if (!hc_paid && !card_is_monster(a->id) && a->b3_4 == 0 && card_get_prop5_hi(a->id) != 1 && card_get_prop5_hi(a->id) != 2 && card_get_prop5_hi(a->id) != 3) {
        total -= 350;                              /* the card is gone then */
    }
    host_asked = before;
    host_asker = old;
    return total;
}

/* The effect that card a would have now that gains most; HOST_EFFECTS bits of the moment are in a. */
static int hc_card(DuelAct *a, DuelAct *b)
{
    const unsigned char *g;
    int i, n, step, best = -HC_WON * 2;

    host_vote.uid = a->uid;
    host_vote.effect = host_vote.step = -1;
    for (i = 0; (g = host_card_program_nth(a->id, host_act_moment(a), i)) != 0; i++) {
        if (host_effect_done(a, i) || !host_effect_ready(a, b, g, i)) {
            continue;
        }
        n = hc_effect(a, b, g, &step);
        if (n > best) {
            best = n;
            host_vote.effect = i;
            host_vote.step = step;
        }
    }
    return best;
}

/* What it is worth to player p that link b does not happen. */
static int hc_link(DuelAct *b, unsigned int p)
{
    static int inside;
    const unsigned char *g;
    int step, n;

    if ((unsigned int)(b->player ^ b->opp) == (p & 1)) {
        return -1000;
    }
    if (host_card_slot(b->id) < 0 || inside || (g = host_program_of(b)) == 0) {
        return 1200;                               /* a card of the game: nobody has weighed it */
    }
    inside = hc_paid = 1;
    n = hc_effect(b, 0, g, &step);
    inside = hc_paid = 0;
    return n;
}

/* The game asks whether the computer uses card a now; b: the link it would answer. */
int host_computer_wants(void *act, void *link)
{
    DuelAct *a = act;

    if (!host_votes(a->player ^ a->opp)) {
        return 1;
    }
    return hc_card(a, link) > 0;
}

/* What it has used by hand in this turn. Effects that bring each other back would keep it busy for ever. */
#define HC_USES 24
static struct { unsigned int turn; int n; unsigned short ids[HC_USES]; } hc_used;
static int hc_used_up(int id)
{
    int i, n = 0;

    if (hc_used.turn != duel.turn) {
        hc_used.turn = duel.turn;
        hc_used.n = 0;
    }
    for (i = 0; i < hc_used.n; i++) {
        n += hc_used.ids[i] == id;
    }
    return hc_used.n >= HC_USES || n >= 4;
}

/* What Set monster z of p, a card of the player, does when it is flipped is worth something now. */
int host_flip_wanted(unsigned int p, int z)
{
    DuelSlot *s = &duel.players[p & 1].field[z];
    DuelAct t = { 0 };
    int i, step, best = 0;

    t.id = s->card.id;
    t.player = p & 1;
    t.zone = z;
    t.uid = CARD_UID(s->card);
    t.b3_4 = 1;
    for (i = 0; i < HOST_EFFECTS; i++) {
        const unsigned char *g = host_card_program_at(t.id, i);

        if (g != 0 && g[0] == HOST_WHEN_FLIPPED) {
            int n = hc_effect(&t, 0, g, &step);

            best = n > best ? n : best;
        }
    }
    return best > 0;
}

/* The computer Summons card id in a way of its own (does), or could: two cards can give way to each other for ever, so it counts like a use. */
int host_computer_comes(int id, int does)
{
    if (host_card_slot(id) < 0) {
        return 1;
    }
    if (hc_used_up(id)) {
        return 0;
    }
    if (does) {
        hc_used.ids[hc_used.n++] = id;
    }
    return 1;
}

/* The best of all effects the computer can use by hand in its Main Phase is used. 1 when there was one. */
int host_computer_acts(unsigned int p)
{
    DuelPlayer *pl = &duel.players[p & 1];
    int i, n, best = 0, z = -1, at = 0;

    if (!host_votes(p) || (duel.phase != 2 && duel.phase != 4) || duel.turn_player != (p & 1)) {
        return 0;
    }
    for (i = 0; i < 11 + (int)pl->n_hand; i++) {
        DuelAct t = { 0 };

        t.id = i < 11 ? pl->field[i].card.id : pl->hand[i - 11].id;
        if (t.id == 0 || host_card_slot(t.id) < 0 || hc_used_up(t.id) || (i < 11 && ((pl->field[i].flags >> 5 & 1) || (pl->field[i].flags >> 1 & 1))) || (i >= 11 && duel_0880AFC4(p) == 0)) {
            continue;
        }
        t.player = p;
        t.zone = i < 11 ? i : 0xB;
        t.uid = i < 11 ? CARD_UID(pl->field[i].card) : CARD_UID(pl->hand[i - 11]);
        if ((i < 11 && pl->field[i].faceup != 0 ? duel_0886981C(&t, 0) : duel_08869ACC(&t, 0)) == 0 || duel_ai_0882054C(&t) != 0) {
            continue;
        }
        if (!card_is_monster(t.id) && card_get_type(t.id) == 0x17 && i < 11 && pl->field[i].faceup == 0) {
            continue;                              /* a Set Trap waits for its moment */
        }
        n = hc_card(&t, 0);
        if (n > best) {
            best = n;
            z = t.zone;
            at = i < 11 ? 0 : i - 11;
        }
    }
    if (z < 0) {
        return 0;
    }
    hc_used.ids[hc_used.n++] = z == 0xB ? pl->hand[at].id : pl->field[z].card.id;
    duel_ai_player = p;
    duel_08835F34(p, z, at, 3);
    duel_w_0891963C = 1;
    return 1;
}

/* Which effect (shift 8) or action of card a the computer has chosen; -1: it has not weighed them. */
static int hc_chosen(DuelAct *a, DuelAct *b, int action)
{
    if (!host_votes(host_effect_owner(a))) {
        return -1;
    }
    hc_card(a, b);
    if (action) {
        const unsigned char *g = host_program_of(a);
        int step = -1;

        if (g != 0) {
            hc_effect(a, b, g, &step);
        }
        return step;
    }
    return host_vote.effect;
}

/* "You can": the computer does it when it gains something. */
int host_computer_agrees(void *act)
{
    DuelAct *a = act;
    const unsigned char *g = host_card_slot(a->id) >= 0 ? host_program_of(a) : 0;
    int step;

    return g == 0 || !host_votes(host_effect_owner(a)) ? -1 : hc_effect(a, 0, g, &step) > 0;
}

/* The next target of card a on the field, player | zone << 8; -1 no good one is left. */
int host_computer_target(void *act)
{
    DuelAct *a = act;
    const unsigned char *g = host_program_of(a), *s, *before = host_asked;
    unsigned int p = host_effect_owner(a);
    unsigned char as[HOST_PROGRAM_STEP];
    int k, i, n, found = -1;

    if (g == 0 || !host_votes(p) || (k = host_first_step(a, g)) < 0) {
        return -2;
    }
    s = HOST_STEP(g, k);
    memcpy(as, s, sizeof as);
    if (s[0] == HOST_VERB_CHOOSE && k + 1 < g[2]) {
        as[0] = HOST_STEP(g, k + 1)[0];
        memcpy(as + 7, HOST_STEP(g, k + 1) + 7, 5);
    }
    host_asked = g;
    n = hc_find(a, p, g, as);
    host_asked = before;
    for (i = 0; i < n && found < 0; i++) {
        if (hc_cards[i].zone <= 10 && duel_0884E3E4(a, hc_cards[i].p, hc_cards[i].zone) != 0) {
            found = i;
        }
    }
    if (found < 0 || (a->n_targets > 0 && s[89] && hc_gain[found] <= 0)) {
        return -1;
    }
    return hc_cards[found].p | hc_cards[found].zone << 8;
}

/* A choice of cards is open for the computer: the best of host_offer for action s, or without one the cheapest to give up. */
static int hc_pick(unsigned int p)
{
    int i, best = 0, most = 0;

    if (ht_plan != 0 && hc_for != 0) {             /* a trial of another choice: include/host_think.h */
        for (i = 0; i < host_offered; i++) {
            if (ht_better(host_offer[i].zone > 10 ? host_ref_card(&host_offer[i])->id + 64 : host_offer[i].zone + host_offer[i].p * 16 + 1, i == 0)) {
                best = i;
            }
        }
        ht_asked++;
        return best;
    }
    for (i = 0; i < host_offered; i++) {
        int w = hc_for != 0 ? hc_on_card(hc_act, p, hc_for, &host_offer[i]) : host_offer[i].zone == 0xC ? card_get_atk(host_ref_card(&host_offer[i])->id)
              : host_offer[i].p == (p & 1) ? -hc_worth(p, &host_offer[i]) : hc_worth(p, &host_offer[i]);

        if (i == 0 || w > most) {
            most = w;
            best = i;
        }
    }
    return best;
}
#endif
