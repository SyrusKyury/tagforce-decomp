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

static uint8_t statue_exclusive; /* no effect may summon the STATUE */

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
    BANNER,    /* continuous spell: own face-up monsters +300 */
    SWORD,     /* equip spell: the monster gains 500 and piercing */
    ARENA,     /* field spell: every monster of race 1 +200 */
    KNIGHT,    /* monster: not destroyed by battle, unaffected by Trap cards */
    TWIN,      /* monster: two attacks; second effect: tribute itself, destroy 1 monster */
    GHOST,     /* monster: attacks directly, not targeted */
    TREE,      /* monster: when it is turned up, 400 damage; in the own standby phase, gain 50 */
    LIBRARY,   /* spell: take a monster of race 1 from the deck */
    FUSE,      /* spell: fusion summon */
    CHIMERA,   /* fusion monster: KNIGHT + any monster; also direct, back to the deck */
    RITE,      /* spell: ritual summon */
    IDOL,      /* ritual monster, level 4 */
    RISEN,     /* monster: from the hand by banishing 1 own monster of the graveyard */
    HATCH,     /* quick monster effect from the hand: discard itself, own monster +100 */
    ORACLE,    /* scripted spell: draws as many cards as the opponent has monsters */
    ELDER,     /* monster whose ATK is 100 for each card of the own graveyard, by a script */
    TURNER,    /* spell: change the position of a monster */
    ALTAR,     /* spell, tribute 1: another own monster +1000 */
    WARD,      /* monster: unaffected by Spell cards, no damage from its battles */
    STONE,     /* monster: not destroyed by effects */
    SPARK,     /* monster: quick effect on the field, no limit, 100 damage */
    HERALD,    /* scripted trigger: gains life points for the monster its side summoned */
    HUNTER,    /* spell: destroy an opponent monster of race 1 */
    TRIP,      /* trap: change the position of an opponent monster */
    MIRE,      /* continuous trap: monsters of the opponent -100 */
    LAST_CARD
};

static DuelSessionState duel, other, scratch;
static uint8_t saved[BOARD_CP_MAX], again[BOARD_CP_MAX];

static void one_target(EffectPlan *e, EffectPool pool, EffectOpKind op) {
    e->target.pool = (uint8_t)pool;
    e->target.count = 1u;
    e->target_policy = TARGET_POLICY_ALL;
    e->op_count = 1u;
    e->op[0].kind = (uint8_t)op;
}

static void amount_op(EffectPlan *e, EffectOpKind op, EffectSide who, int32_t amount) {
    e->op[e->op_count++] = (EffectOp){(uint8_t)op, (uint8_t)who, EFFECT_ON_TARGETS, amount};
}

static void trigger_on(EffectPlan *e, EventKind event, uint8_t self, uint8_t mandatory) {
    e->timing = EFFECT_TRIGGER;
    e->on.event = (uint8_t)event;
    e->on.scope = self ? EFFECT_SCOPE_SELF : EFFECT_SCOPE_OTHER;
    e->on.mandatory = mandatory;
}

/* The scripts of ORACLE and ELDER, in C: what a script host has to provide. */
static int condition_hook(const void *data, const DuelSessionState *s, const EffectCall *call) {
    (void)data;
    if (call->definition.value == HERALD) {
        return call->event_card.value != 0u && call->event_side == call->side;
    }
    return zones_count(&s->board.zones, (ZoneId){(uint8_t)(1u - call->side), ZONE_MONSTER}) > 0u;
}

static int resolve_mode; /* 0: as written; 1: the script fails; 2: a card it was not given */

static int resolve_hook(const void *data, const DuelSessionState *s, const EffectCall *call,
                        EffectProposal *out) {
    (void)data;
    uint32_t n = zones_count(&s->board.zones, (ZoneId){(uint8_t)(1u - call->side), ZONE_MONSTER});
    out->count = 1u;
    if (call->definition.value == HERALD) {
        out->op[0].op =
            (EffectOp){EFFECT_OP_GAIN_LP, EFFECT_SELF, 0u, (int32_t)call->event_card.value};
        return 0;
    }
    out->op[0].op = (EffectOp){EFFECT_OP_DRAW, EFFECT_SELF, 0u, (int32_t)n};
    if (resolve_mode == 2) {
        out->count = 2u;
        out->op[1].op = (EffectOp){EFFECT_OP_DESTROY, 0u, 0u, 0};
        out->op[1].card_count = 1u;
        CHECK(zones_at(&s->board.zones, (ZoneId){(uint8_t)(1u - call->side), ZONE_MONSTER}, 0u,
                       &out->op[1].card[0]) == ZONES_OK);
    }
    return resolve_mode == 1;
}

static int aura_hook(const void *data, const DuelSessionState *s, const EffectCall *call,
                     int32_t *atk, int32_t *def) {
    (void)data;
    *atk = 100 * (int32_t)zones_count(&s->board.zones, (ZoneId){call->side, ZONE_GRAVEYARD});
    *def = 0;
    return 0;
}

static void aura(CardFacts *out, EffectAuraScope scope, int32_t atk, uint32_t passives) {
    out->aura_count = 1u;
    out->aura[0].scope = (uint8_t)scope;
    out->aura[0].atk = atk;
    out->aura[0].passives = passives;
}

static uint8_t risen_when; /* not 0: RISEN has this condition and no materials */

static uint32_t ward_too;  /* more rules of WARD */

