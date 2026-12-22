#include "duel_solo.h"

#include <string.h>

#include "../../ai/legal/ai_legal.h"
#include "../../core/execution/turn/duel_turn.h"

#define PHASE_MAIN 0u
#define PHASE_BATTLE 1u
#define PHASE_ROUNDS 64u

int32_t solo_card_atk(uint32_t instance)
{
    uint32_t d = (instance - 1u) % 10u + 1u;
    return (int32_t)(400u + d * 200u);
}

int32_t solo_card_def(uint32_t instance)
{
    uint32_t d = (instance - 1u) % 10u + 1u;
    return (int32_t)(2600u - d * 200u);
}

static ZoneId zone(uint32_t player, ZoneKind kind)
{
    ZoneId z;
    z.player = (uint8_t)player;
    z.kind = (uint8_t)kind;
    return z;
}

static int ev(SoloDuel *d, uint16_t kind, uint32_t actor, uint32_t v0, uint32_t v1)
{
    Journal *j = &d->core.journal;
    if (journal_begin(j) != JOURNAL_OK) {
        return 0;
    }
    if (journal_append(j, kind, (uint8_t)actor, v0, v1, NULL) != JOURNAL_OK || journal_commit(j) != JOURNAL_OK) {
        journal_discard(j);
        return 0;
    }
    return 1;
}

static void mix(uint32_t *h, uint32_t v)
{
    uint32_t b;
    for (b = 0u; b < 4u; b++) {
        *h ^= (v >> (8u * b)) & 0xFFu;
        *h *= 16777619u;
    }
}

static void finish(SoloDuel *d, uint32_t winner, SoloReason reason)
{
    d->over = 1u;
    d->winner = winner;
    d->reason = (uint32_t)reason;
}

/* ---- setup ---- */

static int setup(SoloDuel *d, const SoloConfig *c)
{
    uint32_t p;
    uint32_t i;
    memset(d, 0, sizeof *d);
    core_init(&d->core);
    if (zones_init(&d->zones, 2u) != ZONES_OK || rng_init(&d->rng, c->seed) != RNG_OK || rng_init(&d->ai_rng[0], c->ai_seed[0]) != RNG_OK ||
        rng_init(&d->ai_rng[1], c->ai_seed[1]) != RNG_OK) {
        return 0;
    }
    d->lp[0] = SOLO_START_LP;
    d->lp[1] = SOLO_START_LP;
    d->next_decision = 1u;
    d->legal_digest = 2166136261u;
    d->first_ai_only = c->first_ai_only;
    for (p = 0u; p < 2u; p++) {
        uint32_t order[SOLO_DECK_SIZE];
        for (i = 0u; i < SOLO_DECK_SIZE; i++) {
            order[i] = p * SOLO_DECK_SIZE + i + 1u;
        }
        for (i = SOLO_DECK_SIZE - 1u; i > 0u; i--) {      /* Fisher-Yates, one recorded draw per swap */
            uint32_t k = 0u;
            uint32_t t;
            if (journal_begin(&d->core.journal) != JOURNAL_OK) {
                return 0;
            }
            if (rngrec_draw_below(&d->rng, &d->core.journal, i + 1u, &k) != RNGREC_OK || journal_commit(&d->core.journal) != JOURNAL_OK) {
                journal_discard(&d->core.journal);
                return 0;
            }
            t = order[i];
            order[i] = order[k];
            order[k] = t;
        }
        for (i = 0u; i < SOLO_DECK_SIZE; i++) {
            InstanceId inst;
            inst.value = order[i];
            d->atk[inst.value] = solo_card_atk(inst.value);
            d->def[inst.value] = solo_card_def(inst.value);
            if (zones_place(&d->zones, inst, zone(p, ZONE_DECK), i) != ZONES_OK) {
                return 0;
            }
        }
    }
    return 1;
}

static int draw_card(SoloDuel *d, uint32_t player)
{
    InstanceId top;
    ZoneId deck = zone(player, ZONE_DECK);
    ZoneId hand = zone(player, ZONE_HAND);
    if (zones_count(&d->zones, deck) == 0u) {
        finish(d, 1u - player, SOLO_REASON_DECK_OUT);
        return 1;
    }
    if (zones_at(&d->zones, deck, 0u, &top) != ZONES_OK || zones_move(&d->zones, top, hand, zones_count(&d->zones, hand)) != ZONES_OK) {
        return 0;
    }
    return ev(d, (uint16_t)SOLO_EV_DRAW, player, top.value, player);
}

/* ---- decisions ---- */

static int first_free_slot(const SoloDuel *d, uint32_t player, uint32_t *slot)
{
    uint32_t s;
    for (s = 0u; s < zones_capacity(ZONE_MONSTER); s++) {
        InstanceId x;
        if (zones_at(&d->zones, zone(player, ZONE_MONSTER), s, &x) != ZONES_OK) {
            *slot = s;
            return 1;
        }
    }
    return 0;
}

