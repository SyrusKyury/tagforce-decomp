/* Activations, chains, windows and triggers. Called by the main of test_duel_board.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../execution/serialize/duel_serialize.h"
#include "duel_board.h"
#include "duel_board_cp.h"
#include "test_board_effects.h"

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                                  \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define DECK 20u
#define VANILLA 4100u /* level 4, ATK 1000 */

/* Synthetic effect cards. Definitions from 1000 are monsters: 1000 * level + ATK / 10. */
enum {
    KILL = 10, /* spell, 500 LP: destroy 1 opponent monster */
    AMBUSH,    /* trap, on attack: destroy the attacker */
    DENY,      /* counter trap, 1000 LP: negate */
    REVIVE,    /* spell: special summon from the own graveyard */
    BOOST,     /* quick spell: own monster +700 */
    TRADE,     /* spell, discard 1: draw 2 */
    PITFALL,   /* trap, on summon: banish that monster */
    WIPE,      /* spell: destroy every monster */
    BURN,      /* trap: 1000 damage to the opponent, gain 500 */
    BOUNCE,    /* trap: return 1 opponent monster to the hand */
    HEIR,      /* monster: when destroyed, may draw 1 */
    WATCHER,   /* monster: when another card is summoned, 300 damage */
    VOID,      /* monster: cards that go to a graveyard are banished */
    CANNON,    /* monster, 100 LP: 200 damage, once per turn */
    STATUE,    /* monster: special summon only */
    PAIR,      /* spell: destroy 2 opponent monsters, whichever are left */
    GRUDGE,    /* monster: when discarded, gain 100 */
    RETREAT,   /* trap: return 1 own monster to the hand */
    SNIPE,     /* quick spell: destroy 1 opponent Spell or Trap card */
    ECHO,      /* spell: return 1 opponent monster to the hand, then destroy it */
    MOURNER,   /* monster: when another card is destroyed, 300 damage */
    LAST_CARD
};

static DuelSessionState duel, other, scratch;
static uint8_t saved[BOARD_CP_MAX], again[BOARD_CP_MAX];

static void one_target(EffectPlan *e, EffectPool pool, EffectOpKind op) {
    e->pool = (uint8_t)pool;
    e->target_count = 1u;
    e->target_policy = TARGET_POLICY_ALL;
    e->op_count = 1u;
    e->op[0].kind = (uint8_t)op;
}

static void amount_op(EffectPlan *e, EffectOpKind op, EffectSide who, int32_t amount) {
    e->op[e->op_count++] = (EffectOp){(uint8_t)op, (uint8_t)who, amount};
}

static void trigger_on(EffectPlan *e, EventKind event, uint8_t self, uint8_t mandatory) {
    e->timing = EFFECT_TRIGGER;
    e->on.event = (uint8_t)event;
    e->on.self = self;
    e->on.mandatory = mandatory;
}