static void new_cards(uint32_t id, CardFacts *out) {
    EffectPlan *e = &out->effect[0];
    EffectPlan *second = &out->effect[1];
    switch (id) {
    case BANNER:
    case SWORD:
    case ARENA:
        e->timing = EFFECT_NORMAL_SPELL;
        e->placement = (uint8_t)(id == BANNER  ? EFFECT_IS_CONTINUOUS
                                 : id == SWORD ? EFFECT_IS_EQUIP
                                               : EFFECT_IS_FIELD);
        aura(out, id == SWORD ? EFFECT_AURA_EQUIPPED : EFFECT_AURA_MONSTERS,
             id == BANNER  ? 300
             : id == SWORD ? 500
                           : 200,
             id == SWORD ? EFFECT_PASSIVE_PIERCING : 0u);
        if (id == SWORD) {
            e->target = (EffectChoice){.pool = EFFECT_POOL_OWN_MONSTER, .count = 1u};
            e->target_policy = TARGET_POLICY_ALL;
        }
        if (id == ARENA) {
            out->aura[0].who = EFFECT_BOTH;
            out->aura[0].filter.race = 1u;
        }
        break;
    case KNIGHT:
        aura(out, EFFECT_AURA_SELF, 0,
             EFFECT_PASSIVE_NO_BATTLE_DESTRUCTION | EFFECT_PASSIVE_UNAFFECTED_BY_TRAPS);
        break;
    case TWIN:
        aura(out, EFFECT_AURA_SELF, 0, EFFECT_PASSIVE_TWO_ATTACKS);
        e->timing = EFFECT_IGNITION;
        e->once_per_turn = 1u;
        amount_op(e, EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 100);
        second->timing = EFFECT_IGNITION;
        second->self_cost = 1u;
        one_target(second, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_OP_DESTROY);
        break;
    case GHOST:
        aura(out, EFFECT_AURA_SELF, 0, EFFECT_PASSIVE_DIRECT_ATTACK | EFFECT_PASSIVE_NOT_TARGETED);
        break;
    case TREE:
        trigger_on(e, EV_FLIPPED, 1u, 1u);
        amount_op(e, EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 400);
        trigger_on(second, EV_PHASE_STARTED, 1u, 1u);
        second->on.phase = PHASE_STANDBY + 1u;
        second->on.turn = 1u;
        amount_op(second, EFFECT_OP_GAIN_LP, EFFECT_SELF, 50);
        break;
    case LIBRARY:
        e->timing = EFFECT_NORMAL_SPELL;
        e->pick = (EffectChoice){.pool = EFFECT_POOL_OWN_DECK, .count = 1u, .filter = {.race = 1u}};
        e->op_count = 1u;
        e->op[0] = (EffectOp){EFFECT_OP_RETURN_TO_HAND, 0u, EFFECT_ON_PICKS, 0};
        break;
    case FUSE:
    case RITE:
        e->timing = EFFECT_NORMAL_SPELL;
        e->pick.pool = id == FUSE ? EFFECT_POOL_FUSION : EFFECT_POOL_RITUAL;
        e->pick.count = 1u;
        e->op_count = 1u;
        e->op[0] = (EffectOp){id == FUSE ? EFFECT_OP_FUSION_SUMMON : EFFECT_OP_RITUAL_SUMMON, 0u,
                              EFFECT_ON_PICKS, 0};
        break;
    case CHIMERA:
        out->special_only = 1u;
        out->atk = 2500;
        out->recipe = (CardRecipe){.kind = CARD_RECIPE_FUSION,
                                   .consume = PROC_RETURN_TO_DECK,
                                   .contact = 1u,
                                   .slot_count = 2u,
                                   .slot = {{.count = 1u, .definition = KNIGHT}, {.count = 1u}}};
        break;
    case IDOL:
        out->special_only = 1u;
        out->level = 6u;
        out->recipe.kind = CARD_RECIPE_RITUAL;
        break;
    case RISEN:
        out->recipe = (CardRecipe){
            .kind = CARD_RECIPE_SPECIAL,
            .consume = PROC_BANISH,
            .slot_count = 1u,
            .slot = {{.count = 1u, .constraint = {.location_mask = MAT_LOC_GRAVEYARD, .archetypes = 6u}}}};
        if (risen_when != 0u) {
            out->recipe.when = risen_when;
            out->recipe.slot_count = 0u;
        }
        break;
    case HATCH:
        e->timing = EFFECT_QUICK;
        e->place = EFFECT_FROM_HAND;
        e->self_cost = 1u;
        one_target(e, EFFECT_POOL_OWN_MONSTER, EFFECT_OP_CHANGE_ATK);
        e->op[0].amount = 100;
        break;
    case ORACLE:
        e->timing = EFFECT_NORMAL_SPELL;
        e->scripted = EFFECT_SCRIPTED_CONDITION | EFFECT_SCRIPTED_RESOLVE;
        break;
    case ELDER:
        out->atk = 0;
        aura(out, EFFECT_AURA_SELF, 0, 0u);
        out->aura[0].scripted = 1u;
        break;
    case WARD:
        aura(out, EFFECT_AURA_SELF, 0,
             EFFECT_PASSIVE_UNAFFECTED_BY_SPELLS | EFFECT_PASSIVE_NO_BATTLE_DAMAGE | ward_too);
        break;
    case STONE:
        aura(out, EFFECT_AURA_SELF, 0, EFFECT_PASSIVE_NO_EFFECT_DESTRUCTION);
        break;
    case SPARK:
        e->timing = EFFECT_QUICK;
        amount_op(e, EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 100);
        break;
    case HERALD:
        trigger_on(e, EV_SUMMONED, 0u, 1u);
        e->scripted = EFFECT_SCRIPTED_CONDITION | EFFECT_SCRIPTED_RESOLVE;
        break;
    case HUNTER:
        e->timing = EFFECT_NORMAL_SPELL;
        one_target(e, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_OP_DESTROY);
        e->target.filter.race = 1u;
        break;
    case TRIP:
        e->timing = EFFECT_TRAP;
        one_target(e, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_OP_CHANGE_POSITION);
        break;
    case MIRE:
        e->timing = EFFECT_TRAP;
        e->placement = EFFECT_IS_CONTINUOUS;
        aura(out, EFFECT_AURA_MONSTERS, -100, 0u);
        out->aura[0].who = EFFECT_OPPONENT;
        break;
    case ALTAR:
        e->timing = EFFECT_NORMAL_SPELL;
        e->tribute_cost = 1u;
        one_target(e, EFFECT_POOL_OWN_MONSTER, EFFECT_OP_CHANGE_ATK);
        e->op[0].amount = 1000;
        break;
    case TURNER:
        e->timing = EFFECT_NORMAL_SPELL;
        one_target(e, EFFECT_POOL_ANY_MONSTER, EFFECT_OP_CHANGE_POSITION);
        break;
    default:
        break;
    }
}

