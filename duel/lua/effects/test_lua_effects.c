#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../core/rules/windows/duel_windows.h"
#include "lua_effects.h"

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                                  \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

/* A small catalog: definition n has the printed values and files of CARDS[n - 1]. */
typedef struct TestCard {
    const char *id;
    LCardKind kind;
    LCardSubtype subtype;
    uint8_t fusion;
    uint8_t race;
    uint32_t level;
    int32_t atk;
    const char *file[2];
} TestCard;

static const TestCard CARDS[] = {
    {"lab.pup", LCARD_MONSTER, LCARD_NORMAL, 0, 1, 4, 1000, {NULL, NULL}},
    {"lab.sky", LCARD_MONSTER, LCARD_NORMAL, 0, 1, 4, 1800,
     {"return Effect.continuous { zone = 'field', target = ThisCard,\n"
      "  apply = Status.atk(function(ctx)\n"
      "    return 300 * ctx:count { owner = 'self', zone = 'graveyard', type = 'monster', race = 'dragon' }\n"
      "  end) }",
      NULL}},
    {"lab.welcome", LCARD_MONSTER, LCARD_NORMAL, 0, 15, 4, 1200,
     {"return Effect.trigger { on = Event.normal_summon, observe = 'other', zone = 'field',\n"
      "  condition = function(ctx, event) return event.card ~= nil and event.controller == ctx.controller end,\n"
      "  resolve = function(ctx) ctx:gain_lp(ctx.controller, 300) end }",
      NULL}},
    {"lab.hunter", LCARD_MONSTER, LCARD_NORMAL, 0, 15, 4, 1500,
     {"return Effect.ignition { zone = 'field', limit = Limit.once_per_turn(), cost = Cost.life_points(500),\n"
      "  target = Target.select { controller = 'opponent', zone = 'monster', count = 1 },\n"
      "  resolve = function(ctx, event, targets) ctx:destroy(targets) end }",
      NULL}},
    {"lab.weigh", LCARD_SPELL, LCARD_NORMAL, 0, 0, 0, 0,
     {"local BONUS = 100\n"
      "return Effect.activate {\n"
      "  target = Target.select { controller = 'self', zone = 'monster', face = 'up' },\n"
      "  resolve = function(ctx, event, targets)\n"
      "    local t = targets:first()\n"
      "    if not t then return end\n"
      "    ctx:apply(t, { Status.atk(BONUS + t.level * 100) }, { duration = Duration.end_of_turn() })\n"
      "    if t.atk >= 1800 then ctx:draw(ctx.controller, 1) end\n"
      "  end }",
      NULL}},
    {"lab.seek", LCARD_SPELL, LCARD_NORMAL, 0, 0, 0, 0,
     {"return Effect.activate { pick = Target.select { controller = 'self', zone = 'deck', type = 'monster', level_max = 4 },\n"
      "  resolve = function(ctx, event, targets, picks) ctx:return_to_hand(picks) end }",
      NULL}},
    {"lab.banner", LCARD_SPELL, LCARD_CONTINUOUS, 0, 0, 0, 0,
     {"return Effect.continuous { target = Target.all { controller = 'self', race = 'warrior' },\n"
      "  apply = { Status.atk(200), Status.rule('piercing') } }",
      NULL}},
    {"lab.twins", LCARD_MONSTER, LCARD_NORMAL, 1, 1, 8, 2800,
     {"return Summon.fusion { materials = { Material.named('lab.sky'), Material { race = 'dragon', archetype = 'sky' } } }",
      "return Summon.contact_fusion { recipe = 'fusion', consume = 'shuffle_into_deck', counts_as = 'special' }"}},
    {"lab.merge", LCARD_SPELL, LCARD_NORMAL, 0, 0, 0, 0, {"return Effect.activate { summon = 'fusion' }", NULL}},
    {"lab.broken", LCARD_SPELL, LCARD_NORMAL, 0, 0, 0, 0,
     {"return Effect.activate { resolve = function(ctx) ctx:gain_lp(ctx.controller, 100) error('stop') end }", NULL}},
    {"lab.stop", LCARD_TRAP, LCARD_COUNTER, 0, 0, 0, 0,
     {"return Effect.activate { when = 'opponent_activates', cost = Cost.life_points(1000),\n"
      "  resolve = function(ctx) ctx:negate() end }",
      NULL}},
    {"lab.many", LCARD_MONSTER, LCARD_NORMAL, 1, 1, 8, 2800,
     {"return Summon.fusion { materials = { Material { race = {'fiend', 'dragon'}, attribute = {'light', 'divine'}, archetype = {'sea', 'sky'} } } }",
      NULL}},
};