static int effect_facts(const void *catalog, DefinitionId definition, CardFacts *out) {
    (void)catalog;
    memset(out, 0, sizeof *out);
    EffectPlan *e = &out->effect;
    uint32_t id = definition.value;
    out->is_monster = id >= 1000u || id == HEIR || id == WATCHER || id == VOID || id == CANNON ||
                      id == STATUE || id == GRUDGE || id == MOURNER;
    out->level = id >= 1000u ? id / 1000u : 4u;
    out->atk = id >= 1000u ? (int32_t)(id % 1000u) * 10 : 1500;
    switch (id) {
    case KILL:
        e->timing = EFFECT_NORMAL_SPELL;
        e->lp_cost = 500u;
        one_target(e, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_OP_DESTROY);
        break;
    case AMBUSH:
        e->timing = EFFECT_TRAP;
        e->when = EFFECT_WHEN_OPPONENT_ATTACKS;
        one_target(e, EFFECT_POOL_WINDOW_MONSTER, EFFECT_OP_DESTROY);
        break;
    case DENY:
        e->timing = EFFECT_COUNTER_TRAP;
        e->when = EFFECT_WHEN_OPPONENT_ACTIVATES;
        e->lp_cost = 1000u;
        amount_op(e, EFFECT_OP_NEGATE, EFFECT_SELF, 0);
        break;
    case REVIVE:
        e->timing = EFFECT_NORMAL_SPELL;
        one_target(e, EFFECT_POOL_OWN_GRAVE_MONSTER, EFFECT_OP_SPECIAL_SUMMON);
        break;
    case BOOST:
        e->timing = EFFECT_QUICK_SPELL;
        one_target(e, EFFECT_POOL_OWN_MONSTER, EFFECT_OP_CHANGE_ATK);
        e->op[0].amount = 700;
        break;
    case TRADE:
        e->timing = EFFECT_NORMAL_SPELL;
        e->discard_cost = 1u;
        amount_op(e, EFFECT_OP_DRAW, EFFECT_SELF, 2);
        break;
    case PITFALL:
        e->timing = EFFECT_TRAP;
        e->when = EFFECT_WHEN_OPPONENT_SUMMONS;
        one_target(e, EFFECT_POOL_WINDOW_MONSTER, EFFECT_OP_BANISH);
        break;
    case WIPE:
        e->timing = EFFECT_NORMAL_SPELL;
        amount_op(e, EFFECT_OP_DESTROY_MONSTERS, EFFECT_BOTH, 0);
        break;
    case BURN:
        e->timing = EFFECT_TRAP;
        amount_op(e, EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 1000);
        amount_op(e, EFFECT_OP_GAIN_LP, EFFECT_SELF, 500);
        break;
    case BOUNCE:
        e->timing = EFFECT_TRAP;
        one_target(e, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_OP_RETURN_TO_HAND);
        break;
    case HEIR:
        trigger_on(e, EV_DESTROYED, 1u, 0u);
        amount_op(e, EFFECT_OP_DRAW, EFFECT_SELF, 1);
        break;
    case WATCHER:
        trigger_on(e, EV_SUMMONED, 0u, 1u);
        amount_op(e, EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 300);
        break;
    case MOURNER:
        trigger_on(e, EV_DESTROYED, 0u, 1u);
        amount_op(e, EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 300);
        break;
    case VOID:
        out->redirects = 1u;
        out->redirect_who = EFFECT_BOTH;
        out->redirect_from = ZONE_GRAVEYARD;
        out->redirect_to = ZONE_BANISHED;
        break;
    case CANNON:
        e->timing = EFFECT_IGNITION;
        e->lp_cost = 100u;
        amount_op(e, EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 200);
        break;
    case STATUE:
        out->special_only = 1u;
        break;
    case PAIR:
        e->timing = EFFECT_NORMAL_SPELL;
        one_target(e, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_OP_DESTROY);
        e->target_count = 2u;
        e->target_policy = TARGET_POLICY_SURVIVORS;
        break;
    case GRUDGE:
        trigger_on(e, EV_DISCARDED, 1u, 1u);
        amount_op(e, EFFECT_OP_GAIN_LP, EFFECT_SELF, 100);
        break;
    case RETREAT:
        e->timing = EFFECT_TRAP;
        one_target(e, EFFECT_POOL_OWN_MONSTER, EFFECT_OP_RETURN_TO_HAND);
        break;
    case ECHO:
        e->timing = EFFECT_NORMAL_SPELL;
        one_target(e, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_OP_RETURN_TO_HAND);
        amount_op(e, EFFECT_OP_DESTROY, EFFECT_SELF, 0);
        break;
    case SNIPE:
        e->timing = EFFECT_QUICK_SPELL;
        one_target(e, EFFECT_POOL_OPPONENT_SPELL_TRAP, EFFECT_OP_DESTROY);
        break;
    default:
        return id < 1000u || out->level > 12u;
    }
    return 0;
}

static const CardCatalog CATALOG = {effect_facts, NULL, 91u};

static void start_with(DuelSessionState *s, uint8_t seats, uint32_t (*deck)[DECK], uint64_t seed) {
    BoardSetup setup;
    memset(&setup, 0, sizeof setup);
    setup.seat_count = seats;
    setup.life_points = 8000;
    setup.opening_hand = 5u;
    setup.max_turns = 60u;
    setup.seed = seed;
    for (uint32_t seat = 0u; seat < seats; seat++) {
        setup.deck[seat] = (BoardDeck){deck[seat], DECK};
    }
    CHECK(board_start(s, &setup, &CATALOG) == BOARD_OK && board_advance(s) == BOARD_WAITING);
}

static void begin(void) {
    uint32_t deck[4][DECK];
    for (uint32_t i = 0u; i < 4u * DECK; i++) {
        deck[i / DECK][i % DECK] = VANILLA;
    }
    start_with(&duel, 2u, deck, 7u);
}

static BoardStatus act(DuelSessionState *s, uint16_t kind, uint32_t p0) {
    SubmittedDecision who = {s->core.pending.id, s->core.pending.revision, s->core.pending.actor};
    Action action = {kind, {p0, 0u}};
    int legal = board_action_legal(s, &action);
    BoardStatus st = board_submit(s, &who, &action);
    CHECK((st == BOARD_ILLEGAL) == !legal);
    if (st == BOARD_OK) {
        CHECK(board_invariant_holds(s));
        st = board_advance(s);
    }
    CHECK(board_invariant_holds(s));
    return st;
}