static int is_new_monster(uint32_t id) {
    return (id >= KNIGHT && id <= TREE) || id == CHIMERA || id == IDOL || id == RISEN ||
           id == HATCH || id == ELDER || (id >= WARD && id <= HERALD);
}

static int effect_facts(const void *catalog, DefinitionId definition, CardFacts *out) {
    (void)catalog;
    memset(out, 0, sizeof *out);
    EffectPlan *e = &out->effect[0];
    uint32_t id = definition.value;
    out->is_monster = id >= 1000u || id == HEIR || id == WATCHER || id == VOID || id == CANNON ||
                      id == STATUE || id == GRUDGE || id == MOURNER || is_new_monster(id);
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
        one_target(e, EFFECT_POOL_OWN_GRAVE, EFFECT_OP_SPECIAL_SUMMON);
        e->target.filter.summonable = 1u;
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
        out->redirect = (CardRedirect){1u, EFFECT_BOTH, ZONE_GRAVEYARD, ZONE_BANISHED};
        break;
    case CANNON:
        e->timing = EFFECT_IGNITION;
        e->once_per_turn = 1u;
        e->lp_cost = 100u;
        amount_op(e, EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 200);
        break;
    case STATUE:
        out->special_only = 1u;
        out->exclusive = statue_exclusive;
        break;
    case PAIR:
        e->timing = EFFECT_NORMAL_SPELL;
        one_target(e, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_OP_DESTROY);
        e->target.count = 2u;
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
        if (id >= BANNER && id < LAST_CARD) {
            new_cards(id, out);
        } else if (id < 1000u || out->level > 12u) {
            return 1;
        }
    }
    out->race = out->is_monster ? 1u : 0u;
    out->archetypes = id == VANILLA ? 2u : 0u;
    out->def = 1200;
    while (out->effect_count < CARD_EFFECTS_MAX &&
           out->effect[out->effect_count].timing != EFFECT_NONE) {
        out->effect_count++;
    }
    return 0;
}

static const CardCatalog CATALOG = {
    effect_facts, NULL, 91u, {condition_hook, resolve_hook, aura_hook}};

static void start_with(DuelSessionState *s, uint8_t seats, uint32_t (*deck)[DECK], uint64_t seed) {
    BoardSetup setup;
    memset(&setup, 0, sizeof setup);
    setup.seat_count = seats;
    setup.life_points = 8000;
    setup.opening_hand = 5u;
    setup.max_turns = 60u;
    setup.seed = seed;
    static const uint32_t EXTRA[3] = {CHIMERA, CHIMERA, CHIMERA};
    for (uint32_t seat = 0u; seat < seats; seat++) {
        setup.extra[seat] = (BoardDeck){EXTRA, 3u};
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

static BoardStatus act2(DuelSessionState *s, uint16_t kind, uint32_t p0, uint32_t p1);

static BoardStatus act(DuelSessionState *s, uint16_t kind, uint32_t p0) {
    return act2(s, kind, p0, 0u);
}

static BoardStatus act2(DuelSessionState *s, uint16_t kind, uint32_t p0, uint32_t p1) {
    SubmittedDecision who = {s->core.pending.id, s->core.pending.revision, s->core.pending.actor};
    Action action = {kind, {p0, p1}};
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
    begin();
    spell = hold(0u, 1u, REVIVE);
    dead = hold(0u, 0u, STATUE);
    CHECK(zones_move(&duel.board.zones, (InstanceId){dead}, (ZoneId){0u, ZONE_GRAVEYARD}, 0u) == ZONES_OK);
    duel.board.summons.rec[duel.board.summons.count++] = (SummonRecord){dead, 1u, WINDOW_SPECIAL, ORIGIN_DIRECT, 0u, 1u, 1u, 0u};
    statue_exclusive = 1u;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_ILLEGAL); /* never, also after a proper summon */
    statue_exclusive = 0u;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING);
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
        InstanceId waiting[ORDER_SEG_MAX];
        uint32_t listed = 0u;
        Action only;
        CHECK(board_order_triggers(&duel, waiting) == 2u && waiting[0].value == a &&
              waiting[1].value == b);
        board_list_actions(&duel, &only, 1u, &listed);
        CHECK(listed == 1u && only.kind == BOARD_ACTION_ORDER && only.param[0] == 0x10u);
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
                CHECK(n < 3u && e->value[1] == (n + 1u) * CARD_EFFECTS_MAX);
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

static int32_t atk_of(uint32_t card) {
    int32_t atk = -1;
    int32_t def = -1;
    CHECK(board_stats(&duel, (InstanceId){card}, &atk, &def));
    return atk;
}

/* Two turns pass, so that everything on the field may act; the hand of side 0 grows by one. */
static void two_turns(void) {
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_END_TURN, 0u) == BOARD_WAITING && duel.board.turn.player == 0u);
}