#define CARD_COUNT ((uint32_t)(sizeof CARDS / sizeof CARDS[0]))
enum { PUP = 1, SKY, WELCOME, HUNTER, WEIGH, SEEK, BANNER, TWINS, MERGE, BROKEN, STOP, MANY };

static CardFacts facts_table[16];
static LuaCards *cards;
static DuelSessionState duel;

static uint32_t find_definition(void *user, const char *id) {
    (void)user;
    for (uint32_t i = 0u; i < CARD_COUNT; i++) {
        if (strcmp(CARDS[i].id, id) == 0) {
            return i + 1u;
        }
    }
    return 0u;
}

static uint32_t find_archetype(void *user, const char *name) {
    (void)user;
    return strcmp(name, "sky") == 0 ? 1u : 0u;
}

static const LCardNames NAMES = {NULL, find_definition, find_archetype};

static int facts_fn(const void *data, DefinitionId definition, CardFacts *out) {
    (void)data;
    memset(out, 0, sizeof *out);
    if (definition.value == 0u || definition.value > CARD_COUNT) {
        return 1;
    }
    *out = facts_table[definition.value - 1u];
    return 0;
}

static int hook_condition(const void *data, const DuelSessionState *s, const EffectCall *call) {
    (void)data;
    return lcard_condition(cards, s, call);
}

static int hook_resolve(const void *data, const DuelSessionState *s, const EffectCall *call, EffectProposal *out) {
    (void)data;
    return lcard_resolve(cards, s, call, out);
}

static int hook_aura(const void *data, const DuelSessionState *s, const EffectCall *call, int32_t *atk, int32_t *def) {
    (void)data;
    return lcard_aura(cards, s, call, atk, def);
}

static const CardCatalog CATALOG = {facts_fn, NULL, 5u, {hook_condition, hook_resolve, hook_aura}};

static CardFacts printed(const TestCard *c) {
    CardFacts f;
    memset(&f, 0, sizeof f);
    f.is_monster = c->kind == LCARD_MONSTER;
    f.race = c->race;
    f.archetypes = c->race == 1 ? 1u : 0u; /* the dragons are "sky" */
    f.level = c->level;
    f.atk = c->atk;
    f.special_only = c->fusion;
    f.recipe.kind = c->fusion ? CARD_RECIPE_FUSION : CARD_RECIPE_NONE;
    return f;
}

static LCardStatus load_text(LCardKind kind, LCardSubtype subtype, const char *text, CardFacts *f, char *error, size_t size) {
    LCardFile file = {"effect-test.lua", text, strlen(text)};
    return lcard_load(cards, 1u, kind, subtype, &file, 1u, f, error, size);
}

static void open_cards(void) {
    char error[200];
    CHECK(lcard_open(CARD_COUNT, &NAMES, &cards) == LCARD_OK);
    for (uint32_t i = 0u; i < CARD_COUNT; i++) {
        LCardFile files[2];
        uint32_t n = 0u;
        for (; n < 2u && CARDS[i].file[n] != NULL; n++) {
            files[n] = (LCardFile){n == 0u ? "a.lua" : "b.lua", CARDS[i].file[n], strlen(CARDS[i].file[n])};
        }
        facts_table[i] = printed(&CARDS[i]);
        LCardStatus status = lcard_load(cards, i + 1u, CARDS[i].kind, CARDS[i].subtype, files, n, &facts_table[i], error, sizeof error);
        if (status != LCARD_OK) {
            printf("%s: %s\n", CARDS[i].id, error);
        }
        CHECK(status == LCARD_OK);
    }
}