static InstanceId at(ZoneId zone, uint32_t position) {
    InstanceId card = {0u};
    (void)zones_at(&duel.board.zones, zone, position, &card);
    return card;
}

/* The n-th card of a hand becomes `definition`: a stacked deck without searching for a seed. */
static uint32_t hold(uint8_t side, uint32_t n, uint32_t definition) {
    InstanceId card = at((ZoneId){side, ZONE_HAND}, n);
    CHECK(card.value != 0u);
    duel.board.ids.definition[card.value - 1u].value = definition;
    return card.value;
}

/* Puts a hand card straight on the field, as an earlier turn would have left it. */
static uint32_t field(uint8_t side, uint32_t slot, uint32_t definition) {
    uint32_t card = hold(side, 0u, definition);
    CardFacts facts;
    CHECK(effect_facts(NULL, (DefinitionId){definition}, &facts) == 0);
    ZoneId zone = {side, (uint8_t)(facts.is_monster ? ZONE_MONSTER : ZONE_SPELL_TRAP)};
    CHECK(zones_move(&duel.board.zones, (InstanceId){card}, zone, slot) == ZONES_OK);
    duel.board.face_down[card - 1u] = facts.is_monster == 0u;
    return card;
}

static uint8_t kind_of(uint32_t card) {
    ZoneId zone = {0u, 0u};
    CHECK(zones_locate(&duel.board.zones, (InstanceId){card}, &zone) == ZONES_OK);
    return zone.kind;
}

static uint32_t events_of(uint16_t kind, uint32_t v1) {
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < duel.core.journal.committed; i++) {
        const JournalEvent *e = &duel.core.journal.events[i];
        n += e->kind == kind && (v1 == UINT32_MAX || e->value[1] == v1) ? 1u : 0u;
    }
    return n;
}

static int asked(BoardQuestion question, uint8_t side) {
    return duel.core.pending.active && duel.board.fx.question == (uint8_t)question &&
           duel.board.fx.asked_side == side;
}

static void copy_through_a_checkpoint(void) {
    static DuelSessionState restored;
    size_t n = 0u, m = 0u;
    CHECK(board_cp_write(&other, saved, sizeof saved, &n) == BOARD_CP_OK);
    memset(&restored, 0xA5, sizeof restored);
    restored.catalog = CATALOG;
    CHECK(board_cp_restore(&restored, &scratch, saved, n) == BOARD_CP_OK);
    CHECK(board_cp_write(&restored, again, sizeof again, &m) == BOARD_CP_OK && n == m &&
          memcmp(saved, again, n) == 0);
    memcpy(&other, &restored, sizeof other);
}

/* The duel goes on from its own saved file. */
static void reload(void) {
    memcpy(&other, &duel, sizeof other);
    copy_through_a_checkpoint();
    memcpy(&duel, &other, sizeof duel);
}

static void test_a_spell_pays_targets_and_leaves(void) {
    begin();
    uint32_t spell = hold(0u, 1u, KILL);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_ILLEGAL); /* nothing to destroy */
    uint32_t foe = field(1u, 2u, VANILLA);
    uint32_t foe2 = field(1u, 4u, VANILLA);
    duel.board.lp[0] = 500;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_ILLEGAL); /* the last LP stay */
    duel.board.lp[0] = 8000;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING && asked(BOARD_ASK_TARGET, 0u));
    CHECK(duel.board.lp[0] == 8000 && kind_of(spell) == ZONE_HAND); /* nothing paid yet */
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, spell) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_ILLEGAL);
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, foe2) == BOARD_WAITING && asked(BOARD_ASK_ACTION, 0u));
    CHECK(duel.board.lp[0] == 7500 && kind_of(spell) == ZONE_GRAVEYARD &&
          kind_of(foe2) == ZONE_GRAVEYARD && kind_of(foe) == ZONE_MONSTER);
    CHECK(events_of(JOURNAL_KIND_ACTIVATED, UINT32_MAX) == 1u &&
          events_of(JOURNAL_KIND_RESOLVED, JOURNAL_LINK_DONE) == 1u &&
          events_of(JOURNAL_KIND_DESTROYED, UINT32_MAX) == 1u);
    PASS("a_spell_asks_for_its_target_pays_resolves_and_goes_to_the_graveyard");
}