static void test_cards_that_stay(void) {
    begin();
    uint32_t mine = field(0u, 0u, VANILLA);
    uint32_t foe = field(1u, 0u, VANILLA);
    uint32_t banner = hold(0u, 0u, BANNER);
    uint32_t sword = hold(0u, 1u, SWORD);
    uint32_t arena = hold(0u, 2u, ARENA);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, banner) == BOARD_WAITING && atk_of(mine) == 1300 &&
          atk_of(foe) == 1000 && kind_of(banner) == ZONE_SPELL_TRAP);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, sword) == BOARD_WAITING && atk_of(mine) == 1800 &&
          duel.board.equipped_to[sword - 1u] == mine);
    CHECK((board_passives(&duel, (InstanceId){mine}) & EFFECT_PASSIVE_PIERCING) != 0u &&
          board_passives(&duel, (InstanceId){foe}) == 0u);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, arena) == BOARD_WAITING && atk_of(mine) == 2000 &&
          atk_of(foe) == 1200 && kind_of(arena) == ZONE_FIELD);
    /* a second field card replaces the first; nothing doubles */
    two_turns();
    uint32_t arena2 = hold(0u, 0u, ARENA);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, arena2) == BOARD_WAITING &&
          kind_of(arena) == ZONE_GRAVEYARD && kind_of(arena2) == ZONE_FIELD && atk_of(foe) == 1200);
    /* piercing: 2000 against the defense 1200 of a set monster, which is turned up */
    duel.board.in_defense[foe - 1u] = 1u;
    duel.board.face_down[foe - 1u] = 1u;
    CHECK(atk_of(foe) == 1000); /* a face-down monster has no continuous bonus */
    reload();
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING &&
          act2(&duel, BOARD_ACTION_ATTACK, mine, foe) == BOARD_WAITING);
    CHECK(duel.board.lp[1] == 7200 && kind_of(foe) == ZONE_GRAVEYARD &&
          events_of(JOURNAL_KIND_FLIPPED, CAUSE_BATTLE) == 1u);
    /* the equip card falls with its monster */
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hold(0u, 0u, WIPE)) == BOARD_WAITING);
    CHECK(kind_of(mine) == ZONE_GRAVEYARD && kind_of(sword) == ZONE_GRAVEYARD &&
          kind_of(banner) == ZONE_SPELL_TRAP && duel.board.equipped_to[sword - 1u] == 0u);
    PASS("continuous_equip_and_field_cards_stay_change_the_monsters_and_leave_with_their_reason");
}

static void test_passive_rules(void) {
    begin();
    uint32_t knight = field(0u, 0u, KNIGHT);
    uint32_t twin = field(0u, 1u, TWIN);
    uint32_t ghost = field(0u, 2u, GHOST);
    uint32_t big = field(1u, 0u, 4200u);
    uint32_t bounce = field(1u, 0u, BOUNCE);
    two_turns();
    /* the trap may choose the knight, but does nothing to it; it cannot choose the ghost */
    uint32_t cannon = field(0u, 3u, CANNON);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, cannon) == BOARD_WAITING &&
          asked(BOARD_ASK_RESPONSE, 1u));
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, bounce) == BOARD_WAITING &&
          asked(BOARD_ASK_TARGET, 1u));
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, ghost) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_CHOOSE, knight) == BOARD_WAITING);
    CHECK(kind_of(knight) == ZONE_MONSTER && kind_of(bounce) == ZONE_GRAVEYARD);
    int32_t foes = duel.board.lp[1];
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING);
    /* direct past a monster: only the ghost */
    CHECK(act(&duel, BOARD_ACTION_ATTACK, twin) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_ATTACK, ghost) == BOARD_WAITING &&
          duel.board.lp[1] == foes - 1500);
    /* 1500 against 2000: damage, but the knight stays */
    CHECK(act2(&duel, BOARD_ACTION_ATTACK, knight, big) == BOARD_WAITING &&
          kind_of(knight) == ZONE_MONSTER);
    CHECK(act2(&duel, BOARD_ACTION_ATTACK, knight, big) == BOARD_ILLEGAL);
    /* the second effect of the twin pays with the card itself */
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING);
    CHECK(act2(&duel, BOARD_ACTION_ACTIVATE, twin, 2u) == BOARD_ILLEGAL &&
          act2(&duel, BOARD_ACTION_ACTIVATE, twin, 1u) == BOARD_WAITING);
    CHECK(kind_of(twin) == ZONE_GRAVEYARD && kind_of(big) == ZONE_GRAVEYARD &&
          events_of(JOURNAL_KIND_MOVED, ZONE_GRAVEYARD | CAUSE_COST << 8) == 1u);
    begin();
    twin = field(0u, 0u, TWIN);
    two_turns();
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_ATTACK, twin) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_ATTACK, twin) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_ATTACK, twin) == BOARD_ILLEGAL && duel.board.lp[1] == 5000);
    PASS("passive_rules_change_attacks_targets_immunity_and_destruction");
}

