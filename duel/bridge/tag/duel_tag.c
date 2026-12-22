#include "duel_tag.h"

#include <string.h>

#include "../../ai/legal/ai_legal.h"
#include "../../core/execution/turn/duel_turn.h"

#define PHASE_MAIN 0u
#define PHASE_BATTLE 1u
#define PHASE_ROUNDS 96u
#define TAG_POS_ATTACK 1u
#define TAG_POS_DEFENSE 2u

/* Team 0 = players 0 and 2, team 1 = players 1 and 3 (teams.h). */
static uint32_t member(uint32_t team, uint32_t n)
{
    return team + 2u * (n % 2u);
}

static uint32_t team_of(uint32_t player)
{
    return player % 2u;
}

uint32_t tag_participant(uint32_t turn)
{
    uint32_t team = (turn - 1u) % 2u;
    uint32_t nth = (turn - 1u) / 2u;
    return member(team, nth);
}

uint32_t tag_owner(uint32_t instance)
{
    return (instance - 1u) / TAG_DECK_SIZE;
}

static int32_t card_atk(uint32_t instance)
{
    uint32_t d = (instance - 1u) % 10u + 1u;
    return (int32_t)(400u + d * 200u);
}

static int32_t card_def(uint32_t instance)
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

static int ev(TagDuel *d, uint16_t kind, uint32_t actor, uint32_t v0, uint32_t v1)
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

static void finish(TagDuel *d, uint32_t winner, TagReason reason)
{
    d->over = 1u;
    d->winner = winner;
    d->reason = (uint32_t)reason;
}