static void test_set_cards_wait_a_turn(void) {
    begin();
    uint32_t trap = hold(0u, 0u, AMBUSH);
    uint32_t burn = hold(0u, 1u, BURN);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, trap) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_SET, at((ZoneId){0u, ZONE_HAND}, 2u).value) == BOARD_ILLEGAL);
    CHECK(act(&duel, BOARD_ACTION_SET, trap) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_SET, burn) == BOARD_WAITING);
    CHECK(duel.board.face_down[trap - 1u] == 1u &&
          act(&duel, BOARD_ACTION_ACTIVATE, burn) == BOARD_ILLEGAL); /* set this turn */
    uint32_t foe = field(1u, 0u, 4180u);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING);
    Action attack = {BOARD_ACTION_ATTACK, {foe, 0u}};
    CHECK(board_action_legal(&duel, &attack));
    CHECK(act(&duel, BOARD_ACTION_ATTACK, foe) == BOARD_WAITING && asked(BOARD_ASK_RESPONSE, 0u));
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, trap) == BOARD_WAITING);
    /* side 0 may answer its own link with BURN */
    CHECK(duel.board.fx.chain.count == 1u && kind_of(foe) == ZONE_MONSTER &&
          asked(BOARD_ASK_RESPONSE, 0u));
    CHECK(act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_WAITING);
    /* the attacker is gone and the window is still open: BURN may still answer */
    CHECK(kind_of(foe) == ZONE_GRAVEYARD && asked(BOARD_ASK_RESPONSE, 0u));
    CHECK(act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_WAITING && asked(BOARD_ASK_ACTION, 1u));
    CHECK(duel.board.lp[0] == 8000 && duel.board.face_down[trap - 1u] == 0u);
    CHECK(kind_of(trap) == ZONE_GRAVEYARD && kind_of(burn) == ZONE_SPELL_TRAP);
    PASS("a_trap_set_in_an_earlier_turn_answers_an_attack_and_stops_it");
}

static void test_negation(void) {
    begin();
    uint32_t spell = hold(0u, 1u, KILL);
    uint32_t foe = field(1u, 0u, VANILLA);
    uint32_t counter = field(1u, 0u, DENY);
    uint32_t burn = field(0u, 0u, BURN);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING &&
          asked(BOARD_ASK_RESPONSE, 1u));
    CHECK(duel.board.fx.chain.count == 1u && duel.board.lp[0] == 7500);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, counter) == BOARD_WAITING);
    /* the trap of side 0 is too slow against a counter trap, so nobody was asked again */
    CHECK(asked(BOARD_ASK_ACTION, 0u) && kind_of(burn) == ZONE_SPELL_TRAP);
    CHECK(kind_of(foe) == ZONE_MONSTER && kind_of(spell) == ZONE_GRAVEYARD &&
          kind_of(counter) == ZONE_GRAVEYARD);
    CHECK(duel.board.lp[0] == 7500 && duel.board.lp[1] == 7000); /* costs stay paid */
    CHECK(events_of(JOURNAL_KIND_RESOLVED, JOURNAL_LINK_NEGATED) == 1u &&
          events_of(JOURNAL_KIND_RESOLVED, JOURNAL_LINK_DONE) == 1u);
    PASS("a_counter_trap_negates_the_link_below_and_no_cost_comes_back");
}

static void test_revival(void) {
    begin();
    uint32_t spell = hold(0u, 1u, REVIVE);
    uint32_t dead = hold(0u, 0u, STATUE);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, dead) == BOARD_ILLEGAL); /* special summon only */
    CHECK(zones_move(&duel.board.zones, (InstanceId){dead}, (ZoneId){0u, ZONE_GRAVEYARD}, 0u) ==
          ZONES_OK);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_ILLEGAL);
    SummonRecord *r = &duel.board.summons.rec[duel.board.summons.count++];
    *r = (SummonRecord){dead, 1u, WINDOW_SPECIAL, ORIGIN_DIRECT, 0u, 1u, 1u, 0u};
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING && asked(BOARD_ASK_ACTION, 0u));
    CHECK(kind_of(dead) == ZONE_MONSTER && events_of(JOURNAL_KIND_SUMMON, UINT32_MAX) == 1u);
    r = &duel.board.summons.rec[duel.board.summons.count - 1u];
    CHECK(r->instance == dead && r->origin == ORIGIN_BY_EFFECT && r->responsible_effect == 1u);
    CHECK(!duel.board.ordinary.used[0]); /* it does not use the summon of the turn */
    PASS("an_effect_revives_a_monster_only_when_its_summon_history_allows_it");
}