static void test_set_monsters(void) {
    begin();
    uint32_t tree = hold(0u, 0u, TREE);
    CHECK(act(&duel, BOARD_ACTION_SET_MONSTER, tree) == BOARD_WAITING);
    CHECK(duel.board.face_down[tree - 1u] == 1u && duel.board.in_defense[tree - 1u] == 1u &&
          events_of(JOURNAL_KIND_SUMMON, UINT32_MAX) == 0u);
    CHECK(!board_can_see(&duel.board, 1u, (InstanceId){tree}) &&
          board_can_see(&duel.board, 0u, (InstanceId){tree}));
    CHECK(act(&duel, BOARD_ACTION_POSITION, tree) == BOARD_ILLEGAL); /* it arrived this turn */
    two_turns();
    CHECK(duel.board.lp[0] == 8000); /* face down: no standby effect */
    CHECK(act(&duel, BOARD_ACTION_POSITION, tree) == BOARD_WAITING && duel.board.lp[1] == 7600);
    CHECK(duel.board.face_down[tree - 1u] == 0u && duel.board.in_defense[tree - 1u] == 0u &&
          events_of(JOURNAL_KIND_SUMMON, UINT32_MAX) == 1u);
    CHECK(act(&duel, BOARD_ACTION_POSITION, tree) == BOARD_ILLEGAL); /* once per turn */
    two_turns();
    CHECK(duel.board.lp[0] == 8050 && act(&duel, BOARD_ACTION_POSITION, tree) == BOARD_WAITING &&
          duel.board.in_defense[tree - 1u] == 1u && duel.board.lp[1] == 7600);
    /* an effect turns a set monster up without summoning it */
    uint32_t other_tree = field(1u, 0u, TREE);
    duel.board.face_down[other_tree - 1u] = 1u;
    duel.board.in_defense[other_tree - 1u] = 1u;
    uint32_t turner = hold(0u, 0u, TURNER);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, turner) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_CHOOSE, other_tree) == BOARD_WAITING);
    CHECK(duel.board.lp[0] == 7650 && duel.board.in_defense[other_tree - 1u] == 1u &&
          events_of(JOURNAL_KIND_SUMMON, UINT32_MAX) == 1u);
    PASS("a_set_monster_is_hidden_and_a_flip_summon_differs_from_being_turned_up");
}

static void test_search(void) {
    begin();
    uint32_t spell = hold(0u, 0u, LIBRARY);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING && asked(BOARD_ASK_PICK, 0u));
    CHECK(duel.board.fx.chain.state == CHAIN_RESOLVING);
    reload();
    uint32_t bottom = at((ZoneId){0u, ZONE_DECK}, 0u).value;
    uint32_t cursor = duel.rng.cursor;
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, spell) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_CHOOSE, bottom) == BOARD_WAITING);
    CHECK(kind_of(bottom) == ZONE_HAND && duel.rng.cursor > cursor); /* the deck is shuffled */
    PASS("a_search_is_chosen_while_the_link_resolves_and_shuffles_the_deck");
}

static uint32_t extra_card(uint32_t n) {
    return at((ZoneId){0u, ZONE_EXTRA}, n).value;
}

static void test_fusion(void) {
    begin();
    uint32_t spell = hold(0u, 0u, FUSE);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_ILLEGAL); /* no KNIGHT */
    uint32_t knight = hold(0u, 1u, KNIGHT);
    uint32_t other_card = at((ZoneId){0u, ZONE_HAND}, 3u).value;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING && asked(BOARD_ASK_PICK, 0u));
    uint32_t fusion = extra_card(1u);
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, fusion) == BOARD_WAITING);
    /* the only KNIGHT is taken without a question; the second material is chosen */
    CHECK(asked(BOARD_ASK_MATERIAL, 0u) && duel.board.fx.summon.count == 1u);
    reload();
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, knight) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_CHOOSE, other_card) == BOARD_WAITING);
    CHECK(kind_of(fusion) == ZONE_MONSTER && kind_of(knight) == ZONE_GRAVEYARD &&
          kind_of(other_card) == ZONE_GRAVEYARD && kind_of(spell) == ZONE_GRAVEYARD);
    const SummonRecord *r = &duel.board.summons.rec[duel.board.summons.count - 1u];
    CHECK(r->route_window == WINDOW_FUSION && r->origin == ORIGIN_BY_EFFECT);
    /* a fusion monster that returns to the hand goes to the extra deck */
    uint32_t bounce = field(0u, 0u, RETREAT);
    duel.board.set_turn[bounce - 1u] = 0u;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, bounce) == BOARD_WAITING &&
          kind_of(fusion) == ZONE_EXTRA);
    /* with a full field one material must make room */
    begin();
    spell = hold(0u, 0u, FUSE);
    knight = hold(0u, 1u, KNIGHT);
    for (uint32_t slot = 0u; slot < 4u; slot++) { /* cards of the deck fill the field */
        InstanceId top = at((ZoneId){0u, ZONE_DECK}, 0u);
        CHECK(zones_move(&duel.board.zones, top, (ZoneId){0u, ZONE_MONSTER}, slot) == ZONES_OK);
    }
    InstanceId fifth = at((ZoneId){0u, ZONE_DECK}, 0u);
    CHECK(zones_move(&duel.board.zones, fifth, (ZoneId){0u, ZONE_MONSTER}, 4u) == ZONES_OK);
    other_card = at((ZoneId){0u, ZONE_HAND}, 3u).value;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_CHOOSE, extra_card(0u)) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, other_card) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_CHOOSE, fifth.value) == BOARD_WAITING);
    CHECK(zones_count(&duel.board.zones, (ZoneId){0u, ZONE_MONSTER}) == 5u);
    PASS("a_fusion_summon_uses_the_recipe_and_leaves_room_for_the_monster");
}

static void test_direct_summons(void) {
    begin();
    uint32_t knight = field(0u, 0u, KNIGHT);
    uint32_t partner = field(0u, 1u, VANILLA);
    uint32_t fusion = extra_card(0u);
    CHECK(act(&duel, BOARD_ACTION_SPECIAL, fusion) == BOARD_WAITING);
    CHECK(kind_of(fusion) == ZONE_MONSTER && kind_of(knight) == ZONE_DECK &&
          kind_of(partner) == ZONE_DECK && duel.board.fx.chain.ids.last == 0u);
    CHECK(duel.board.summons.rec[0].route_window == WINDOW_CONTACT);
    /* from the hand, by banishing a card of the graveyard */
    uint32_t risen = hold(0u, 0u, RISEN);
    CHECK(act(&duel, BOARD_ACTION_SPECIAL, risen) == BOARD_ILLEGAL);
    uint32_t stranger = hold(0u, 1u, KNIGHT);
    CHECK(zones_move(&duel.board.zones, (InstanceId){stranger}, (ZoneId){0u, ZONE_GRAVEYARD}, 0u) ==
          ZONES_OK);
    CHECK(act(&duel, BOARD_ACTION_SPECIAL, risen) == BOARD_ILLEGAL); /* not of the archetype */
    uint32_t dead = hold(0u, 1u, VANILLA);
    CHECK(zones_move(&duel.board.zones, (InstanceId){dead}, (ZoneId){0u, ZONE_GRAVEYARD}, 0u) ==
          ZONES_OK);
    CHECK(act(&duel, BOARD_ACTION_SPECIAL, risen) == BOARD_WAITING &&
          kind_of(risen) == ZONE_MONSTER && kind_of(dead) == ZONE_BANISHED &&
          !duel.board.ordinary.used[0]);
    PASS("a_direct_procedure_summons_without_a_chain_and_uses_its_materials");
}