static BoardStatus act(uint16_t kind, uint32_t p0, uint32_t p1) {
    SubmittedDecision who = {duel.core.pending.id, duel.core.pending.revision, duel.core.pending.actor};
    Action action = {kind, {p0, p1}};
    BoardStatus st = board_submit(&duel, &who, &action);
    if (st == BOARD_OK) {
        st = board_advance(&duel);
    }
    CHECK(board_invariant_holds(&duel));
    return st;
}

static void begin(void) {
    static uint32_t deck[20];
    static const uint32_t EXTRA[1] = {TWINS};
    BoardSetup setup;
    memset(&setup, 0, sizeof setup);
    for (uint32_t i = 0u; i < 20u; i++) {
        deck[i] = PUP;
    }
    setup.seat_count = 2u;
    setup.life_points = 8000;
    setup.opening_hand = 5u;
    setup.max_turns = 60u;
    setup.seed = 3u;
    for (uint32_t seat = 0u; seat < 2u; seat++) {
        setup.deck[seat] = (BoardDeck){deck, 20u};
        setup.extra[seat] = (BoardDeck){EXTRA, 1u};
    }
    CHECK(board_start(&duel, &setup, &CATALOG) == BOARD_OK && board_advance(&duel) == BOARD_WAITING);
}

static uint32_t at(uint8_t player, ZoneKind kind, uint32_t position) {
    InstanceId card = {0u};
    CHECK(zones_at(&duel.board.zones, (ZoneId){player, (uint8_t)kind}, position, &card) == ZONES_OK);
    return card.value;
}

static uint32_t hold(uint8_t side, uint32_t n, uint32_t definition) {
    uint32_t card = at(side, ZONE_HAND, n);
    duel.board.ids.definition[card - 1u].value = definition;
    return card;
}

static uint32_t put(uint8_t side, ZoneKind kind, uint32_t slot, uint32_t definition) {
    uint32_t card = hold(side, 0u, definition);
    CHECK(zones_move(&duel.board.zones, (InstanceId){card}, (ZoneId){side, (uint8_t)kind}, slot) == ZONES_OK);
    return card;
}

static uint8_t zone_of(uint32_t card) {
    ZoneId zone = {0u, 0u};
    CHECK(zones_locate(&duel.board.zones, (InstanceId){card}, &zone) == ZONES_OK);
    return zone.kind;
}

static int32_t atk_of(uint32_t card) {
    int32_t atk = 0, def = 0;
    CHECK(board_stats(&duel, (InstanceId){card}, &atk, &def));
    return atk;
}

static void test_files_become_facts(void) {
    const CardFacts *hunter = &facts_table[HUNTER - 1];
    CHECK(hunter->effect_count == 1u && hunter->effect[0].timing == EFFECT_IGNITION && hunter->effect[0].once_per_turn &&
          hunter->effect[0].lp_cost == 500u && hunter->effect[0].target.pool == EFFECT_POOL_OPPONENT_MONSTER &&
          hunter->effect[0].scripted == EFFECT_SCRIPTED_RESOLVE);
    const CardFacts *welcome = &facts_table[WELCOME - 1];
    CHECK(welcome->effect[0].timing == EFFECT_TRIGGER && welcome->effect[0].on.event == EV_SUMMONED &&
          welcome->effect[0].on.cause_all == CAUSE_NORMAL_SUMMON && welcome->effect[0].on.scope == EFFECT_SCOPE_OTHER &&
          welcome->effect[0].on.mandatory == 1u);
    const CardFacts *banner = &facts_table[BANNER - 1];
    CHECK(banner->effect_count == 1u && banner->effect[0].placement == EFFECT_IS_CONTINUOUS && banner->aura_count == 1u &&
          banner->aura[0].atk == 200 && banner->aura[0].passives == EFFECT_PASSIVE_PIERCING && banner->aura[0].filter.race == 15u &&
          !banner->aura[0].scripted);
    const CardFacts *twins = &facts_table[TWINS - 1];
    CHECK(twins->recipe.slot_count == 2u && twins->recipe.slot[0].definition == SKY && twins->recipe.slot[1].constraint.race == 1u &&
          twins->recipe.slot[0].constraint.archetypes == 0u && twins->recipe.slot[1].constraint.archetypes == 1u &&
          twins->recipe.contact == 1u && twins->recipe.consume == PROC_RETURN_TO_DECK);
    const SlotConstraint *several = &facts_table[MANY - 1].recipe.slot[0].constraint;
    CHECK(several->race == 0u && several->attribute == 0u && several->races == (1u << 1 | 1u << 3) && several->attributes == (1u << 1 | 1u << 7) &&
          several->archetypes == 1u);
    CHECK(facts_table[STOP - 1].effect[0].timing == EFFECT_COUNTER_TRAP);
    CHECK(facts_table[SKY - 1].aura[0].scripted == 1u && facts_table[PUP - 1].effect_count == 0u);
    PASS("card_files_become_plans_auras_and_recipes");
}