static void test_boost_in_the_attack_window(void) {
    begin();
    uint32_t mine = field(0u, 0u, 4100u);
    uint32_t foe = field(1u, 0u, 4150u);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_END_TURN, 0u) == BOARD_WAITING);
    uint32_t boost = hold(0u, 0u, BOOST);
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING);
    SubmittedDecision who = {duel.core.pending.id, duel.core.pending.revision, {0u}};
    Action attack = {BOARD_ACTION_ATTACK, {mine, foe}};
    CHECK(board_submit(&duel, &who, &attack) == BOARD_OK && board_advance(&duel) == BOARD_WAITING);
    CHECK(asked(BOARD_ASK_RESPONSE, 0u)); /* the turn player is asked first */
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, boost) == BOARD_WAITING);
    CHECK(kind_of(foe) == ZONE_GRAVEYARD && duel.board.lp[1] == 7800 && duel.board.lp[0] == 8000);
    CHECK(status_count_in(&duel.board.statuses, STATUS_ACTIVE) == 1u);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u) == BOARD_WAITING &&
          status_count_in(&duel.board.statuses, STATUS_ACTIVE) == 0u);
    PASS("a_quick_spell_in_the_attack_window_changes_the_battle_and_ends_with_the_turn");
}

static void test_discard_cost_and_trigger(void) {
    begin();
    uint32_t spell = hold(0u, 0u, TRADE);
    uint32_t cost = hold(0u, 1u, GRUDGE);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING &&
          asked(BOARD_ASK_DISCARD, 0u));
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, spell) == BOARD_ILLEGAL); /* not the card itself */
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, cost) == BOARD_WAITING && asked(BOARD_ASK_ACTION, 0u));
    CHECK(zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND}) == 6u); /* 6 - 2 + 2 */
    CHECK(duel.board.lp[0] == 8100 && duel.board.fx.chain.ids.last == 2u);
    CHECK(events_of(JOURNAL_KIND_MOVED, ZONE_GRAVEYARD | (CAUSE_COST | CAUSE_DISCARD) << 8) == 1u &&
          events_of(JOURNAL_KIND_DESTROYED, UINT32_MAX) == 0u);
    PASS("a_discard_is_a_cost_and_its_trigger_starts_the_next_chain");
}

static void test_trigger_order(void) {
    for (uint32_t swap = 0u; swap < 2u; swap++) {
        begin();
        uint32_t a = field(0u, 0u, WATCHER);
        uint32_t b = field(0u, 1u, WATCHER);
        uint32_t third = field(1u, 0u, WATCHER);
        CHECK(act(&duel, BOARD_ACTION_SUMMON, hold(0u, 0u, VANILLA)) == BOARD_WAITING);
        CHECK(asked(BOARD_ASK_ORDER, 0u));
        CHECK(act(&duel, BOARD_ACTION_ORDER, 0x11u) == BOARD_ILLEGAL &&
              act(&duel, BOARD_ACTION_ORDER, 0x210u) == BOARD_ILLEGAL &&
              act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_ILLEGAL);
        CHECK(act(&duel, BOARD_ACTION_ORDER, swap ? 0x01u : 0x10u) == BOARD_WAITING);
        CHECK(asked(BOARD_ASK_ACTION, 0u) && duel.board.lp[1] == 7400 && duel.board.lp[0] == 7700);
        uint32_t seen[3] = {0u, 0u, 0u};
        uint32_t n = 0u;
        for (uint32_t i = 0u; i < duel.core.journal.committed; i++) {
            const JournalEvent *e = &duel.core.journal.events[i];
            if (e->kind == JOURNAL_KIND_ACTIVATED) {
                CHECK(n < 3u && e->value[1] == n + 1u);
                seen[n++] = e->value[0];
            }
        }
        CHECK(seen[0] == (swap ? b : a) && seen[1] == (swap ? a : b) && seen[2] == third);
    }
    /* both sides choose an order, with a saved file between the two choices */
    begin();
    for (uint32_t k = 0u; k < 4u; k++) {
        (void)field((uint8_t)(k & 1u), k >> 1, WATCHER);
    }
    CHECK(act(&duel, BOARD_ACTION_SUMMON, hold(0u, 0u, VANILLA)) == BOARD_WAITING &&
          asked(BOARD_ASK_ORDER, 0u) && act(&duel, BOARD_ACTION_ORDER, 0x01u) == BOARD_WAITING);
    reload();
    CHECK(asked(BOARD_ASK_ORDER, 1u) && act(&duel, BOARD_ACTION_ORDER, 0x10u) == BOARD_WAITING &&
          duel.board.lp[0] == 7400 && duel.board.lp[1] == 7400);
    PASS("simultaneous_triggers_form_one_chain_in_the_order_their_side_chooses");
}