static void test_a_way_with_only_a_condition(void) {
    begin();
    risen_when = CARD_WAY_ONLY_THEIR_MONSTERS;
    uint32_t risen = hold(0u, 0u, RISEN);
    CHECK(act(&duel, BOARD_ACTION_SPECIAL, risen) == BOARD_ILLEGAL); /* nobody has a monster */
    uint32_t mine = field(0u, 2u, VANILLA);
    (void)field(1u, 0u, VANILLA);
    risen = hold(0u, 0u, RISEN); /* a card for the field comes out of the hand */
    CHECK(act(&duel, BOARD_ACTION_SPECIAL, risen) == BOARD_ILLEGAL);
    risen_when = CARD_WAY_NO_OWN_MONSTER;
    CHECK(act(&duel, BOARD_ACTION_SPECIAL, risen) == BOARD_ILLEGAL);
    CHECK(zones_move(&duel.board.zones, (InstanceId){mine}, (ZoneId){0u, ZONE_GRAVEYARD}, 0u) ==
          ZONES_OK);
    risen_when = CARD_WAY_ONLY_THEIR_MONSTERS;
    CHECK(act(&duel, BOARD_ACTION_SPECIAL, risen) == BOARD_WAITING &&
          kind_of(risen) == ZONE_MONSTER && kind_of(mine) == ZONE_GRAVEYARD &&
          asked(BOARD_ASK_ACTION, 0u));
    risen_when = 0u;
    PASS("a_way_with_a_condition_needs_no_materials");
}

static void test_ritual(void) {
    begin();
    uint32_t spell = hold(0u, 0u, RITE);
    uint32_t idol = hold(0u, 1u, IDOL);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, idol) == BOARD_ILLEGAL);
    uint32_t a = at((ZoneId){0u, ZONE_HAND}, 2u).value;
    uint32_t b = at((ZoneId){0u, ZONE_HAND}, 3u).value;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING &&
          asked(BOARD_ASK_MATERIAL, 0u));
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, idol) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_CHOOSE, a) == BOARD_WAITING &&
          asked(BOARD_ASK_MATERIAL, 0u)); /* level 4 of 6 */
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, b) == BOARD_WAITING && asked(BOARD_ASK_ACTION, 0u));
    CHECK(kind_of(idol) == ZONE_MONSTER && kind_of(a) == ZONE_GRAVEYARD &&
          kind_of(b) == ZONE_GRAVEYARD);
    PASS("a_ritual_summon_takes_tributes_until_their_levels_are_enough");
}

static void test_scripts(void) {
    begin();
    uint32_t oracle = hold(0u, 0u, ORACLE);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, oracle) == BOARD_ILLEGAL); /* its condition */
    (void)field(1u, 0u, VANILLA);
    (void)field(1u, 1u, VANILLA);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, oracle) == BOARD_WAITING);
    CHECK(zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND}) == 7u);
    for (resolve_mode = 1; resolve_mode <= 2; resolve_mode++) {
        oracle = hold(0u, 0u, ORACLE);
        uint32_t hand = zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND});
        CHECK(act(&duel, BOARD_ACTION_ACTIVATE, oracle) == BOARD_WAITING);
        CHECK(zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND}) == hand - 1u &&
              zones_count(&duel.board.zones, (ZoneId){1u, ZONE_MONSTER}) == 2u);
    }
    resolve_mode = 0;
    CHECK(events_of(JOURNAL_KIND_RESOLVED, JOURNAL_LINK_SCRIPT_FAILED) == 2u);
    uint32_t elder = field(0u, 0u, ELDER);
    CHECK(atk_of(elder) == 300); /* three spent spells */
    PASS("a_script_proposes_and_a_failed_or_dishonest_one_changes_nothing");
}

static void test_tribute_cost(void) {
    begin();
    uint32_t spell = hold(0u, 5u, ALTAR);
    uint32_t a = field(0u, 0u, VANILLA);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_ILLEGAL); /* it cannot be both */
    uint32_t b = field(0u, 1u, VANILLA);
    uint32_t c = field(0u, 2u, VANILLA);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spell) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_CHOOSE, b) == BOARD_WAITING && asked(BOARD_ASK_TRIBUTE, 0u));
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, b) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_CHOOSE, a) == BOARD_WAITING);
    CHECK(kind_of(a) == ZONE_GRAVEYARD && atk_of(b) == 2000 && atk_of(c) == 1000);
    PASS("a_tribute_is_a_cost_and_never_the_target");
}