static void add_choice(DecisionRequest *r, uint16_t kind, uint32_t instance, uint32_t amount)
{
    if (r->count < LEGAL_MAX_CHOICES) {
        r->choice[r->count].kind = kind;
        r->choice[r->count].instance = instance;
        r->choice[r->count].amount = amount;
        r->count++;
    }
}

static void build_request(const SoloDuel *d, uint32_t player, uint32_t phase, DecisionRequest *r)
{
    uint32_t i;
    uint32_t s;
    memset(r, 0, sizeof *r);
    r->optional = true;
    if (phase == PHASE_MAIN) {
        uint32_t slot = 0u;
        if (d->summoned == 0u && first_free_slot(d, player, &slot)) {
            ZoneId hand = zone(player, ZONE_HAND);
            for (i = 0u; i < zones_count(&d->zones, hand); i++) {
                InstanceId x;
                if (zones_at(&d->zones, hand, i, &x) == ZONES_OK) {
                    add_choice(r, (uint16_t)SOLO_CH_SUMMON_ATK, x.value, slot);
                    add_choice(r, (uint16_t)SOLO_CH_SUMMON_DEF, x.value, slot);
                }
            }
        }
        return;
    }
    for (s = 0u; s < zones_capacity(ZONE_MONSTER); s++) {
        InstanceId me;
        uint32_t t;
        uint32_t any = 0u;
        if (zones_at(&d->zones, zone(player, ZONE_MONSTER), s, &me) != ZONES_OK || d->position[me.value] != SOLO_POS_ATTACK ||
            d->attacked[me.value] != 0u) {
            continue;
        }
        for (t = 0u; t < zones_capacity(ZONE_MONSTER); t++) {
            InstanceId foe;
            if (zones_at(&d->zones, zone(1u - player, ZONE_MONSTER), t, &foe) == ZONES_OK) {
                add_choice(r, (uint16_t)SOLO_CH_ATTACK, me.value, t + 1u);
                any = 1u;
            }
        }
        if (any == 0u) {
            add_choice(r, (uint16_t)SOLO_CH_ATTACK, me.value, 0u);
        }
    }
}

static void digest_list(SoloDuel *d, const LegalList *l)
{
    uint32_t i;
    mix(&d->legal_digest, l->count);
    for (i = 0u; i < l->count; i++) {
        mix(&d->legal_digest, l->action[i].kind);
        mix(&d->legal_digest, l->action[i].token);
        mix(&d->legal_digest, l->action[i].amount);
    }
}

static void destroy(SoloDuel *d, InstanceId inst, uint32_t player, int *ok)
{
    ZoneId gy = zone(player, ZONE_GRAVEYARD);
    if (zones_move(&d->zones, inst, gy, zones_count(&d->zones, gy)) != ZONES_OK || !ev(d, (uint16_t)SOLO_EV_DESTROY, player, inst.value, player)) {
        *ok = 0;
    }
}

static int apply_summon(SoloDuel *d, uint32_t player, const Action *a)
{
    InstanceId inst;
    uint32_t pos = (a->kind == SOLO_CH_SUMMON_ATK) ? (uint32_t)SOLO_POS_ATTACK : (uint32_t)SOLO_POS_DEFENSE;
    inst.value = a->param[0];
    if (zones_move(&d->zones, inst, zone(player, ZONE_MONSTER), a->param[1]) != ZONES_OK) {
        return 0;
    }
    d->position[inst.value] = (uint8_t)pos;
    d->summoned = 1u;
    return ev(d, (uint16_t)SOLO_EV_SUMMON, player, inst.value, a->param[1] | (pos << 8));
}

static int apply_attack(SoloDuel *d, uint32_t player, const Action *a)
{
    InstanceId me;
    InstanceId foe;
    DamageStepState st;
    DamageOutcome out;
    TargetMode mode = TARGET_DIRECT;
    int32_t value = 0;
    int ok = 1;
    uint32_t guard;
    me.value = a->param[0];
    foe.value = 0u;
    if (a->param[1] > 0u) {
        if (zones_at(&d->zones, zone(1u - player, ZONE_MONSTER), a->param[1] - 1u, &foe) != ZONES_OK) {
            return 0;
        }
        mode = (d->position[foe.value] == SOLO_POS_DEFENSE) ? TARGET_DEFENSE : TARGET_ATTACK;
        value = (mode == TARGET_DEFENSE) ? d->def[foe.value] : d->atk[foe.value];
    }
    d->attacked[me.value] = 1u;
    if (!ev(d, (uint16_t)SOLO_EV_ATTACK, player, me.value, foe.value) ||
        dmg_begin(&st, (uint8_t)player, (uint8_t)(1u - player), mode) != DMG_OK) {
        return 0;
    }
    for (guard = 0u; guard < 8u && st.step != DS_DONE; guard++) {
        if (dmg_advance(&st, d->atk[me.value], value) != DMG_OK) {
            return 0;
        }
    }
    if (dmg_outcome(&st, &out) != DMG_OK) {
        return 0;
    }
    if (out.damage > 0u) {
        uint32_t who = out.damaged_player;
        d->lp[who] -= (int32_t)out.damage;
        if (d->lp[who] < 0) {
            d->lp[who] = 0;
        }
        if (!ev(d, (uint16_t)SOLO_EV_DAMAGE, who, out.damage, (uint32_t)d->lp[who])) {
            return 0;
        }
    }
    if (out.target_destroyed != 0u && foe.value != 0u) {
        destroy(d, foe, 1u - player, &ok);
    }
    if (out.attacker_destroyed != 0u) {
        destroy(d, me, player, &ok);
    }
    if (!ok) {
        return 0;
    }
    if (d->lp[0] == 0) {
        finish(d, 1u, SOLO_REASON_LIFE_POINTS);
    } else if (d->lp[1] == 0) {
        finish(d, 0u, SOLO_REASON_LIFE_POINTS);
    }
    return 1;
}