static void test_scripts_in_a_duel(void) {
    begin();
    uint32_t sky = put(0u, ZONE_MONSTER, 0u, SKY);
    CHECK(atk_of(sky) == 1800);
    (void)put(0u, ZONE_GRAVEYARD, 0u, PUP);
    (void)put(0u, ZONE_GRAVEYARD, 1u, PUP);
    CHECK(atk_of(sky) == 2400);
    /* the welcome trigger counts own summons only */
    (void)put(1u, ZONE_MONSTER, 0u, WELCOME);
    (void)put(0u, ZONE_MONSTER, 1u, WELCOME);
    CHECK(act(BOARD_ACTION_SUMMON, at(0u, ZONE_HAND, 0u), 0u) == BOARD_WAITING && duel.board.lp[0] == 8300 &&
          duel.board.lp[1] == 8000);
    PASS("continuous_values_conditions_and_triggers_run_from_lua");
}

static void test_targets_and_picks(void) {
    begin();
    uint32_t hunter = put(0u, ZONE_MONSTER, 0u, HUNTER);
    uint32_t foe = put(1u, ZONE_MONSTER, 0u, PUP);
    CHECK(act(BOARD_ACTION_ACTIVATE, hunter, 0u) == BOARD_WAITING && zone_of(foe) == ZONE_GRAVEYARD && duel.board.lp[0] == 7500);
    uint32_t weigh = hold(0u, 0u, WEIGH);
    uint32_t hand = zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND});
    CHECK(act(BOARD_ACTION_ACTIVATE, weigh, 0u) == BOARD_WAITING);
    CHECK(atk_of(hunter) == 2000 && zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND}) == hand - 1u); /* 1500: no draw */
    uint32_t banner = hold(0u, 0u, BANNER);
    CHECK(act(BOARD_ACTION_ACTIVATE, banner, 0u) == BOARD_WAITING && atk_of(hunter) == 2200);
    weigh = hold(0u, 0u, WEIGH);
    hand = zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND});
    CHECK(act(BOARD_ACTION_ACTIVATE, weigh, 0u) == BOARD_WAITING &&
          zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND}) == hand); /* the script saw 2200 */
    uint32_t seek = hold(0u, 0u, SEEK);
    CHECK(act(BOARD_ACTION_ACTIVATE, seek, 0u) == BOARD_WAITING && duel.board.fx.question == BOARD_ASK_PICK);
    uint32_t wanted = at(0u, ZONE_DECK, 0u);
    CHECK(act(BOARD_ACTION_CHOOSE, wanted, 0u) == BOARD_WAITING && zone_of(wanted) == ZONE_HAND);
    PASS("scripts_work_on_their_targets_and_picks_and_read_current_values");
}