static void test_what_cannot_be_tributed_or_banished(void) {
    begin();
    Action altar = {BOARD_ACTION_ACTIVATE, {hold(0u, 5u, ALTAR), 0u}};
    InstanceId big = {hold(0u, 4u, 6150u)};
    (void)field(0u, 0u, WARD);
    (void)field(0u, 1u, VANILLA);
    CHECK(board_action_legal(&duel, &(Action){BOARD_ACTION_SUMMON, {big.value, 1u}}) && board_action_legal(&duel, &(Action){BOARD_ACTION_SUMMON, {big.value, 2u}}));
    ward_too = EFFECT_PASSIVE_NOT_TRIBUTED_FOR_SUMMON;
    CHECK(!board_action_legal(&duel, &(Action){BOARD_ACTION_SUMMON, {big.value, 1u}}) && board_action_legal(&duel, &(Action){BOARD_ACTION_SUMMON, {big.value, 2u}}));
    CHECK(board_action_legal(&duel, &altar)); /* a cost is not a summon */
    ward_too = EFFECT_PASSIVE_NOT_TRIBUTED;
    CHECK(!board_action_legal(&duel, &(Action){BOARD_ACTION_SUMMON, {big.value, 1u}}) && board_action_legal(&duel, &(Action){BOARD_ACTION_SUMMON, {big.value, 2u}}));
    CHECK(!board_action_legal(&duel, &altar));
    begin();
    ward_too = EFFECT_PASSIVE_NOT_BANISHED;
    uint32_t trap = field(1u, 0u, PITFALL);
    uint32_t mine = hold(0u, 0u, WARD);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, mine) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_ACTIVATE, trap) == BOARD_WAITING);
    CHECK(kind_of(mine) == ZONE_MONSTER && kind_of(trap) == ZONE_GRAVEYARD);
    ward_too = 0u;
    PASS("a_monster_that_cannot_be_tributed_or_banished_stays");
}

static void test_protection_details(void) {
    begin();
    uint32_t ward = field(1u, 0u, WARD);
    uint32_t stone = field(1u, 1u, STONE);
    uint32_t mine = field(0u, 0u, WARD);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hold(0u, 0u, BANNER)) == BOARD_WAITING &&
          atk_of(mine) == 1500); /* the Spell card does not reach it */
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hold(0u, 0u, SWORD)) == BOARD_WAITING &&
          (board_passives(&duel, (InstanceId){mine}) & EFFECT_PASSIVE_PIERCING) == 0u);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hold(0u, 0u, WIPE)) == BOARD_WAITING);
    CHECK(kind_of(ward) == ZONE_MONSTER && kind_of(stone) == ZONE_MONSTER &&
          kind_of(mine) == ZONE_MONSTER);
    duel.board.ids.definition[ward - 1u].value = 4200u;
    two_turns();
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING &&
          act2(&duel, BOARD_ACTION_ATTACK, mine, ward) == BOARD_WAITING);
    CHECK(kind_of(mine) == ZONE_GRAVEYARD && duel.board.lp[0] == 8000);
    PASS("a_protected_monster_ignores_the_card_that_would_help_or_harm_it");
}

static void test_hidden_and_turned_monsters(void) {
    begin();
    uint32_t foe = field(1u, 0u, VANILLA);
    uint32_t hunter = hold(0u, 0u, HUNTER);
    duel.board.in_defense[foe - 1u] = 1u;
    duel.board.face_down[foe - 1u] = 1u;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hunter) == BOARD_ILLEGAL); /* nobody knows its race */
    duel.board.face_down[foe - 1u] = 0u;
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hunter) == BOARD_WAITING &&
          kind_of(foe) == ZONE_GRAVEYARD);
    /* an attacker that a trap turns to defense position does not attack */
    begin();
    uint32_t mine = field(0u, 0u, VANILLA);
    uint32_t trip = field(1u, 0u, TRIP);
    two_turns();
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_ATTACK, mine) == BOARD_WAITING && asked(BOARD_ASK_RESPONSE, 1u));
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, trip) == BOARD_WAITING && duel.board.lp[1] == 8000 &&
          duel.board.in_defense[mine - 1u] == 1u);
    /* a monster that attacked keeps its position for the turn */
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_POSITION, mine) == BOARD_ILLEGAL);
    /* and so does one that was summoned this turn, also after a reload */
    uint32_t fresh = hold(0u, 0u, VANILLA);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, fresh) == BOARD_WAITING);
    reload();
    CHECK(act(&duel, BOARD_ACTION_POSITION, fresh) == BOARD_ILLEGAL);
    PASS("set_monsters_show_nothing_and_a_turned_attacker_stops");
}

static void test_chain_details(void) {
    /* no bonus before the card resolves, and an effect does not answer itself */
    begin();
    uint32_t mine = field(0u, 0u, VANILLA);
    uint32_t spark = field(0u, 1u, SPARK);
    (void)field(1u, 0u, DENY);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hold(0u, 0u, BANNER)) == BOARD_WAITING &&
          asked(BOARD_ASK_RESPONSE, 1u) && atk_of(mine) == 1000);
    CHECK(act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_WAITING && asked(BOARD_ASK_RESPONSE, 0u));
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, spark) == BOARD_WAITING &&
          asked(BOARD_ASK_RESPONSE, 1u));
    CHECK(act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_WAITING && asked(BOARD_ASK_ACTION, 0u) &&
          atk_of(mine) == 1300 && duel.board.lp[1] == 7900);
    /* a link that resolved keeps its card on the field while an older link asks, also in a file */
    begin();
    uint32_t mire = field(1u, 0u, MIRE);
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hold(0u, 0u, LIBRARY)) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_ACTIVATE, mire) == BOARD_WAITING && asked(BOARD_ASK_PICK, 0u));
    reload();
    CHECK(act(&duel, BOARD_ACTION_CHOOSE, at((ZoneId){0u, ZONE_DECK}, 0u).value) == BOARD_WAITING &&
          kind_of(mire) == ZONE_SPELL_TRAP);
    /* the script of a trigger learns which card the event was about, also from a file */
    begin();
    (void)field(0u, 0u, HERALD);
    (void)field(1u, 0u, HERALD); /* it was not its side that summoned */
    (void)field(1u, 0u, BURN);
    uint32_t summoned = hold(0u, 0u, VANILLA);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, summoned) == BOARD_WAITING &&
          asked(BOARD_ASK_RESPONSE, 1u));
    reload();
    CHECK(act(&duel, BOARD_ACTION_PASS, 0u) == BOARD_WAITING &&
          duel.board.lp[0] == 8000 + (int32_t)summoned && duel.board.lp[1] == 8000);
    /* old statuses make room */
    begin();
    mine = field(0u, 0u, VANILLA);
    for (uint32_t i = 0u; i < STATUS_MAX; i++) {
        StatusSpec spec;
        StatusId id;
        memset(&spec, 0, sizeof spec);
        spec.source_effect = i + 1000u;
        spec.beneficiary = (CardRef){{mine}, {1u}};
        spec.kind = STATUS_ATK;
        CHECK(status_apply(&duel.board.statuses, &spec, &id) == STATUS_OK &&
              status_expire(&duel.board.statuses, id) == STATUS_OK);
    }
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hold(0u, 0u, BOOST)) == BOARD_WAITING &&
          atk_of(mine) == 1700);
    PASS("links_events_and_statuses_keep_their_meaning_until_the_chain_is_over");
}