static void test_optional_trigger(void) {
    for (uint32_t accept = 0u; accept < 2u; accept++) {
        begin();
        uint32_t wipe = hold(0u, 5u, WIPE);
        uint32_t heir = field(1u, 0u, HEIR);
        CHECK(act(&duel, BOARD_ACTION_ACTIVATE, wipe) == BOARD_WAITING &&
              asked(BOARD_ASK_TRIGGER, 1u));
        CHECK(duel.board.fx.chain.count == 0u && kind_of(heir) == ZONE_GRAVEYARD);
        uint32_t hand = zones_count(&duel.board.zones, (ZoneId){1u, ZONE_HAND});
        CHECK(act(&duel, BOARD_ACTION_ACTIVATE, wipe) == BOARD_ILLEGAL);
        CHECK(act(&duel, accept ? BOARD_ACTION_ACTIVATE : BOARD_ACTION_PASS, accept ? heir : 0u) ==
              BOARD_WAITING);
        CHECK(zones_count(&duel.board.zones, (ZoneId){1u, ZONE_HAND}) == hand + accept);
    }
    PASS("an_optional_trigger_is_offered_after_the_chain_and_may_be_declined");
}

static void test_one_trigger_per_window(void) {
    begin();
    uint32_t pair = hold(0u, 5u, PAIR);
    (void)field(0u, 0u, MOURNER);
    (void)field(0u, 1u, HEIR); /* waits for its own destruction only */
    (void)field(1u, 0u, VANILLA);
    (void)field(1u, 1u, VANILLA);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, pair) == BOARD_WAITING && asked(BOARD_ASK_ACTION, 0u));
    CHECK(events_of(JOURNAL_KIND_DESTROYED, UINT32_MAX) == 2u && duel.board.lp[1] == 7700);
    PASS("a_trigger_answers_simultaneous_events_once_and_only_its_own_kind");
}

static void test_replacement(void) {
    begin();
    uint32_t spell = hold(0u, 5u, KILL);
    uint32_t lord = field(0u, 0u, VOID);
    uint32_t heir = field(1u, 0u, HEIR);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING);
    CHECK(asked(BOARD_ASK_TRIGGER, 1u)); /* banished, but still destroyed */
    CHECK(kind_of(heir) == ZONE_BANISHED && kind_of(spell) == ZONE_BANISHED &&
          kind_of(lord) == ZONE_MONSTER);
    CHECK(act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_WAITING);
    uint32_t wipe = hold(0u, 0u, WIPE);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, wipe) == BOARD_WAITING);
    /* the monster does not redirect itself, and once it left the rule is gone */
    CHECK(kind_of(lord) == ZONE_GRAVEYARD && kind_of(wipe) == ZONE_GRAVEYARD);
    PASS("a_monster_that_redirects_the_graveyard_works_while_it_is_on_the_field");
}

static void test_targets_that_leave(void) {
    begin();
    uint32_t spell = hold(0u, 5u, KILL);
    uint32_t foe = field(1u, 0u, VANILLA);
    uint32_t retreat = field(1u, 0u, RETREAT);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING &&
          asked(BOARD_ASK_RESPONSE, 1u));
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, retreat) == BOARD_WAITING);
    CHECK(kind_of(foe) == ZONE_HAND && kind_of(spell) == ZONE_GRAVEYARD &&
          events_of(JOURNAL_KIND_RESOLVED, JOURNAL_LINK_NO_TARGET) == 1u);
    /* two targets, one leaves: the other is destroyed */
    begin();
    spell = hold(0u, 5u, PAIR);
    foe = field(1u, 0u, VANILLA);
    uint32_t second = field(1u, 1u, VANILLA);
    retreat = field(1u, 0u, RETREAT);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_ACTIVATE, retreat) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_CHOOSE, foe) == BOARD_WAITING);
    CHECK(kind_of(foe) == ZONE_HAND && kind_of(second) == ZONE_GRAVEYARD);
    /* an operation that moves the target leaves nothing for the next one */
    begin();
    spell = hold(0u, 5u, ECHO);
    foe = field(1u, 0u, VANILLA);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING && kind_of(foe) == ZONE_HAND);
    /* the target of an attack leaves: no damage, and the attacker may attack again */
    begin();
    uint32_t mine = field(1u, 0u, VANILLA);
    foe = field(0u, 0u, VANILLA);
    retreat = field(0u, 0u, RETREAT);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING);
    SubmittedDecision who = {duel.core.pending.id, duel.core.pending.revision, {1u}};
    Action attack = {BOARD_ACTION_ATTACK, {mine, foe}};
    CHECK(board_submit(&duel, &who, &attack) == BOARD_OK && board_advance(&duel) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, retreat) == BOARD_WAITING);
    CHECK(duel.board.lp[0] == 8000 && asked(BOARD_ASK_ACTION, 1u));
    CHECK(act(&duel, BOARD_ACTION_ATTACK, mine) == BOARD_WAITING && duel.board.lp[0] == 7000);
    CHECK(act(&duel, BOARD_ACTION_ATTACK, mine) == BOARD_ILLEGAL);
    PASS("a_target_that_leaves_is_not_replaced_by_another_card");
}