static int setup(TagDuel *d, const TagConfig *c)
{
    uint32_t p;
    uint32_t i;
    memset(d, 0, sizeof *d);
    core_init(&d->core);
    if (zones_init(&d->zones, 4u) != ZONES_OK || teams_layout_init(&d->layout, 4u) != TEAMS_OK || rng_init(&d->rng, c->seed) != RNG_OK) {
        return 0;
    }
    for (p = 0u; p < TAG_PLAYERS; p++) {
        if (rng_init(&d->ai_rng[p], c->ai_seed[p]) != RNG_OK) {
            return 0;
        }
    }
    d->team_lp[0] = TAG_START_LP;
    d->team_lp[1] = TAG_START_LP;
    d->next_decision = 1u;
    d->legal_digest = 2166136261u;
    d->first_ai_only = c->first_ai_only;
    for (p = 0u; p < TAG_PLAYERS; p++) {
        uint32_t order[TAG_DECK_SIZE];
        for (i = 0u; i < TAG_DECK_SIZE; i++) {
            order[i] = p * TAG_DECK_SIZE + i + 1u;
        }
        for (i = TAG_DECK_SIZE - 1u; i > 0u; i--) {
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
        for (i = 0u; i < TAG_DECK_SIZE; i++) {
            InstanceId inst;
            inst.value = order[i];
            d->atk[inst.value] = card_atk(inst.value);
            d->def[inst.value] = card_def(inst.value);
            if (zones_place(&d->zones, inst, zone(p, ZONE_DECK), i) != ZONES_OK) {
                return 0;
            }
        }
    }
    return 1;
}

static int draw_card(TagDuel *d, uint32_t player)
{
    InstanceId top;
    ZoneId deck = zone(player, ZONE_DECK);
    ZoneId hand = zone(player, ZONE_HAND);
    if (zones_count(&d->zones, deck) == 0u) {
        finish(d, 1u - team_of(player), TAG_REASON_DECK_OUT);
        return 1;
    }
    if (zones_at(&d->zones, deck, 0u, &top) != ZONES_OK || zones_move(&d->zones, top, hand, zones_count(&d->zones, hand)) != ZONES_OK) {
        return 0;
    }
    return ev(d, (uint16_t)TAG_EV_DRAW, player, top.value, player);
}

static int first_free_slot(const TagDuel *d, uint32_t player, uint32_t *slot)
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

static void build_request(const TagDuel *d, uint32_t participant, uint32_t phase, DecisionRequest *r)
{
    uint32_t team = team_of(participant);
    uint32_t i;
    uint32_t m;
    uint32_t s;
    memset(r, 0, sizeof *r);
    r->optional = true;
    if (phase == PHASE_MAIN) {
        uint32_t slot = 0u;
        if (d->summoned == 0u && first_free_slot(d, participant, &slot)) {
            ZoneId hand = zone(participant, ZONE_HAND);       /* only the participant's own hand: the partner's stays private */
            for (i = 0u; i < zones_count(&d->zones, hand); i++) {
                InstanceId x;
                if (zones_at(&d->zones, hand, i, &x) == ZONES_OK) {
                    add_choice(r, (uint16_t)TAG_CH_SUMMON_ATK, x.value, slot);
                    add_choice(r, (uint16_t)TAG_CH_SUMMON_DEF, x.value, slot);
                }
            }
        }
        return;
    }
    for (m = 0u; m < 2u; m++) {                                /* attackers: the monsters of both members of the acting team */
        uint32_t mate = member(team, m);
        for (s = 0u; s < zones_capacity(ZONE_MONSTER); s++) {
            InstanceId me;
            uint32_t any = 0u;
            uint32_t o;
            if (zones_at(&d->zones, zone(mate, ZONE_MONSTER), s, &me) != ZONES_OK || d->position[me.value] != TAG_POS_ATTACK ||
                d->attacked[me.value] != 0u) {
                continue;
            }
            for (o = 0u; o < 2u; o++) {                        /* targets: the monsters of both opposing members */
                uint32_t foe_player = member(1u - team, o);
                uint32_t t;
                for (t = 0u; t < zones_capacity(ZONE_MONSTER); t++) {
                    InstanceId foe;
                    if (zones_at(&d->zones, zone(foe_player, ZONE_MONSTER), t, &foe) == ZONES_OK) {
                        add_choice(r, (uint16_t)TAG_CH_ATTACK, me.value, foe.value);
                        any = 1u;
                    }
                }
            }
            if (any == 0u) {
                add_choice(r, (uint16_t)TAG_CH_ATTACK, me.value, 0u);
            }
        }
    }
}

static void digest_list(TagDuel *d, const LegalList *l)
{
    uint32_t i;
    mix(&d->legal_digest, l->count);
    for (i = 0u; i < l->count; i++) {
        mix(&d->legal_digest, l->action[i].kind);
        mix(&d->legal_digest, l->action[i].token);
        mix(&d->legal_digest, l->action[i].amount);
    }
}

/* The five roles of one choice, validated with the team layout. Returns 1 when valid. */
static int check_roles(const TagDuel *d, uint32_t participant, const Choice *c)
{
    DecisionRoles roles;
    TeamId opposing;
    roles.chooser.value = (uint8_t)participant;
    roles.current_participant.value = (uint8_t)participant;
    roles.controller.value = (uint8_t)(c->instance != 0u ? tag_owner(c->instance) : participant);
    opposing.value = (uint8_t)(1u - team_of(participant));
    if (c->kind == TAG_CH_ATTACK && c->amount != 0u) {
        roles.affected_player.value = (uint8_t)tag_owner(c->amount);
    } else {
        roles.affected_player.value = TEAMS_NONE;
    }
    roles.affected_team.value = (c->kind == TAG_CH_ATTACK) ? opposing.value : TEAMS_NONE;
    return teams_roles_validate(&d->layout, &roles) == TEAMS_OK;
}

static void destroy(TagDuel *d, InstanceId inst, int *ok)
{
    uint32_t owner = tag_owner(inst.value);
    ZoneId gy = zone(owner, ZONE_GRAVEYARD);
    if (zones_move(&d->zones, inst, gy, zones_count(&d->zones, gy)) != ZONES_OK || !ev(d, (uint16_t)TAG_EV_DESTROY, owner, inst.value, owner)) {
        *ok = 0;
    }
}

static int apply_summon(TagDuel *d, uint32_t participant, const Action *a)
{
    InstanceId inst;
    uint32_t pos = (a->kind == TAG_CH_SUMMON_ATK) ? TAG_POS_ATTACK : TAG_POS_DEFENSE;
    inst.value = a->param[0];
    if (zones_move(&d->zones, inst, zone(participant, ZONE_MONSTER), a->param[1]) != ZONES_OK) {
        return 0;
    }
    d->position[inst.value] = (uint8_t)pos;
    d->summoned = 1u;
    return ev(d, (uint16_t)TAG_EV_SUMMON, participant, inst.value, a->param[1] | (pos << 8));
}

static int apply_attack(TagDuel *d, uint32_t participant, const Action *a)
{
    uint32_t team = team_of(participant);
    InstanceId me;
    InstanceId foe;
    DamageStepState st;
    DamageOutcome out;
    TargetMode mode = TARGET_DIRECT;
    int32_t value = 0;
    int ok = 1;
    uint32_t guard;
    me.value = a->param[0];
    foe.value = a->param[1];
    if (tag_owner(me.value) != participant) {
        d->partner_attacks++;
    }
    if (foe.value != 0u) {
        mode = (d->position[foe.value] == TAG_POS_DEFENSE) ? TARGET_DEFENSE : TARGET_ATTACK;
        value = (mode == TARGET_DEFENSE) ? d->def[foe.value] : d->atk[foe.value];
    }
    d->attacked[me.value] = 1u;
    if (!ev(d, (uint16_t)TAG_EV_ATTACK, participant, me.value, foe.value) ||
        dmg_begin(&st, (uint8_t)team, (uint8_t)(1u - team), mode) != DMG_OK) {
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
        uint32_t t = out.damaged_player;     /* a TEAM: the damage step was begun with team numbers */
        d->team_lp[t] -= (int32_t)out.damage;
        if (d->team_lp[t] < 0) {
            d->team_lp[t] = 0;
        }
        if (!ev(d, (uint16_t)TAG_EV_DAMAGE, participant, out.damage, t | ((uint32_t)d->team_lp[t] << 8))) {
            return 0;
        }
    }
    if (out.target_destroyed != 0u && foe.value != 0u) {
        destroy(d, foe, &ok);
    }
    if (out.attacker_destroyed != 0u) {
        destroy(d, me, &ok);
    }
    if (!ok) {
        return 0;
    }
    if (d->team_lp[0] == 0) {
        finish(d, 1u, TAG_REASON_LIFE_POINTS);
    } else if (d->team_lp[1] == 0) {
        finish(d, 0u, TAG_REASON_LIFE_POINTS);
    }
    return 1;
}

static int run_phase(TagDuel *d, uint32_t participant, uint32_t phase)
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
        uint32_t i;
        AiStatus ai;
        build_request(d, participant, phase, &req);
        if (req.count == 0u) {
            return 1;
        }
        for (i = 0u; i < req.count; i++) {
            if (!check_roles(d, participant, &req.choice[i])) {
                d->role_errors++;
            }
            if (req.choice[i].kind != TAG_CH_ATTACK && tag_owner(req.choice[i].instance) != participant) {
                d->foreign_hand_choices++;
            }
        }
        who.value = (uint8_t)participant;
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
        ai = (d->first_ai_only != 0u) ? ai_choose_first(&list, &index) : ai_choose_seeded(&list, &d->ai_rng[participant], &index);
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
        if (act.kind == TAG_CH_ATTACK ? !apply_attack(d, participant, &act) : !apply_summon(d, participant, &act)) {
            return 0;
        }
    }
    return 1;
}