static void test_quick_effect_from_the_hand(void) {
    begin();
    uint32_t mine = field(0u, 0u, 4100u);
    uint32_t foe = field(1u, 0u, 4105u);
    two_turns();
    uint32_t hatch = hold(0u, 0u, HATCH);
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u) == BOARD_WAITING &&
          act2(&duel, BOARD_ACTION_ATTACK, mine, foe) == BOARD_WAITING &&
          asked(BOARD_ASK_RESPONSE, 0u));
    CHECK(act(&duel, BOARD_ACTION_ACTIVATE, hatch) == BOARD_WAITING);
    CHECK(kind_of(hatch) == ZONE_GRAVEYARD && kind_of(foe) == ZONE_GRAVEYARD &&
          duel.board.lp[1] == 7950);
    CHECK(events_of(JOURNAL_KIND_MOVED, ZONE_GRAVEYARD | (CAUSE_COST | CAUSE_DISCARD) << 8) == 1u);
    PASS("a_monster_effect_from_the_hand_may_pay_with_itself");
}

static void test_plans(void) {
    CardFacts facts;
    for (uint32_t id = KILL; id < LAST_CARD; id++) {
        CHECK(effect_facts(NULL, (DefinitionId){id}, &facts) == 0 && board_card_valid(&facts));
    }
    CHECK(effect_facts(NULL, (DefinitionId){KILL}, &facts) == 0);
    facts.is_monster = 1u; /* a monster has no spell timing */
    CHECK(!board_card_valid(&facts));
    EffectPlan plan = facts.effect[0];
    plan.op_count = 0u;
    CHECK(!effect_plan_valid(&plan) && !effect_plan_valid(NULL));
    plan = facts.effect[0];
    plan.target.count = EFFECT_MAX_TARGETS + 1u;
    CHECK(!effect_plan_valid(&plan));
    plan = facts.effect[0];
    plan.op[0].kind = EFFECT_OP_NEGATE; /* it answers no activation */
    CHECK(!effect_plan_valid(&plan));
    plan = facts.effect[0];
    plan.op[0].kind = EFFECT_OP_SPECIAL_SUMMON; /* from the field */
    CHECK(!effect_plan_valid(&plan));
    plan = facts.effect[0];
    plan.on.event = EV_SUMMONED; /* not a trigger */
    CHECK(!effect_plan_valid(&plan));
    plan = facts.effect[0];
    plan.op[0].on = EFFECT_ON_PICKS; /* it picks nothing */
    CHECK(!effect_plan_valid(&plan));
    plan = facts.effect[0];
    plan.target.pool = EFFECT_POOL_OWN_DECK; /* the opponent could not check it */
    CHECK(!effect_plan_valid(&plan));
    CHECK(effect_speed(EFFECT_NORMAL_SPELL) == 1u && effect_speed(EFFECT_TRAP) == 2u &&
          effect_speed(EFFECT_QUICK) == 2u && effect_speed(EFFECT_COUNTER_TRAP) == 3u &&
          effect_speed(EFFECT_NONE) == 0u);
    CHECK(effect_is_spell_trap(EFFECT_TRAP) && !effect_is_spell_trap(EFFECT_IGNITION) &&
          !effect_is_spell_trap(EFFECT_NONE));
    PASS("an_effect_plan_that_contradicts_itself_is_refused");
}

/* Any legal action, chosen by `*seed`. */
static Action random_action(const DuelSessionState *s, uint32_t *seed) {
    static Action legal[1024];
    uint32_t n = 0u;
    board_list_actions(s, legal, 1024u, &n);
    CHECK(n > 0u && n <= 1024u); /* a question always has an answer */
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
    uint32_t questions[BOARD_ASK_MATERIAL + 1u] = {0u};
    uint32_t longest = 0u;
    for (uint32_t round = 0u; round < 40u; round++) {
        uint32_t deck[4][DECK];
        uint32_t seed = round * 7919u + 3u;
        for (uint32_t i = 0u; i < 4u * DECK; i++) {
            uint32_t effect = KILL + (i * 7u + round) % (LAST_CARD - KILL);
            effect = effect == CHIMERA ? KNIGHT : effect; /* lives in the extra deck */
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
    for (uint32_t q = 0u; q <= BOARD_ASK_MATERIAL; q++) {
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
    test_cards_that_stay();
    test_passive_rules();
    test_set_monsters();
    test_search();
    test_fusion();
    test_direct_summons();
    test_a_way_with_only_a_condition();
    test_ritual();
    test_scripts();
    test_tribute_cost();
    test_what_cannot_be_tributed_or_banished();
    test_protection_details();
    test_hidden_and_turned_monsters();
    test_chain_details();
    test_quick_effect_from_the_hand();
    test_plans();
    test_random_duels();
}