static void test_summon_window(void) {
    begin();
    uint32_t trap = field(1u, 0u, PITFALL);
    uint32_t bounce = field(1u, 1u, BOUNCE);
    uint32_t mine = hold(0u, 0u, VANILLA);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, mine) == BOARD_WAITING && asked(BOARD_ASK_RESPONSE, 1u));
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, trap) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_WAITING); /* BOUNCE does not join */
    CHECK(kind_of(mine) == ZONE_BANISHED && kind_of(bounce) == ZONE_SPELL_TRAP &&
          asked(BOARD_ASK_ACTION, 0u));
    CHECK(events_of(JOURNAL_KIND_MOVED, ZONE_BANISHED | CAUSE_EFFECT << 8) == 1u);
    PASS("a_trap_answers_a_summon_in_its_own_window");
}

static void test_ignition_and_end_inside_a_chain(void) {
    begin();
    uint32_t cannon = field(0u, 0u, CANNON);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, cannon) == BOARD_WAITING);
    CHECK(duel.board.lp[0] == 7900 && duel.board.lp[1] == 7800 && kind_of(cannon) == ZONE_MONSTER);
    reload();
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, cannon) == BOARD_ILLEGAL);
    /* the newest link wins the duel: the link below no longer resolves */
    begin();
    cannon = field(0u, 0u, CANNON);
    uint32_t burn = field(1u, 0u, BURN);
    duel.board.lp[0] = 1000;
    duel.board.lp[1] = 200;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, cannon) == BOARD_WAITING &&
          asked(BOARD_ASK_RESPONSE, 1u));
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, burn) == BOARD_FINISHED);
    CHECK(duel.board.winner == 1u && duel.board.lp[0] == 0 && duel.board.lp[1] == 200 &&
          events_of(JOURNAL_KIND_FINISHED, UINT32_MAX) == 1u);
    PASS("an_ignition_effect_works_once_per_turn_and_a_finished_duel_resolves_nothing_more");
}

static void test_plans(void) {
    for (uint32_t id = KILL; id < LAST_CARD; id++) {
        CardFacts facts;
        CHECK(effect_facts(NULL, (DefinitionId){id}, &facts) == 0 &&
              effect_plan_valid(&facts.effect, facts.is_monster));
        CHECK(facts.effect.timing == EFFECT_NONE ||
              !effect_plan_valid(&facts.effect, !facts.is_monster));
    }
    CardFacts facts;
    CHECK(effect_facts(NULL, (DefinitionId){KILL}, &facts) == 0);
    EffectPlan plan = facts.effect;
    plan.op_count = 0u;
    CHECK(!effect_plan_valid(&plan, 0) && !effect_plan_valid(NULL, 0));
    plan = facts.effect;
    plan.target_count = EFFECT_MAX_TARGETS + 1u;
    CHECK(!effect_plan_valid(&plan, 0));
    plan = facts.effect;
    plan.op[0].kind = EFFECT_OP_NEGATE; /* it answers no activation */
    CHECK(!effect_plan_valid(&plan, 0));
    plan = facts.effect;
    plan.op[0].kind = EFFECT_OP_SPECIAL_SUMMON; /* from the field */
    CHECK(!effect_plan_valid(&plan, 0));
    plan = facts.effect;
    plan.on.event = EV_SUMMONED; /* not a trigger */
    CHECK(!effect_plan_valid(&plan, 0));
    CHECK(effect_speed(EFFECT_NORMAL_SPELL) == 1u && effect_speed(EFFECT_TRAP) == 2u &&
          effect_speed(EFFECT_COUNTER_TRAP) == 3u && effect_speed(EFFECT_NONE) == 0u);
    CHECK(effect_is_spell_trap(EFFECT_TRAP) && !effect_is_spell_trap(EFFECT_IGNITION) &&
          !effect_is_spell_trap(EFFECT_NONE));
    PASS("an_effect_plan_that_contradicts_itself_is_refused");
}

/* Any legal action, chosen by `*seed`; attacks and summons get their second parameter too. */
static Action random_action(const DuelSessionState *s, uint32_t *seed) {
    Action legal[512];
    uint32_t n = 0u;
    for (uint16_t kind = BOARD_ACTION_SUMMON; kind <= BOARD_ACTION_ORDER; kind++) {
        for (uint32_t p0 = 0u; p0 <= s->board.ids.count; p0++) {
            for (uint32_t p1 = 0u; p1 <= (kind == BOARD_ACTION_ATTACK ? s->board.ids.count : 0u);
                 p1++) {
                Action a = {kind, {p0, p1}};
                if (n < 512u && board_action_legal(s, &a)) {
                    legal[n++] = a;
                }
            }
        }
    }
    CHECK(n > 0u); /* a question always has an answer */
    *seed = *seed * 1103515245u + 12345u;
    Action a = legal[(*seed >> 16) % n];
    if (n > 2u && (a.kind == BOARD_ACTION_END_TURN || a.kind == BOARD_ACTION_NEXT_PHASE)) {
        *seed = *seed * 1103515245u + 12345u; /* rarely leave a phase that has something to do */
        a = legal[(*seed >> 16) % n];
    }
    return a;
}