static int play_turn(TagDuel *d, uint32_t turn)
{
    uint32_t participant = tag_participant(turn);
    uint32_t team = team_of(participant);
    uint32_t i;
    d->summoned = 0u;
    for (i = 0u; i <= TAG_INSTANCES; i++) {
        d->attacked[i] = 0u;
    }
    if (turn > 2u) {                                    /* the same team's previous turn was turn - 2, with the other partner */
        if (!ev(d, (uint16_t)TAG_EV_ROTATE, participant, turn, tag_participant(turn - 2u))) {
            return 0;
        }
        d->rotations++;
    }
    if (!ev(d, (uint16_t)TAG_EV_TURN, participant, turn, team)) {
        return 0;
    }
    if (turn > 1u && !draw_card(d, participant)) {
        return 0;
    }
    if (d->over != 0u) {
        return 1;
    }
    if (!run_phase(d, participant, PHASE_MAIN)) {
        return 0;
    }
    if (d->over == 0u && turn >= 2u && !run_phase(d, participant, PHASE_BATTLE)) {
        return 0;
    }
    return 1;
}

TagStatus tag_play(TagDuel *duel, const TagConfig *config, TagResult *result)
{
    uint32_t turn = 0u;
    uint32_t p;
    uint32_t i;
    int ok = 1;
    if (duel == NULL || config == NULL || result == NULL || config->max_turns == 0u || config->max_turns > TAG_MAX_TURNS_LIMIT) {
        return TAG_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof *result);
    if (!setup(duel, config)) {
        return TAG_ENGINE_ERROR;
    }
    for (p = 0u; p < TAG_PLAYERS && ok; p++) {
        for (i = 0u; i < TAG_HAND_SIZE && ok; i++) {
            ok = draw_card(duel, p);
        }
    }
    while (ok && duel->over == 0u && turn < config->max_turns) {
        turn++;
        ok = play_turn(duel, turn);
    }
    if (ok && duel->over == 0u) {       /* the turn limit is decided by team life points */
        finish(duel, duel->team_lp[0] > duel->team_lp[1] ? 0u : (duel->team_lp[1] > duel->team_lp[0] ? 1u : 2u), TAG_REASON_TURN_LIMIT);
    }
    if (ok) {
        ok = ev(duel, (uint16_t)TAG_EV_RESULT, 0u, duel->winner, duel->reason);
    }
    result->winner = duel->winner;
    result->reason = duel->reason;
    result->turns = turn;
    result->decisions = duel->decisions;
    result->events = journal_count(&duel->core.journal);
    result->digest = turn_digest(&duel->core.journal);
    result->legal_digest = duel->legal_digest;
    result->rng_cursor = duel->rng.cursor;
    result->rotations = duel->rotations;
    result->partner_attacks = duel->partner_attacks;
    result->foreign_hand_choices = duel->foreign_hand_choices;
    result->role_errors = duel->role_errors;
    result->team_lp[0] = duel->team_lp[0];
    result->team_lp[1] = duel->team_lp[1];
    return ok ? TAG_OK : TAG_ENGINE_ERROR;
}