/* Asks the deciding player until the phase has nothing left or the player declines. Returns 0 on an engine error. */
static int run_phase(SoloDuel *d, uint32_t player, uint32_t phase)
{
    uint32_t round;
    for (round = 0u; round < PHASE_ROUNDS && d->over == 0u; round++) {
        static DecisionRequest req;
        static LegalList list;
        PlayerId who;
        DecisionId id;
        SubmittedDecision sub;
        Action act;
        uint32_t index = 0u;
        AiStatus ai;
        build_request(d, player, phase, &req);
        if (req.count == 0u) {
            return 1;
        }
        who.value = (uint8_t)player;
        id.value = d->next_decision++;
        if (core_open_decision(&d->core, id, who) != SUBMIT_OK) {
            return 0;
        }
        req.id = id;
        req.actor = who;
        req.revision = d->core.pending.revision;
        if (legal_build(&d->core.pending, &req, &d->zones, who, &list) != LEGAL_OK) {
            return 0;
        }
        digest_list(d, &list);
        ai = (d->first_ai_only != 0u) ? ai_choose_first(&list, &index) : ai_choose_seeded(&list, &d->ai_rng[player], &index);
        if (ai != AI_OK || legal_to_action(&req, &list, index, &act) != LEGAL_OK) {
            return 0;
        }
        sub.id = id;
        sub.revision = req.revision;
        sub.actor = who;
        if (duel_submit(&d->core, &sub, &act, NULL) != SUBMIT_OK) {
            return 0;
        }
        d->decisions++;
        if (act.kind == LEGAL_KIND_DECLINE) {
            return 1;
        }
        if (act.kind == SOLO_CH_ATTACK ? !apply_attack(d, player, &act) : !apply_summon(d, player, &act)) {
            return 0;
        }
    }
    return 1;
}

static int play_turn(SoloDuel *d, uint32_t turn)
{
    uint32_t player = (turn - 1u) % 2u;
    uint32_t i;
    d->summoned = 0u;
    for (i = 0u; i <= IDS_MAX_INSTANCES; i++) {
        d->attacked[i] = 0u;
    }
    if (!ev(d, (uint16_t)SOLO_EV_TURN, player, turn, player)) {
        return 0;
    }
    if (turn > 1u && !draw_card(d, player)) {
        return 0;
    }
    if (d->over != 0u) {
        return 1;
    }
    if (!run_phase(d, player, PHASE_MAIN)) {
        return 0;
    }
    if (d->over == 0u && turn >= 2u && !run_phase(d, player, PHASE_BATTLE)) {
        return 0;
    }
    return 1;
}

SoloStatus solo_play(SoloDuel *duel, const SoloConfig *config, SoloResult *result)
{
    uint32_t turn = 0u;
    uint32_t p;
    uint32_t i;
    int ok = 1;
    if (duel == NULL || config == NULL || result == NULL || config->max_turns == 0u || config->max_turns > SOLO_MAX_TURNS_LIMIT) {
        return SOLO_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof *result);
    if (!setup(duel, config)) {
        return SOLO_ENGINE_ERROR;
    }
    for (p = 0u; p < 2u && ok; p++) {
        for (i = 0u; i < SOLO_HAND_SIZE && ok; i++) {
            ok = draw_card(duel, p);
        }
    }
    while (ok && duel->over == 0u && turn < config->max_turns) {
        turn++;
        ok = play_turn(duel, turn);
    }
    if (ok && duel->over == 0u) {         /* the turn limit is decided by life points: a higher total wins, equal totals draw */
        finish(duel, duel->lp[0] > duel->lp[1] ? 0u : (duel->lp[1] > duel->lp[0] ? 1u : 2u), SOLO_REASON_TURN_LIMIT);
    }
    if (ok) {
        ok = ev(duel, (uint16_t)SOLO_EV_RESULT, 0u, duel->winner, duel->reason);
    }
    result->winner = duel->winner;
    result->reason = duel->reason;
    result->turns = turn;
    result->decisions = duel->decisions;
    result->events = journal_count(&duel->core.journal);
    result->digest = turn_digest(&duel->core.journal);
    result->legal_digest = duel->legal_digest;
    result->rng_cursor = duel->rng.cursor;
    result->lp[0] = duel->lp[0];
    result->lp[1] = duel->lp[1];
    return ok ? SOLO_OK : SOLO_ENGINE_ERROR;
}