static void test_fusion_and_failures(void) {
    begin();
    uint32_t merge = hold(0u, 0u, MERGE);
    (void)hold(0u, 1u, SKY);
    CHECK(act(BOARD_ACTION_ACTIVATE, merge, 0u) == BOARD_WAITING && duel.board.fx.question == BOARD_ASK_MATERIAL);
    CHECK(act(BOARD_ACTION_CHOOSE, at(0u, ZONE_HAND, 1u), 0u) == BOARD_WAITING);
    CHECK(zones_count(&duel.board.zones, (ZoneId){0u, ZONE_MONSTER}) == 1u);
    CHECK(strcmp(lcard_last_error(cards), "") == 0);
    uint32_t broken = hold(0u, 0u, BROKEN);
    CHECK(act(BOARD_ACTION_ACTIVATE, broken, 0u) == BOARD_WAITING && duel.board.lp[0] == 8000 && zone_of(broken) == ZONE_GRAVEYARD);
    CHECK(strstr(lcard_last_error(cards), "stop") != NULL);
    PASS("a_script_that_fails_leaves_the_duel_as_if_it_had_done_nothing");
}

static void test_bad_files(void) {
    static const struct {
        LCardKind kind;
        LCardSubtype subtype;
        const char *text;
        const char *expected;
    } BAD[] = {
        {LCARD_MONSTER, LCARD_NORMAL, "return 5", "must return"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Effect.trigger { on = Event.none, resolve = function() end }", "Event has no none"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Effect.trigger { on = 'destroyed' }", "missing resolve"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Effect.trigger { on = 'destroyed', zoom = 1, aim = 2, resolve = function() end }", "unknown field aim"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Effect.trigger { on = 'phase_start', observe = 'self', resolve = function() end }", "observe is not allowed"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Effect.activate { resolve = function() end }", "Spell and Trap"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Effect.rule {}", "unsupported family"},
        {LCARD_SPELL, LCARD_NORMAL, "return Effect.ignition { resolve = function() end }", "needs a file with Effect.activate"},
        {LCARD_SPELL, LCARD_NORMAL, "return Effect.activate { cost = 500, resolve = function() end }", "must be built with Cost"},
        {LCARD_SPELL, LCARD_NORMAL, "return Effect.activate { target = Target.select { zone = 'deck', controller = 'self' }, resolve = function() end }", "do not fit together"},
        {LCARD_SPELL, LCARD_NORMAL, "return Effect.activate { target = Target.select { zone = 'monster', named = 'lab.nobody' }, resolve = function() end }", "no card has the id"},
        {LCARD_SPELL, LCARD_NORMAL, "return Effect.activate { summon = 'fusion', resolve = function() end }", "summon replaces"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Summon.fusion { materials = { Material { level = 4 } } }", "does not fit the kind"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Summon.special { from = 'hand' }", "expected 1 to 5 materials"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Summon.special { when = 'raining' }", "when"},
        {LCARD_MONSTER, LCARD_NORMAL, "return Summon.special { materials = { Material { original = 3999 } } }", "original must be an integer from 4000 to 6957"},
        {LCARD_MONSTER, LCARD_NORMAL, "counter = 1 return Effect.ignition { resolve = function() end }", "no globals"},
        {LCARD_MONSTER, LCARD_NORMAL, "string.rep = nil return 1", "read only"},
        {LCARD_MONSTER, LCARD_NORMAL, "return os.time()", "unknown name os"},
        {LCARD_MONSTER, LCARD_NORMAL, "return " "__tf1_entry()", "unknown name"},
        {LCARD_MONSTER, LCARD_NORMAL, "getmetatable('').__index = nil return 1", "unknown name getmetatable"},
        {LCARD_MONSTER, LCARD_NORMAL, "local t = {} return tostring(t)", "no text form"},
        {LCARD_MONSTER, LCARD_NORMAL, "return ('%s'):format({})", "no text form"},
        {LCARD_MONSTER, LCARD_NORMAL, "while true do end", "budget"},
        {LCARD_MONSTER, LCARD_NORMAL, "local t = {} for i = 1, 100000000 do t[i] = {i, i, i} end", ""},
        {LCARD_MONSTER, LCARD_NORMAL, "return Effect.ignition {", "effect-test.lua:1"},
        {LCARD_MONSTER, LCARD_NORMAL, "\x1bLua", ""},
    };
    char error[200];
    for (size_t i = 0u; i < sizeof BAD / sizeof BAD[0]; i++) {
        CardFacts f = printed(&CARDS[0]);
        if (BAD[i].kind != LCARD_MONSTER) {
            memset(&f, 0, sizeof f);
        }
        CardFacts before = f;
        LCardStatus status = load_text(BAD[i].kind, BAD[i].subtype, BAD[i].text, &f, error, sizeof error);
        if (status != LCARD_REJECTED || strstr(error, BAD[i].expected) == NULL) {
            printf("case %u: %d \"%s\" instead of \"%s\"\n", (unsigned)i, (int)status, error, BAD[i].expected);
        }
        CHECK(status == LCARD_REJECTED && strstr(error, BAD[i].expected) != NULL && memcmp(&before, &f, sizeof f) == 0);
    }
    PASS("a_bad_file_is_refused_with_its_reason_and_changes_nothing");
}

/* Runs one resolve function with a real session and a call without targets. */
static int resolve_text(const char *text, EffectProposal *out) {
    static char kept[600];
    char error[200];
    CardFacts f;
    memset(&f, 0, sizeof f);
    snprintf(kept, sizeof kept, "return Effect.activate { resolve = function(ctx, event, targets) %s end }", text);
    LCardStatus loaded = load_text(LCARD_SPELL, LCARD_NORMAL, kept, &f, error, sizeof error);
    if (loaded != LCARD_OK) {
        printf("%s\n", error);
    }
    CHECK(loaded == LCARD_OK);
    EffectCall call;
    memset(&call, 0, sizeof call);
    call.card.value = 1u;
    call.definition.value = 1u;
    call.target_count = 1u;
    call.target[0].value = 2u;
    return lcard_resolve(cards, &duel, &call, out);
}

static void test_what_a_script_may_do(void) {
    static EffectProposal out;
    begin();
    CHECK(resolve_text("ctx:damage(ctx.opponent, 5) ctx:destroy_monsters() ctx:banish(targets) ctx:banish(targets[1])", &out) == 0);
    CHECK(out.count == 4u && out.op[0].op.who == EFFECT_OPPONENT && out.op[0].op.amount == 5 && out.op[1].op.who == EFFECT_BOTH &&
          out.op[2].card_count == 1u && out.op[2].card[0].value == 2u && out.op[3].card[0].value == 2u);
    CHECK(resolve_text("assert(#targets == 1 and targets:count() == 1 and targets[1] == targets:first() and targets[2] == nil)", &out) == 0);
    CHECK(resolve_text("local n = 0 for k, v in pairs({5, 6, b = 1, a = 2}) do n = n * 10 + v end assert(n == 5621)", &out) == 0);
    CHECK(resolve_text("assert(ctx:life_points(ctx.opponent) == 8000 and ctx:count{zone='hand', owner='opponent'} == 5)", &out) == 0);
    static const char *const REFUSED[] = {"ctx:gain_lp(ctx.controller, 1.5)",
                                          "ctx:gain_lp(7, 10)",
                                          "ctx:gain_lp(ctx.controller, 0)",
                                          "ctx:destroy(5)",
                                          "ctx:destroy({1})",
                                          "ctx:count{zone='hand', owner='opponent', type='monster'}",
                                          "ctx:count{zone='deck', owner='self', type='monster'}",
                                          "ctx.controller = 1",
                                          "targets[1].atk = 5",
                                          "ctx:win()",
                                          "local x = targets[1].secret",
                                          "ctx:apply(targets, Status.rule('piercing'), {duration = Duration.end_of_turn()})",
                                          "ctx:apply(targets, Status.atk(5))",
                                          "for i = 1, 17 do ctx:draw(ctx.controller, 1) end",
                                          "local s = ('x'):rep(100000000)"};
    for (size_t i = 0u; i < sizeof REFUSED / sizeof REFUSED[0]; i++) {
        int failed = resolve_text(REFUSED[i], &out);
        if (!failed) {
            printf("accepted: %s\n", REFUSED[i]);
        }
        CHECK(failed && lcard_last_error(cards)[0] != '\0');
    }
    PASS("scripts_read_and_propose_within_their_limits");
}

static void test_no_memory_between_calls(void) {
    char error[200];
    static const char TEXT[] = "local n = 0\n"
                               "return Effect.activate { resolve = function(ctx) n = n + 1 ctx:damage(ctx.opponent, n) end }";
    CardFacts f;
    EffectProposal out;
    EffectCall call;
    memset(&f, 0, sizeof f);
    memset(&call, 0, sizeof call);
    call.card.value = 1u;
    call.definition.value = 1u;
    CHECK(load_text(LCARD_SPELL, LCARD_NORMAL, TEXT, &f, error, sizeof error) == LCARD_OK);
    for (uint32_t i = 0u; i < 3u; i++) {
        CHECK(lcard_resolve(cards, &duel, &call, &out) == 0 && out.op[0].op.amount == 1);
    }
    PASS("a_script_remembers_nothing_from_one_call_to_the_next");
}

static void test_an_aura_cannot_depend_on_itself(void) {
    static const char TEXT[] = "return Effect.continuous { apply = Status.atk(function(ctx) return ctx.card.%s end) }";
    char error[200], text[200];
    EffectCall call;
    int32_t atk = 0, def = 0;
    begin();
    uint32_t card = put(0u, ZONE_MONSTER, 0u, PUP);
    memset(&call, 0, sizeof call);
    call.card.value = card;
    call.definition.value = PUP;
    CardFacts f = printed(&CARDS[PUP - 1]);
    snprintf(text, sizeof text, TEXT, "atk");
    CHECK(load_text(LCARD_MONSTER, LCARD_NORMAL, text, &f, error, sizeof error) == LCARD_OK);
    CHECK(lcard_aura(cards, &duel, &call, &atk, &def) != 0 && strstr(lcard_last_error(cards), "base_atk") != NULL);
    f = printed(&CARDS[PUP - 1]);
    snprintf(text, sizeof text, TEXT, "base_atk");
    CHECK(load_text(LCARD_MONSTER, LCARD_NORMAL, text, &f, error, sizeof error) == LCARD_OK);
    CHECK(lcard_aura(cards, &duel, &call, &atk, &def) == 0 && atk == 1000);
    PASS("a_continuous_effect_reads_printed_values_only");
}

static void test_arguments(void) {
    LuaCards *none = NULL;
    CardFacts f;
    EffectCall call;
    int32_t a = 0, d = 0;
    memset(&f, 0, sizeof f);
    memset(&call, 0, sizeof call);
    CHECK(lcard_open(0u, &NAMES, &none) == LCARD_INVALID_ARGUMENT && lcard_open(1u, NULL, &none) == LCARD_INVALID_ARGUMENT &&
          lcard_open(1u, &NAMES, NULL) == LCARD_INVALID_ARGUMENT);
    CHECK(lcard_load(cards, 0u, LCARD_SPELL, LCARD_NORMAL, NULL, 0u, &f, NULL, 0u) == LCARD_INVALID_ARGUMENT &&
          lcard_load(cards, 1u, LCARD_SPELL, LCARD_NORMAL, NULL, 1u, &f, NULL, 0u) == LCARD_INVALID_ARGUMENT);
    CHECK(!lcard_condition(NULL, &duel, &call) && !lcard_condition(cards, &duel, &call) &&
          lcard_resolve(cards, &duel, &call, NULL) != 0 && lcard_aura(cards, &duel, &call, &a, &d) != 0);
    call.definition.value = PUP + 1u;
    call.card.value = 1u;
    CHECK(!lcard_condition(cards, &duel, &call)); /* SKY has no effect with a condition */
    CHECK(strcmp(lcard_last_error(NULL), "") == 0);
    lcard_close(NULL);
    PASS("arguments_are_checked_and_a_missing_script_is_a_failure");
}

int main(void) {
    open_cards();
    test_files_become_facts();
    test_scripts_in_a_duel();
    test_targets_and_picks();
    test_fusion_and_failures();
    test_bad_files();
    test_what_a_script_may_do();
    test_no_memory_between_calls();
    test_an_aura_cannot_depend_on_itself();
    test_arguments();
    lcard_close(cards);
    return 0;
}