static void damage_checkpoint(size_t step) {
    static DuelSessionState victim;
    size_t n = 0u;
    CHECK(board_cp_write(&duel, saved, sizeof saved, &n) == BOARD_CP_OK);
    for (size_t i = 20u; i < n - SHA256_DIGEST_SIZE; i += step) {
        memcpy(again, saved, n);
        again[i] ^= (uint8_t)(1u << (i % 8u));
        Sha256 sha;
        sha256_init(&sha);
        sha256_update(&sha, again, n - SHA256_DIGEST_SIZE);
        sha256_final(&sha, again + n - SHA256_DIGEST_SIZE);
        victim.catalog = CATALOG;
        BoardCpStatus st = board_cp_restore(&victim, &scratch, again, n);
        CHECK(st == BOARD_CP_OK || st == BOARD_CP_BAD_CONTENT);
        if (st == BOARD_CP_OK) { /* whatever was accepted must also run without a bad access */
            uint32_t seed = (uint32_t)i;
            for (uint32_t k = 0u; k < 4u && victim.core.pending.active; k++) {
                Action a = random_action(&victim, &seed);
                SubmittedDecision who = {victim.core.pending.id, victim.core.pending.revision,
                                         victim.core.pending.actor};
                if (board_submit(&victim, &who, &a) != BOARD_OK) {
                    break;
                }
                (void)board_advance(&victim);
            }
        }
    }
}

static void test_random_duels(void) {
    uint32_t questions[BOARD_ASK_ORDER + 1u] = {0u};
    uint32_t longest = 0u;
    for (uint32_t round = 0u; round < 24u; round++) {
        uint32_t deck[4][DECK];
        uint32_t seed = round * 7919u + 3u;
        for (uint32_t i = 0u; i < 4u * DECK; i++) {
            uint32_t effect = KILL + (i * 7u + round) % (LAST_CARD - KILL);
            deck[i / DECK][i % DECK] = i % 3u == 0u ? 4100u + i : effect;
        }
        uint8_t seats = round % 2u ? 4u : 2u;
        start_with(&duel, seats, deck, round + 1u);
        start_with(&other, seats, deck, round + 1u);
        uint32_t steps = 0u;
        while (duel.board.finish == BOARD_RUNNING && steps++ < 600u) {
            CHECK(duel.core.pending.active);
            questions[duel.board.fx.question]++;
            longest = duel.board.fx.chain.count > longest ? duel.board.fx.chain.count : longest;
            Action a = random_action(&duel, &seed);
            copy_through_a_checkpoint();
            if (steps == 40u && round < 6u) {
                damage_checkpoint(31u);
            }
            SubmittedDecision who = {duel.core.pending.id, duel.core.pending.revision,
                                     duel.core.pending.actor};
            CHECK(board_submit(&duel, &who, &a) == BOARD_OK && board_invariant_holds(&duel) &&
                  board_submit(&other, &who, &a) == BOARD_OK);
            BoardStatus st = board_advance(&duel);
            CHECK(board_invariant_holds(&duel) && board_advance(&other) == st &&
                  (st == BOARD_WAITING || st == BOARD_FINISHED));
        }
        CHECK(duel.board.finish != BOARD_RUNNING);
        size_t n = 0u, m = 0u;
        CHECK(board_cp_write(&duel, saved, sizeof saved, &n) == BOARD_CP_OK &&
              board_cp_write(&other, again, sizeof again, &m) == BOARD_CP_OK && n == m &&
              memcmp(saved, again, n) == 0);
    }
    for (uint32_t q = 0u; q <= BOARD_ASK_ORDER; q++) {
        CHECK(questions[q] > 0u);
    }
    CHECK(longest >= 2u);
    PASS("random_duels_with_effects_finish_and_continue_identically_from_every_checkpoint");
}

void test_board_effects(void) {
    test_a_spell_pays_targets_and_leaves();
    test_set_cards_wait_a_turn();
    test_negation();
    test_revival();
    test_boost_in_the_attack_window();
    test_discard_cost_and_trigger();
    test_trigger_order();
    test_optional_trigger();
    test_one_trigger_per_window();
    test_replacement();
    test_targets_that_leave();
    test_summon_window();
    test_ignition_and_end_inside_a_chain();
    test_plans();
    test_random_duels();
}
